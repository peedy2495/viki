#!/usr/bin/env python3
"""Offline validation of VIKI v1 contracts, catalogs and synthetic fixtures."""

import ipaddress
import json
from pathlib import Path
from urllib.parse import urlsplit

from jsonschema import Draft202012Validator, FormatChecker
from referencing import Registry, Resource

ROOT = Path(__file__).resolve().parents[1]


def load_json(path):
    def unique_keys(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate JSON key: {key}")
            result[key] = value
        return result

    def reject_constant(value):
        raise ValueError(f"non-JSON numeric constant: {value}")

    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_keys,
                      parse_constant=reject_constant)


class Contracts:
    def __init__(self, root=ROOT):
        self.root = root
        self.schemas = {}
        registry = Registry()
        for path in sorted((root / "shared/schemas").glob("*.schema.json")):
            schema = load_json(path)
            Draft202012Validator.check_schema(schema)
            if schema["$id"] in [item["$id"] for item in self.schemas.values()]:
                raise ValueError("duplicate schema ID")
            self.schemas[path.name.removesuffix(".schema.json")] = schema
            registry = registry.with_resource(schema["$id"], Resource.from_contents(schema))
        if not self.schemas:
            raise ValueError("no schemas found")
        self.validators = {
            name: Draft202012Validator(schema, registry=registry, format_checker=FormatChecker())
            for name, schema in self.schemas.items()
        }
        self.catalogs = {}
        for kind, directory in (("layout", "layouts"), ("profile", "profiles"),
                                ("vocabulary", "vocabulary")):
            documents = [load_json(path) for path in sorted((root / f"shared/{directory}").glob("*.json"))]
            ids = [document["id"] for document in documents]
            if len(ids) != len(set(ids)):
                raise ValueError(f"duplicate {kind} ID")
            self.catalogs[kind] = set(ids)

    def validate(self, name, data):
        errors = [f"/{'/'.join(map(str, error.absolute_path))}: {error.message}"
                  for error in self.validators[name].iter_errors(data)]
        if errors:
            return errors
        if name == "provider":
            errors.extend(self._provider_errors(data))
        elif name == "settings":
            provider_ids = [provider["id"] for provider in data["providers"]]
            if len(provider_ids) != len(set(provider_ids)):
                errors.append("duplicate provider ID")
            for provider in data["providers"]:
                errors.extend(self._provider_errors(provider))
            if data["transcription"]["providerId"] not in provider_ids:
                errors.append("unknown transcription provider")
            if data["activeLayoutId"] not in data["enabledLayoutIds"]:
                errors.append("active layout is not enabled")
            if not set(data["enabledLayoutIds"]) <= self.catalogs["layout"]:
                errors.append("unknown layout")
            for field, kind in (("profileId", "profile"), ("vocabularyId", "vocabulary")):
                if data["transcription"][field] not in self.catalogs[kind]:
                    errors.append(f"unknown {kind}")
        elif name == "layout":
            layers = data["layers"]
            if data["defaultLayer"] not in layers:
                errors.append("unknown default layer")
            for rows in layers.values():
                keys = [key for row in rows for key in row]
                ids = [key["id"] for key in keys]
                if len(ids) != len(set(ids)):
                    errors.append("duplicate key ID within layer")
                if any(key.get("targetLayer", data["defaultLayer"]) not in layers for key in keys):
                    errors.append("unknown target layer")
        return errors

    @staticmethod
    def _provider_errors(provider):
        try:
            endpoint = provider["endpoint"]
            url = urlsplit(endpoint)
            if url.username is not None or url.password is not None or "?" in endpoint or "#" in endpoint:
                return ["endpoint must not contain credentials, query or fragment"]
            if provider["kind"] == "mock":
                if endpoint != "mock://synthetic" or provider["auth"] != "none":
                    return ["mock provider must use mock://synthetic without authentication"]
                return []
            if not url.hostname:
                return ["endpoint requires a host"]
            # Accessing port also rejects malformed or out-of-range ports.
            _ = url.port
            loopback = url.hostname == "localhost"
            try:
                loopback = loopback or ipaddress.ip_address(url.hostname).is_loopback
            except ValueError:
                pass
            if url.scheme != "https" and not (url.scheme == "http" and loopback):
                return ["endpoint requires HTTPS, or HTTP on literal loopback/localhost"]
            return []
        except ValueError:
            return ["malformed endpoint"]

    def check_repository(self):
        manifest = load_json(self.root / "shared/testdata/manifest.json")
        seen = set()
        for case in manifest:
            path = case["path"]
            if path in seen:
                raise ValueError(f"duplicate fixture: {path}")
            seen.add(path)
            resolved = (self.root / path).resolve()
            if not resolved.is_relative_to(self.root.resolve()):
                raise ValueError("fixture outside repository")
            errors = self.validate(case["schema"], load_json(resolved))
            if bool(errors) == case["valid"]:
                raise ValueError(f"{path}: expected valid={case['valid']}; errors={errors}")
        all_data = {str(path.relative_to(self.root))
                    for directory in ("providers", "profiles", "layouts", "vocabulary", "locales", "testdata")
                    for path in (self.root / f"shared/{directory}").rglob("*.json")
                    if path.name != "manifest.json"}
        if all_data != seen:
            raise ValueError(f"fixture coverage mismatch: {all_data ^ seen}")
        locales = []
        for path in (self.root / "shared/locales").glob("*.json"):
            locale = load_json(path)
            if path.stem != locale["locale"]:
                raise ValueError(f"locale filename mismatch: {path.name}")
            locales.append(locale)
        reference = load_json(self.root / "shared/locales/en.json")["messages"]
        if len({locale["locale"] for locale in locales}) != len(locales):
            raise ValueError("duplicate message locale")
        for locale in locales:
            if locale["messages"].keys() != reference.keys():
                raise ValueError(f"message key mismatch: {locale['locale']}")
            if any(not value.strip() for value in locale["messages"].values()):
                raise ValueError(f"blank message: {locale['locale']}")
        return len(manifest)


def main():
    try:
        contracts = Contracts()
        count = contracts.check_repository()
    except (ValueError, KeyError, OSError) as error:
        raise SystemExit(f"Contract validation failed: {error}") from error
    print(f"Validated {len(contracts.schemas)} schemas and {count} positive/negative fixtures offline.")


if __name__ == "__main__":
    main()
