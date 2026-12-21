from pathlib import Path
import re
import tempfile
import unittest

from scripts.package import ROOT, stage_payload


class PackagePayloadTests(unittest.TestCase):
    def test_packages_include_mit_catalogs_and_working_document_links(self):
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            binaries = work / 'bin'
            binaries.mkdir()
            for name in ('vikictl', 'viki'):
                (binaries / name).write_bytes(b'synthetic executable placeholder')
            stage = work / 'stage'
            stage_payload(stage, binaries)
            for required in ('usr/bin/viki', 'usr/bin/vikictl',
                             'usr/share/applications/io.github.peedy2495.Viki.desktop',
                             'usr/share/icons/hicolor/scalable/apps/io.github.peedy2495.Viki.svg',
                             'usr/share/viki/gnome/viki-focus@peedy2495.github.io/metadata.json',
                             'usr/share/viki/gnome/viki-focus@peedy2495.github.io/extension.js',
                             ):
                self.assertTrue((stage / required).is_file())
            self.assertEqual({f.name for f in (stage / 'usr/bin').iterdir()}, {'viki', 'vikictl'})
            self.assertFalse(list(stage.rglob('*.service')))
            self.assertFalse((stage / 'usr/share/ibus').exists())
            shared_link = stage / 'usr/share/doc/viki/shared'
            self.assertTrue(shared_link.is_symlink())
            self.assertEqual((stage / 'usr/share/viki').resolve(), shared_link.resolve())
            license_text = (ROOT / 'LICENSE').read_bytes()
            for path in ('usr/share/licenses/viki/LICENSE', 'usr/share/doc/viki/copyright',
                         'usr/share/doc/viki/LICENSE'):
                self.assertEqual(license_text, (stage / path).read_bytes())
            for locale in ('en', 'de'):
                self.assertEqual((ROOT / f'shared/locales/{locale}.json').read_bytes(),
                                 (stage / f'usr/share/viki/locales/{locale}.json').read_bytes())
            for path in (stage / 'usr/share/doc/viki').rglob('*.md'):
                for target in re.findall(r'\[[^\]]+\]\(([^)]+)\)', path.read_text()):
                    if '://' in target or target.startswith('#'):
                        continue
                    with self.subTest(document=path.name, target=target):
                        self.assertTrue((path.parent / target.split('#')[0]).exists())
