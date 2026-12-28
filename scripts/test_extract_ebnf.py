import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).with_name("extract_ebnf.py")


class ExtractEbnfTests(unittest.TestCase):
    def test_sections_and_links_are_combined(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "syntax"
            source.mkdir()
            nested = source / "nested"
            nested.mkdir()
            output = root / "combined.md"
            (source / "a.md").write_text(
                '# A\n[thing]: target.md "title"\n\n## Syntax\n\n'
                'first := [thing] [inline](target.md#part) `[_code_]`\n'
                '[inside]: inside.md\n\n### Details\nMore syntax.\n'
                '## Semantic\nNot syntax.\n',
                encoding="utf-8",
            )
            (nested / "b.markdown").write_text(
                "# B\n[THING]: other.md\n## Syntax\n"
                "second := [thing] [shown][THING] [thing][]\n"
                "~~~\n## Not a heading\n[thing]\n~~~\n"
                "## Syntax\nthird := [inline](#part)\n",
                encoding="utf-8",
            )
            (source / "no-syntax.md").write_text(
                "# No syntax\n[unused]: https://example.com/\n", encoding="utf-8"
            )

            subprocess.run(
                [sys.executable, str(SCRIPT), str(source), "-o", str(output)],
                check=True, capture_output=True, text=True,
            )
            result = output.read_text(encoding="utf-8")

            self.assertIn('first := [thing] [inline](syntax/target.md#part) `[_code_]`', result)
            self.assertIn("### Details\nMore syntax.", result)
            self.assertNotIn("Not syntax.", result)
            self.assertIn("second := [thing][THING--2] [shown][THING--2] [thing][THING--2]", result)
            self.assertIn("~~~\n## Not a heading\n[thing]\n~~~", result)
            self.assertIn("third := [inline](syntax/nested/b.markdown#part)", result)
            self.assertIn('[thing]: syntax/target.md "title"', result)
            self.assertIn("[THING--2]: syntax/nested/other.md", result)
            self.assertIn("[inside]: syntax/inside.md", result)
            self.assertIn("[unused]: https://example.com/", result)

    def test_output_inside_input_is_not_read_on_subsequent_runs(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "source.md"
            output = root / "combined.md"
            source.write_text("# A\n## Syntax\nrule := [x](x)\n", encoding="utf-8")

            subprocess.run([sys.executable, str(SCRIPT), str(root), "-o", str(output)], check=True, capture_output=True)
            first = output.read_text(encoding="utf-8")
            subprocess.run([sys.executable, str(SCRIPT), str(root), "-o", str(output)], check=True, capture_output=True)

            self.assertEqual(first, output.read_text(encoding="utf-8"))
            self.assertIn("rule := [x](x)", first)


if __name__ == "__main__":
    unittest.main()
