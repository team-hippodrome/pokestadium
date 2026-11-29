#!/usr/bin/env python3
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from update_coverage import active_pragmas, floor_percent  # noqa: E402


def pragma(name):
    return f'#pragma GLOBAL_ASM("asm/us/nonmatchings/x/{name}.s")\n'


class ActivePragmas(unittest.TestCase):
    def test_other_version_branch_is_not_a_us_owner(self):
        text = "#if defined(VERSION_US_REV2)\n" + pragma("rev2") + "#else\nvoid f(void) {}\n#endif\n" + pragma("plain")
        self.assertEqual(active_pragmas(text), ["plain"])
        self.assertEqual(active_pragmas(text, frozenset({"VERSION_US", "VERSION_US_REV2"})), ["rev2", "plain"])

    def test_else_ifndef_and_elif(self):
        text = (
            "#ifndef VERSION_JP\n" + pragma("a") + "#elif defined(VERSION_PAL)\n" + pragma("b") + "#endif\n"
            "#if !defined(VERSION_US) || defined(VERSION_JP)\n" + pragma("c") + "#else\n" + pragma("d") + "#endif\n"
        )
        self.assertEqual(active_pragmas(text), ["a", "d"])

    def test_undecidable_condition_counts_as_active(self):
        self.assertEqual(active_pragmas("#if FOO > 3\n" + pragma("x") + "#endif\n"), ["x"])

    def test_nested_inactive_branch_hides_inner_pragmas(self):
        text = "#if defined(VERSION_JP)\n#if 1\n" + pragma("n") + "#endif\n#endif\n"
        self.assertEqual(active_pragmas(text), [])


class FloorPercent(unittest.TestCase):
    def test_rounds_down(self):
        self.assertEqual(floor_percent(7436, 7437), "99.9%")
        self.assertEqual(floor_percent(9999, 10000), "99.9%")
        self.assertEqual(floor_percent(7437, 7437), "100.0%")
        self.assertEqual(floor_percent(2, 3), "66.6%")
        self.assertEqual(floor_percent(0, 0), "0.0%")


class GalleryScope(unittest.TestCase):
    def test_gallery_and_snap_only_count_for_us_and_english_europe(self):
        from update_coverage import counts_for_version
        for path in ("gallery", "src/gallery.c", "fragments/gallery_snap/gallery_snap",
                     "src/fragments/snap_print_club_print_seals/snap_print_club_print_seals.c"):
            for v in ("us", "us_rev1", "us_rev2", "eu", "eu_rev1"):
                self.assertTrue(counts_for_version(path, v), (path, v))
            for v in ("fr", "de", "es", "it", "jp"):
                self.assertFalse(counts_for_version(path, v), (path, v))
        self.assertTrue(counts_for_version("src/dp_intro.c", "jp"))


if __name__ == "__main__":
    unittest.main()
