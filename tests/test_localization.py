import re
import unittest

from scripts.validate import ROOT, load_json


class MessageReferenceTests(unittest.TestCase):
    def test_native_message_references_exist_in_english_catalog(self):
        messages = load_json(ROOT / 'shared/locales/en.json')['messages']
        pattern = r'"((?:gui|cli|help|notice|diag|error|state|doctor|warning)\.[a-z][a-z0-9._-]*)"'
        for path in (ROOT / 'linux').rglob('*'):
            if path.suffix not in ('.rs', '.h', '.cpp', '.c'):
                continue
            for key in re.findall(pattern, path.read_text()):
                with self.subTest(source=str(path.relative_to(ROOT)), key=key):
                    self.assertIn(key, messages)
