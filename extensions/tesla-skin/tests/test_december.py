"""Check December scope and the two stock layouts without shipping vendor files."""
import json
import os
from pathlib import Path
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from prepare import decode, walk

CAPTURE = os.environ.get('TESLA_SKIN_DECEMBER_CAPTURE')


class DecemberTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.names = re.findall(r'\{"([^"]+\.png)"', (ROOT / 'december.inc').read_text())

    def test_approved_art_only(self):
        stems = ['btn_bg1x1', 'btn_bg1x2', 'btn_bg2x1', 'btn_bg2x1_valcomb', 'clock/d2_2x1']
        approved = {f'{stem}_{state}.png' for stem in stems for state in 'nps'}
        approved.update(f'stats/media/btn_{key}_{state}.png'
                        for key in ('rw', 'ffw', 'play', 'pause') for state in 'np')
        self.assertCountEqual(self.names, [f'{mode}/{name}' for name in approved
                                           for mode in ('dash', 'light')])

    @unittest.skipUnless(CAPTURE, 'Optional December UI capture not supplied')
    def test_native_layout_references_and_dimensions(self):
        capture = Path(CAPTURE)
        sizes = json.loads((ROOT / 'resource-sizes.json').read_text())
        for name in self.names:
            with self.subTest(name=name):
                image = (capture / name).read_bytes()
                self.assertEqual(image[:8], b'\x89PNG\r\n\x1a\n')
                self.assertEqual(list(struct.unpack_from('>II', image, 16)), sizes[name])
        referenced = {}
        for path in capture.glob('*.ftu'):
            used = {value for _, node in walk(decode(path.read_bytes()))
                    for value in node.values() if isinstance(value, str) and value in self.names}
            if used:
                referenced[path.name] = used
        self.assertEqual(set(referenced), {'dash1act.ftu', 'widgetEdit.ftu'})
        self.assertEqual(referenced['dash1act.ftu'], {p for p in self.names if p.startswith('dash/')})
        self.assertEqual(len(referenced['widgetEdit.ftu']), 9)
