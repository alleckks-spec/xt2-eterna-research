"""Run with python3 -B tools/test_xt2_media_guard.py. No external dependencies."""
import unittest
import xt2_media_guard as guard


class Checks(unittest.TestCase):
    def test_identity(self):
        for serial in ('', ' ', '0000-0000', None):
            self.assertIsNone(guard.identity(serial, 100, 'FAT32'))
        a = guard.identity('one', 100, 'fat32')
        self.assertEqual(a, guard.identity('ONE', 100, 'FAT32'))
        self.assertFalse(guard.different(a, guard.identity('ONE', 200, 'FAT32')))
        self.assertTrue(guard.different(a, guard.identity('two', 100, 'fat32')))
        self.assertFalse(guard.different(None, a))

    def test_prior_images(self):
        old = guard.inventory(['dcim/100/a.jpg', 'other'], lambda _: 'old')
        self.assertFalse(guard.fresh(old, 'DCIM/100/A.JPG', 'new'))
        self.assertFalse(guard.fresh(old, 'dcim/100/b.jpg', 'old'))
        self.assertFalse(guard.fresh(old, 'other/b.jpg', 'new'))
        self.assertTrue(guard.fresh(old, 'dcim/100/b.jpg', 'new'))
        with self.assertRaises(ValueError):
            guard.inventory(['dcim/100/a.jpg'], lambda _: None)

    def test_margin(self):
        for value in (0, -1, 2301, 4000, False, True, None, '490'):
            self.assertFalse(guard.enough_margin(value))
        for value in (1, 490, 2300):
            self.assertTrue(guard.enough_margin(value))


if __name__ == '__main__':
    unittest.main()
