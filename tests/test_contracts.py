"""Acceptance tests for contracts, not implementations of the later MVPs."""

from copy import deepcopy
from pathlib import Path
import socket
import tempfile
import unittest
from unittest.mock import patch

from scripts.validate import Contracts, ROOT, load_json


class ContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.contracts = Contracts()

    def fixture(self, path):
        return load_json(ROOT / path)

    def test_all_catalogs_and_positive_negative_fixtures_without_network(self):
        with patch.object(socket, "socket", side_effect=AssertionError("network forbidden")), \
             patch.object(socket, "getaddrinfo", side_effect=AssertionError("DNS forbidden")):
            self.assertGreater(self.contracts.check_repository(), 0)

    def test_unknown_fields_are_rejected_in_every_contract(self):
        manifest = self.fixture("shared/testdata/manifest.json")
        for name in self.contracts.schemas:
            case = next(case for case in manifest if case["schema"] == name and case["valid"])
            data = self.fixture(case["path"])
            data["apiKey"] = "synthetic-not-a-secret"
            with self.subTest(schema=name):
                self.assertTrue(self.contracts.validate(name, data))

    def test_settings_languages_are_independent(self):
        data = self.fixture("shared/testdata/valid/settings.json")
        data["uiLocale"] = "fr-FR"
        data["transcription"]["language"] = "ja"
        self.assertEqual([], self.contracts.validate("settings", data))
        data["transcription"]["language"] = None
        self.assertEqual([], self.contracts.validate("settings", data))

    def test_embedded_provider_checks_cannot_be_bypassed(self):
        data = self.fixture("shared/testdata/valid/settings.json")
        data["providers"][0].update(kind="openai-compatible", endpoint="http://remote.invalid/audio")
        self.assertTrue(self.contracts.validate("settings", data))
        data["providers"][0]["endpoint"] = "https://example.com/audio"
        data["providers"].append(deepcopy(data["providers"][0]))
        self.assertTrue(self.contracts.validate("settings", data))

    def test_provider_endpoint_policy(self):
        provider = self.fixture("shared/providers/local.example.json")
        cases = {
            "http://127.0.0.1:8080/v1/audio/transcriptions": True,
            "http://[::1]:8080/v1/audio/transcriptions": True,
            "http://localhost:8080/v1/audio/transcriptions": True,
            "https://example.com/audio/transcriptions": True,
            "http://localhost.attacker.invalid/audio": False,
            "http://192.168.1.1/audio": False,
            "file:///tmp/audio": False,
            "https://example.com:99999/audio": False,
            "https://example.com/audio#token": False,
            "https://example.com/audio?token=synthetic": False,
            "https://user:synthetic@example.com/audio": False,
            "mock://synthetic": False,
        }
        for endpoint, valid in cases.items():
            with self.subTest(endpoint=endpoint):
                provider["endpoint"] = endpoint
                self.assertEqual(valid, not self.contracts.validate("provider", provider))

    def test_layout_unicode_rtl_and_key_identity(self):
        data = self.fixture("shared/layouts/synthetic.json")
        data.update(locale="ar", direction="rtl", inputMode="composing")
        data["layers"]["base"][0][0]["output"] = "مرحبا"
        self.assertEqual([], self.contracts.validate("layout", data))
        data["layers"]["base"][0][1]["id"] = data["layers"]["base"][0][0]["id"]
        self.assertTrue(self.contracts.validate("layout", data))

    def test_normalized_unicode_transcript_is_preserved(self):
        data = self.fixture("shared/testdata/valid/result.json")
        original = deepcopy(data)
        self.assertEqual([], self.contracts.validate("transcription-result", data))
        self.assertEqual(original, data)

    def test_invalid_uuid_and_audio_bounds(self):
        data = self.fixture("shared/testdata/valid/request.json")
        for field, value in (("requestId", "invalid"), ("sessionId", "invalid")):
            changed = deepcopy(data)
            changed[field] = value
            self.assertTrue(self.contracts.validate("transcription-request", changed))
        data["audio"]["sizeBytes"] = 0
        self.assertTrue(self.contracts.validate("transcription-request", data))

    def test_catalog_references_are_required(self):
        data = self.fixture("shared/testdata/valid/settings.json")
        for field in ("profileId", "vocabularyId"):
            changed = deepcopy(data)
            changed["transcription"][field] = "missing"
            self.assertTrue(self.contracts.validate("settings", changed))

    def test_error_retry_policy_matches_provider_contract(self):
        data = self.fixture("shared/testdata/valid/error.json")
        for code in self.contracts.schemas["provider-error"]["properties"]["code"]["enum"]:
            data.update(code=code, retryable=code in ("rate-limited", "network"))
            with self.subTest(code=code):
                self.assertEqual([], self.contracts.validate("provider-error", data))
                data["retryable"] = not data["retryable"]
                self.assertTrue(self.contracts.validate("provider-error", data))

    def test_strict_json_parser(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "invalid.json"
            for content in ('{"id":1,"id":2}', '{"width":NaN}', '{"width":Infinity}'):
                path.write_text(content, encoding="utf-8")
                with self.subTest(content=content), self.assertRaises(ValueError):
                    load_json(path)


if __name__ == "__main__":
    unittest.main()
