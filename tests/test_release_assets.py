import hashlib
from pathlib import Path
import tempfile
import unittest

from scripts.release_assets import checksums, verify


class ReleaseAssetTests(unittest.TestCase):
    def test_all_payloads_have_valid_sidecars_and_manifests(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            files = {'viki_0.0.1_amd64.deb': b'synthetic-deb',
                     'viki-0.0.1-1.x86_64.rpm': b'synthetic-rpm',
                     'viki-0.0.1-source.tar.gz': b'synthetic-source'}
            for name, content in files.items():
                (root / name).write_bytes(content)
            checksums(root)
            checksums(root)  # idempotent; no hash-file recursion
            for algorithm, manifest in [('sha256', 'SHA256SUMS'), ('sha512', 'SHA512SUMS')]:
                expected = []
                for name, content in sorted(files.items()):
                    line = f'{hashlib.new(algorithm, content).hexdigest()}  {name}\n'
                    self.assertEqual(line, (root / f'{name}.{algorithm}').read_text())
                    expected.append(line)
                self.assertEqual(''.join(expected), (root / manifest).read_text())
            self.assertEqual(11, len(list(root.iterdir())))
            verify(root, '0.0.1')
            (root / 'viki_0.0.1_amd64.deb').write_bytes(b'tampered')
            with self.assertRaises(ValueError):
                verify(root, '0.0.1')

    def test_empty_release_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ValueError):
                checksums(Path(directory))
