"""Verify the archived PenLab 18 data, whether or not its old executable is available."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

HERE = Path(__file__).resolve().parent
DEFAULT = HERE.parent / 'assets'
MANIFEST = HERE / 'recovery.sha256'


def json_at(root, name):
    return json.loads((root / name).read_text(encoding='utf-8'))


def file_hashes(root):
    result = {}
    for line in MANIFEST.read_text(encoding='ascii').splitlines():
        digest, name = line.split('  ', maxsplit=1)
        if name in result or '..' in Path(name).parts or Path(name).is_absolute():
            raise ValueError(name)
        result[name] = (digest, sha256((root/name).read_bytes()).hexdigest())
    return result


class Recovery(unittest.TestCase):
    root = DEFAULT
    original = None
    images = False

    @classmethod
    def setUpClass(cls):
        cls.models = json_at(cls.root, 'data/models.json')
        cls.layouts = json_at(cls.root, 'coords.json')
        cls.specs = json_at(cls.root, 'specs.json')
        cls.profiles = json_at(cls.root, 'profiles.json')

    def test_digests(self):
        hashes = file_hashes(self.root)
        self.assertEqual(len(hashes), 471)
        for path, (expected, actual) in hashes.items():
            self.assertEqual(expected, actual, path)

    def test_optional_recovery_round_trip(self):
        if self.original is None:
            self.skipTest('Use --original FILE to compare against a fresh extraction')
        import extract
        with TemporaryDirectory() as directory:
            extract.recover(self.original, Path(directory))
            self.assertEqual(file_hashes(Path(directory)), file_hashes(self.root))

    def test_images(self):
        if not self.images:
            self.skipTest('Use --images for full JPEG and PNG decoding with Pillow')
        from PIL import Image
        count = Counter()
        for name in file_hashes(self.root):
            if Path(name).suffix not in ('.jpg', '.png'):
                continue
            with Image.open(self.root / name) as pic:
                pic.load()
                self.assertGreater(min(pic.size), 0)
                count[pic.format] += 1
        self.assertEqual(count, Counter(JPEG=463, PNG=1))

    def test_catalog(self):
        self.assertEqual(len(self.models), 238)
        self.assertEqual(len(self.specs), len(self.models))
        self.assertEqual(Counter(s['levels'] for s in self.specs),
                         Counter({8192:154, 16384:48, 4096:16, 2048:11, 0:7, 512:2}))
        self.assertEqual(sum(bool(s['source']) for s in self.specs), 60)
        self.assertEqual(sum(bool(s['detail']) for s in self.specs), 114)
        for idx, (model, specs) in enumerate(zip(self.models, self.specs)):
            self.assertEqual(len(model), 5)
            self.assertTrue(model[0])
            self.assertIn(specs['display'], (-1, 0, 1))
            self.assertTrue(not specs['source'] or specs['source'].startswith('https://'))
            self.assertTrue((self.root / 'data' / f'{idx}.jpg').is_file(), model[0])
        self.assertEqual(self.models[0][2], '28BD:0918')
        self.assertEqual(self.specs[0]['levels'], 8192)
        self.assertEqual(self.specs[230]['levels'], 512)
        self.assertTrue(self.specs[21]['revision'])

    def test_controls(self):
        records = self.layouts
        self.assertEqual(len(records), 193)
        self.assertEqual(sum('pts' in r for r in records.values()), 159)
        self.assertEqual(sum('pen' in r for r in records.values()), 66)
        self.assertEqual(sum('companion' in r for r in records.values()), 11)
        self.assertEqual({i for i,r in records.items() if r.get('geometryOnly')},
                         {'86','236','170','156','151','20','18','15'})
        for key, row in records.items():
            self.assertIn(int(key), range(len(self.models)))
            self.assertEqual((self.root / f'map{key}.jpg').is_file(), 'pts' in row)
            self.assertEqual((self.root / f'pen{key}.jpg').is_file(), 'pen' in row)
            if 'pen' in row:
                self.assertEqual(len(row['pen']), 4)
            if 'companion' in row:
                self.assertIn('pts', records[str(row['companion'])])
            if 'pts' not in row:
                continue
            self.assertEqual(len(row['pts']), row['n'] + row['d'], key)
            for x,y in row['pts']:
                self.assertTrue(0 <= x <= 1 and 0 <= y <= 1, key)

    def test_profile_indices(self):
        huion, xp, controls = (self.profiles[k] for k in ('huion','xp','controls'))
        self.assertEqual((len(huion), len(xp), len(controls)), (69,25,56))
        self.assertEqual(len({row['index'] for row in huion}), 43)
        self.assertEqual(len({(row['pid'], row['firmware']) for row in huion}), 69)
        self.assertEqual(len({(row['pid'], row['length']) for row in xp}), 25)
        for row in huion + controls:
            self.assertIn(row['index'], range(238))
            if 'vid' in row:
                self.assertIn(row['vid'], (0x28bd, 0x256c))
        for row in huion + xp:
            self.assertIn(row['maxPressure'], (8191,16383))
            self.assertGreater(min(row['maxX'],row['maxY']), 0)
        g960 = next(row for row in xp if row['pid']==0x917)
        self.assertEqual((g960['maxX'],g960['maxY'],g960['maxPressure']),
                         (22860,15240,8191))
        self.assertEqual([(row['pid'], row['keys']) for row in controls if row['index']==0], [(0x918,4)])

    def test_styles(self):
        for style in ('base.qss', 'dark.qss'):
            css = (self.root / style).read_text(encoding='utf-8')
            self.assertNotIn('url(', css.lower())
            self.assertIn('#side', css)
            self.assertIn('#card', css)
            self.assertEqual(css.count('{'), css.count('}'))


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=DEFAULT)
    parser.add_argument('--original',type=Path)
    parser.add_argument('--images',action='store_true')
    opts=parser.parse_args()
    Recovery.root, Recovery.original, Recovery.images = opts.root, opts.original, opts.images
    unittest.main(argv=['test_recovery'],verbosity=2)
