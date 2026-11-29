#!/usr/bin/env python3
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from update_coverage import active_pragmas, counts_for_version, floor_percent, other_versions  # noqa: E402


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
        for path in ("gallery", "src/gallery.c", "fragments/gallery_snap/gallery_snap",
                     "src/fragments/snap_print_club_print_seals/snap_print_club_print_seals.c"):
            for v in ("us", "us_rev1", "us_rev2", "eu", "eu_rev1"):
                self.assertTrue(counts_for_version(path, v), (path, v))
            for v in ("fr", "de", "es", "it", "jp"):
                self.assertFalse(counts_for_version(path, v), (path, v))
        self.assertTrue(counts_for_version("src/dp_intro.c", "jp"))

    def test_jp_excluded_western_sources(self):
        for path in ("controller_ram", "src/text_system.c", "fragments/pikachu_reward/pikachu_reward",
                     "src/fragments/gb_tower_emulator/gb_tower_emulator_7F9A0.c"):
            self.assertFalse(counts_for_version(path, "jp"), path)
            self.assertTrue(counts_for_version(path, "eu"), path)
            self.assertTrue(counts_for_version(path, "us"), path)


class OtherVersions(unittest.TestCase):
    def test_data_only_c_files_are_excluded(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "yamls/us").mkdir(parents=True)
            (root / "yamls/eu").mkdir(parents=True)
            (root / "src").mkdir()
            (root / "yamls/us/rom.yaml").write_text(
                "  - [0x1000, c, code_mod]\n  - [0x2000, c, data_only]\n",
                encoding="utf-8",
            )
            (root / "yamls/eu/rom.yaml").write_text(
                "  - [0x1000, c, code_mod]\n",
                encoding="utf-8",
            )
            (root / "src/code_mod.c").write_text("void foo(void) {}\n", encoding="utf-8")
            (root / "src/data_only.c").write_text("int table[] = {1, 2, 3};\n", encoding="utf-8")
            res = other_versions(root)
            self.assertEqual(res["eu"], (1, 1, {}, True))


if __name__ == "__main__":
    unittest.main()
