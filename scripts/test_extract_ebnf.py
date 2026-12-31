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
            template = root / "template.md.in"
            template.write_text("# Grammar\n\nIntroduction.\n\n@EBNF@\n\nConclusion.\n", encoding="utf-8")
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
                [sys.executable, str(SCRIPT), str(source), "--template", str(template), "-o", str(output)],
                check=True, capture_output=True, text=True,
            )
            result = output.read_text(encoding="utf-8")

            self.assertTrue(result.startswith("# Grammar\n\nIntroduction.\n\nfirst :="))
            self.assertTrue(result.endswith("\n\nConclusion.\n"))
            self.assertNotIn("@EBNF@", result)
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

    def test_template_requires_exactly_one_placeholder(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            template = root / "template.md.in"
            output = root / "combined.md"
            output.write_text("unchanged", encoding="utf-8")
            for content in ("No placeholder\n", "@EBNF@\n@EBNF@\n"):
                with self.subTest(content=content):
                    template.write_text(content, encoding="utf-8")

                    result = subprocess.run(
                        [sys.executable, str(SCRIPT), str(root), "--template", str(template), "-o", str(output)],
                        capture_output=True, text=True,
                    )

                    self.assertNotEqual(result.returncode, 0)
                    self.assertIn("Template must contain @EBNF@ exactly once", result.stderr)
                    self.assertEqual(output.read_text(encoding="utf-8"), "unchanged")


if __name__ == "__main__":
    unittest.main()
