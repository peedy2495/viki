#!/usr/bin/env python3
"""Create a Git-tracked source archive and SHA-256/SHA-512 payload checksums."""
import argparse
import gzip
import hashlib
import io
from pathlib import Path
import re
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def checksums(directory):
    files = sorted(path for path in directory.iterdir()
                   if path.is_file() and not path.name.endswith(('.sha256', '.sha512'))
                   and path.name not in ('SHA256SUMS', 'SHA512SUMS'))
    if not files:
        raise ValueError('no release payloads')
    for algorithm, manifest in [('sha256', 'SHA256SUMS'), ('sha512', 'SHA512SUMS')]:
        lines = []
        for path in files:
            if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]*', path.name):
                raise ValueError('unsafe asset name')
            with path.open('rb') as stream:
                digest = hashlib.file_digest(stream, algorithm).hexdigest()
            line = f'{digest}  {path.name}\n'
            (directory / f'{path.name}.{algorithm}').write_text(line)
            lines.append(line)
        (directory / manifest).write_text(''.join(lines))


def source_archive(directory):
    version = (ROOT / 'VERSION').read_text().strip()
    if not re.fullmatch(r'\d+\.\d+\.\d+', version):
        raise ValueError('invalid version')
    subprocess.run(['git', 'diff', '--quiet', 'HEAD', '--'], cwd=ROOT, check=True)
    timestamp = int(subprocess.check_output(['git', 'show', '-s', '--format=%ct', 'HEAD'], cwd=ROOT, text=True).strip())
    # git archive includes only committed files, never .env, .venv, keys or audio.
    archive = subprocess.check_output(['git', 'archive', '--format=tar', f'--prefix=viki-{version}/', 'HEAD'], cwd=ROOT)
    destination = directory / f'viki-{version}-source.tar.gz'
    with destination.open('wb') as stream, gzip.GzipFile(filename='', mode='wb', fileobj=stream, mtime=timestamp) as output:
        output.write(archive)
    with tarfile.open(fileobj=io.BytesIO(archive)) as source:
        if f'viki-{version}/Cargo.lock' not in source.getnames():
            raise ValueError('source archive must contain Cargo.lock')
    return destination


def verify(directory, version):
    payloads = [f'viki_{version}_amd64.deb', f'viki-{version}-1.x86_64.rpm',
                f'viki-{version}-source.tar.gz']
    expected = set(payloads) | {'SHA256SUMS', 'SHA512SUMS'}
    expected.update(f'{name}.{algorithm}' for name in payloads for algorithm in ('sha256', 'sha512'))
    if {path.name for path in directory.iterdir()} != expected:
        raise ValueError('release assets missing or unexpected')
    for algorithm, manifest in [('sha256', 'SHA256SUMS'), ('sha512', 'SHA512SUMS')]:
        lines = []
        for name in sorted(payloads):
            with (directory / name).open('rb') as stream:
                digest = hashlib.file_digest(stream, algorithm).hexdigest()
            line = f'{digest}  {name}\n'
            if (directory / f'{name}.{algorithm}').read_text() != line:
                raise ValueError(f'checksum mismatch: {name}.{algorithm}')
            lines.append(line)
        if (directory / manifest).read_text() != ''.join(lines):
            raise ValueError(f'checksum mismatch: {manifest}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'dist')
    parser.add_argument('--checksums-only', action='store_true')
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if not args.verify_only:
        if not args.checksums_only:
            source_archive(args.output)
        checksums(args.output)
    verify(args.output, (ROOT / 'VERSION').read_text().strip())
    print('All 3 payloads, 6 checksum sidecars and 2 manifests verified.')
