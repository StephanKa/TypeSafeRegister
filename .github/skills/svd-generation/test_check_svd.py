import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SKILL = Path(__file__).resolve().parent
ROOT = SKILL.parents[2]
SVD = ROOT / "svd" / "data" / "TexasInstruments" / "TMP117.svd"
TEST_SCHEMA = """\
<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema">
  <xs:element name="device" type="xs:anyType"/>
</xs:schema>
"""


class CheckSvdTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.schema = self.root / "schema.xsd"
        self.schema.write_text(TEST_SCHEMA, encoding="utf-8")
        self.output = self.root / "generated"
        self.output.mkdir()

    def check_svd(self, svd):
        return subprocess.run(
            [
                sys.executable, "-B", str(SKILL / "check_svd.py"),
                "--svd", str(svd), "--schema", str(self.schema),
                "--output", str(self.output),
            ],
            capture_output=True,
            text=True,
            check=False,
        )

    def test_valid_svd_renders_headers_and_conformance(self):
        result = self.check_svd(SVD)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("XSD validation passed", result.stdout)
        self.assertIn("not been checked", result.stdout)
        self.assertTrue((self.output / "TMP117.hpp").is_file())
        self.assertIn(
            "#include <TMP117.hpp>",
            (self.output / "TypeSafeRegisterConformance.cpp").read_text(encoding="utf-8"),
        )

    def test_schema_failure_does_not_render(self):
        invalid = self.root / "invalid.svd"
        invalid.write_text("<not-a-device/>", encoding="utf-8")
        result = self.check_svd(invalid)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("DocumentInvalid", result.stderr)
        self.assertEqual(list(self.output.iterdir()), [])

    def test_nonempty_output_is_preserved(self):
        existing = self.output / "keep.txt"
        existing.write_text("keep", encoding="utf-8")
        result = self.check_svd(SVD)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("existing empty directory", result.stderr)
        self.assertEqual(existing.read_text(encoding="utf-8"), "keep")
        self.assertEqual(list(self.output.iterdir()), [existing])


if __name__ == "__main__":
    unittest.main()
