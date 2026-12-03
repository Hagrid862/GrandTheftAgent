import io
import tempfile
import unittest
from pathlib import Path

from port_data import collect_cpp_keys, parse_table, read_tables, _literal_recipe_keys


def rows(entries):
    return {key: (value, value) for key, value in entries.items()}


class PortDataTests(unittest.TestCase):
    def test_csv_shape_and_escaped_ftext_placeholders(self):
        table = parse_table(io.StringIO('Key,SourceString,pl\nTitle,"Water `{0`} ","Woda `{0`} "\n'), "fixture.csv")
        self.assertIn("Title", table)

    def test_duplicate_keys_fail(self):
        with self.assertRaisesRegex(ValueError, "duplicate key"):
            parse_table(io.StringIO("Key,SourceString,pl\nA,One,Raz\nA,Two,Dwa\n"), "fixture.csv")

    def test_placeholder_mismatch_fails(self):
        with self.assertRaisesRegex(ValueError, "placeholders differ"):
            parse_table(io.StringIO("Key,SourceString,pl\nDistance,{0} m,{1} m\n"), "fixture.csv")

    def test_wrappers_and_scene_lines_must_resolve(self):
        tables = {"Port.Dialog": rows({"Line.One": "one", "Who.Maja": "Maja"}),
                  "Port.UI": rows({"Controls": "Controls"}),
                  "Port.Rehearsal": rows({"Line.One": "one", "Who.Maja": "Maja", "Controls": "Controls"})}
        sources = [(Path("PortGame.cpp"), 'constexpr FPortScriptLine Part[] = {{TEXT("IGA"), TEXT("Missing.Line")}};\n'
                   'FText X = PortText::Dialog(TEXT("Line.One"));')]
        with self.assertRaisesRegex(ValueError, "Missing.Line"):
            collect_cpp_keys(sources, tables)

    def test_missing_ewa_hud_instructions_are_rejected(self):
        root = Path(__file__).resolve().parents[1]
        hud = root / "Source/GrandTheftAgent/RehearsalHUD.cpp"
        for key in ("Choice", "Continue"):
            with self.subTest(key=key):
                tables = read_tables(root / "Content/PortText")
                del tables["Port.Rehearsal"][key]
                with self.assertRaisesRegex(ValueError, key):
                    collect_cpp_keys([(hud, hud.read_text())], tables)

    def test_ewa_speaker_prefix_and_map_loop_sign(self):
        tables = {"Port.Dialog": rows({"Line.One": "one"}), "Port.UI": rows({"Controls": "Controls"}),
                  "Port.Rehearsal": rows({"Line.One": "one", "Who.Maja": "Maja", "Sign.Flat": "Flat",
                                           "Controls": "Controls"})}
        sources = [(Path("RehearsalGame.cpp"), 'constexpr FPortScriptLine Room[] = {{TEXT("Maja"), TEXT("Line.One")}};\n'
                   'return Text(*(TEXT("Who.") + FString(Room[0].Who)));'),
                   (Path("RehearsalHUD.cpp"), 'Text(TEXT("Controls"));')]
        collect_cpp_keys(sources, tables)
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "rehearsal_map.py"
            path.write_text('def sign(key): return word("Sign." + key, table="Port.Rehearsal")\n'
                            'for x, key in ((0, "Flat"),): sign(key)\n', encoding="utf-8")
            self.assertIn(("Port.Rehearsal", "Sign.Flat"), _literal_recipe_keys(path, "Port.Rehearsal"))


if __name__ == "__main__":
    unittest.main()
