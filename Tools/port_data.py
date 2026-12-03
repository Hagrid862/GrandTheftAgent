"""Check localized game data against the literal keys used by the source and maps."""
import ast
import csv
import re
from pathlib import Path
from types import SimpleNamespace


def format_args(value):
    args = set()
    i = 0
    while i < len(value):
        if value[i] == "`":
            if i + 1 == len(value) or value[i + 1] not in "`{}":
                raise ValueError(f"bad FText escape at character {i + 1}")
            i += 2
        elif value[i] == "}":
            raise ValueError(f"unmatched closing brace at character {i + 1}")
        elif value[i] == "{":
            end = value.find("}", i + 1)
            if end < 0:
                raise ValueError(f"unmatched opening brace at character {i + 1}")
            name = value[i + 1:end]
            if not name or not re.fullmatch(r"\w+", name):
                raise ValueError(f"invalid FText placeholder {{{name}}}")
            args.add(name)
            i = end + 1
        else:
            i += 1
    return args


def parse_table(stream, label):
    reader = csv.DictReader(stream)
    if reader.fieldnames != ["Key", "SourceString", "pl"]:
        raise ValueError(f"{label}: expected Key,SourceString,pl")
    rows = {}
    for row in reader:
        if None in row or not all((value or "").strip() for value in row.values()):
            raise ValueError(f"{label}:{reader.line_num}: missing value or extra column")
        key, english, polish = row["Key"], row["SourceString"], row["pl"]
        if key in rows:
            raise ValueError(f"{label}:{reader.line_num}: duplicate key {key!r}")
        try:
            en_args, pl_args = format_args(english), format_args(polish)
        except ValueError as error:
            raise ValueError(f"{label}:{reader.line_num}: {error}") from error
        if en_args != pl_args:
            raise ValueError(f"{label}:{reader.line_num}: {key} placeholders differ")
        rows[key] = (english, polish)
    if not rows:
        raise ValueError(f"{label}: empty table")
    return rows


def read_tables(folder):
    tables = {}
    for path in sorted(folder.glob("*.csv")):
        table = "Port." + path.stem
        with path.open(encoding="utf-8-sig", newline="") as stream:
            tables[table] = parse_table(stream, path)
    required = {"Port.Dialog", "Port.UI", "Port.Signs"}
    if missing := required - tables.keys():
        raise ValueError(f"{folder}: missing tables {sorted(missing)}")
    return tables


def require_key(tables, table, key, location):
    if table not in tables or key not in tables[table]:
        raise ValueError(f"{location}: missing {table} key {key!r}")


_TEXT_CALL = re.compile(
    r"\b(PortText::Dialog|PortText::UI|DialogString|HUDText|ARehearsalGame::Text|Text)"
    r"\s*\(\s*(?:TEXT\s*\(\s*)?\"([^\"]+)\""
)
_LINE_ARRAY = re.compile(
    r"constexpr\s+(?:FScriptLine|FLine)\s+\w+\s*\[\s*\]\s*=\s*\{(.*?)\};",
    re.S,
)
_LINE = re.compile(r'\{\s*TEXT\("([^"]+)"\)\s*,\s*TEXT\("([^"]+)"\)\s*\}')
_REGISTER = re.compile(r'LOCTABLE_FROMFILE_GAME\s*\(\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\)')


def collect_line_keys(source):
    speakers, keys = set(), set()
    for array in _LINE_ARRAY.findall(source):
        found = _LINE.findall(array)
        if len(found) != len(re.findall(r"\bTEXT\s*\(", array)) // 2:
            raise ValueError("could not read all FScriptLine/FLine entries")
        for speaker, key in found:
            speakers.add(speaker)
            keys.add(key)
    return speakers, keys


def collect_cpp_keys(sources, tables):
    refs = {"Port.Dialog": set(), "Port.UI": set()}
    all_text = []
    ewa_speakers = set()
    prefixes = {table: {key.split(".", 1)[0] + "." for key in entries if "." in key}
                for table, entries in tables.items()}
    for path, source in sources:
        source_tables = set()
        for wrapper, key in _TEXT_CALL.findall(source):
            if wrapper in {"PortText::Dialog", "DialogString"}:
                source_tables.add("Port.Dialog")
                refs["Port.Dialog"].add((key, path))
            elif wrapper in {"PortText::UI", "HUDText"}:
                source_tables.add("Port.UI")
                refs["Port.UI"].add((key, path))
            elif wrapper in {"ARehearsalGame::Text", "Text"}:
                if "Port.Rehearsal" in tables:
                    source_tables.add("Port.Rehearsal")
                    require_key(tables, "Port.Rehearsal", key, path)
        speakers, keys = collect_line_keys(source)
        if "PortGame.cpp" in path.name:
            for key in keys:
                require_key(tables, "Port.Dialog", key, path)
        if "Port.Rehearsal" in tables and "RehearsalGame" in path.name:
            source_tables.add("Port.Rehearsal")
            ewa_speakers.update(speakers)
            for key in keys:
                require_key(tables, "Port.Rehearsal", key, path)
        all_text.append((path, source))

        # Some callers select a literal into a local key variable before calling
        # HUDText/DialogString. Prefixes keep these checks scoped to table IDs.
        literals = re.findall(r'TEXT\s*\(\s*"([^"]+)"\s*\)', source)
        for key in literals:
            if key.endswith("."):
                continue
            for table in source_tables:
                if key.startswith(tuple(prefixes[table])):
                    require_key(tables, table, key, path)

    rehearsal = tables.get("Port.Rehearsal")
    if rehearsal is not None:
        # Objective and prompt methods return data keys to the Text wrapper.
        prefixes = {key.split(".", 1)[0] + "." for key in rehearsal if "." in key}
        for path, source in all_text:
            if "Rehearsal" not in path.name:
                continue
            literals = re.findall(r'TEXT\s*\(\s*"([^"]+)"\s*\)', source)
            for key in literals:
                if key.endswith("."):
                    continue
                if key in rehearsal:
                    require_key(tables, "Port.Rehearsal", key, path)
                if any(key.startswith(prefix) for prefix in prefixes):
                    require_key(tables, "Port.Rehearsal", key, path)
        for speaker in ewa_speakers:
            require_key(tables, "Port.Rehearsal", "Who." + speaker, "Rehearsal FLine speaker")

    for table, entries in refs.items():
        for key, path in entries:
            require_key(tables, table, key, path)


def check_registrations(sources, tables):
    registrations = []
    for path, source in sources:
        registrations.extend((path, *record) for record in _REGISTER.findall(source))
    found = {}
    for path, table, namespace, filename in registrations:
        if table != namespace or filename != f"PortText/{table.split('.')[-1]}.csv":
            raise ValueError(f"{path}: invalid string table registration for {table}")
        if table in found:
            raise ValueError(f"{path}: duplicate string table registration for {table}")
        found[table] = path
    if missing := tables.keys() - found.keys():
        raise ValueError(f"missing string table registrations: {sorted(missing)}")
    if extra := found.keys() - tables.keys():
        raise ValueError(f"registrations without CSV data: {sorted(extra)}")


def check_wrappers(sources, tables):
    text = "\n".join(source for _, source in sources)
    wrappers = {
        "Port.Dialog": r"PortText::Dialog\([^)]*\)\s*\{\s*return\s+FText::FromStringTable\(TEXT\(\"Port\.Dialog\"\)",
        "Port.UI": r"PortText::UI\([^)]*\)\s*\{\s*return\s+FText::FromStringTable\(TEXT\(\"Port\.UI\"\)",
    }
    has_ewa_source = any("RehearsalGame.cpp" in path.name for path, _ in sources)
    if has_ewa_source and "Port.Rehearsal" not in tables:
        raise ValueError("RehearsalGame.cpp needs Port.Rehearsal CSV data")
    if "Port.Rehearsal" in tables:
        wrappers["Port.Rehearsal"] = r"ARehearsalGame::Text\([^)]*\)\s*\{\s*return\s+FText::FromStringTable\(TEXT\(\"Port\.Rehearsal\"\)"
    for table, pattern in wrappers.items():
        if not re.search(pattern, text, re.S):
            raise ValueError(f"missing text key wrapper for {table}")


def _literal_recipe_keys(path, default_table):
    """Find string keys passed to word/sign calls and their simple loop variables."""
    tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
    dynamic_names = set()
    direct = set()
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        name = node.func.id if isinstance(node.func, ast.Name) else ""
        if name not in {"word", "sign"} or not node.args:
            continue
        invariant = any(keyword.arg == "invariant" and isinstance(keyword.value, ast.Constant)
                        and keyword.value.value is True for keyword in node.keywords)
        if invariant:
            continue
        arg = node.args[0]
        if isinstance(arg, ast.Constant) and isinstance(arg.value, str):
            table = next((kw.value.value for kw in node.keywords if kw.arg == "table"
                          and isinstance(kw.value, ast.Constant)), default_table)
            value = "Sign." + arg.value if path.name == "rehearsal_map.py" and name == "sign" else arg.value
            direct.add((table, value))
        elif isinstance(arg, ast.Name):
            dynamic_names.add(arg.id)

    for node in ast.walk(tree):
        if not isinstance(node, (ast.For, ast.comprehension)):
            continue
        names = [target.id for target in ast.walk(node.target) if isinstance(target, ast.Name)]
        if not dynamic_names.intersection(names) or not isinstance(node.iter, (ast.Tuple, ast.List)):
            continue
        index_by_name = {target.id: index for index, target in enumerate(node.target.elts)
                         if isinstance(node.target, (ast.Tuple, ast.List)) and isinstance(target, ast.Name)}
        for name in dynamic_names.intersection(index_by_name):
            index = index_by_name[name]
            for row in node.iter.elts:
                if isinstance(row, (ast.Tuple, ast.List)) and index < len(row.elts):
                    value = row.elts[index]
                    if isinstance(value, ast.Constant) and isinstance(value.value, str):
                        direct.add((default_table, "Sign." + value.value if path.name == "rehearsal_map.py" else value.value))
    return direct


def collect_map_keys(root, tables):
    scripts = [(root / "Tools/port_map.py", "Port.Signs"), (root / "Tools/grobla.py", "Port.Signs")]
    rehearsal_map = root / "Tools/rehearsal_map.py"
    if rehearsal_map.exists() and "Port.Rehearsal" not in tables:
        raise ValueError("rehearsal_map.py needs Port.Rehearsal CSV data")
    if rehearsal_map.exists():
        scripts.append((rehearsal_map, "Port.Rehearsal"))
    refs = set()
    for path, table in scripts:
        refs |= _literal_recipe_keys(path, table)

    # Execute Grobla's data-only builders so both the district and objective-site
    # sign calls, including loop-generated references, are observed directly.
    if (root / "Tools/grobla.py").exists():
        import sys
        from unittest.mock import patch

        def capture(table, key):
            refs.add((table, key))

        stub_unreal = type("UnrealStub", (), {})()
        with patch.dict(sys.modules, unreal=stub_unreal):
            namespace = {"__name__": "grobla_data"}
            exec(compile((root / "Tools/grobla.py").read_text(encoding="utf-8"), "grobla.py", "exec"), namespace)
            mesh = lambda *args, **kwargs: None
            def word(key, *args, **kwargs):
                if not kwargs.get("invariant", False):
                    capture(kwargs.get("table", "Port.Signs"), key)
                return SimpleNamespace(tags=[])
            namespace["build"](mesh, word, lambda *args, **kwargs: None)
            namespace["build_objective_sites"](mesh, word)
    for table, key in refs:
        require_key(tables, table, key, "map recipe")
    for table in ("Port.Signs", "Port.Rehearsal"):
        if table not in tables:
            continue
        expected = {key for key in tables[table] if table == "Port.Signs" or key.startswith("Sign.")}
        actual = {key for ref_table, key in refs if ref_table == table}
        if expected != actual:
            raise ValueError(f"{table} map/data keys differ: missing={sorted(expected-actual)}, extra={sorted(actual-expected)}")
    return refs


def validate_root(root):
    root = Path(root)
    tables = read_tables(root / "Content/PortText")
    sources = [(path, path.read_text(encoding="utf-8"))
               for path in sorted((root / "Source/GrandTheftAgent").rglob("*.cpp"))]
    check_registrations(sources, tables)
    check_wrappers(sources, tables)
    collect_cpp_keys(sources, tables)
    collect_map_keys(root, tables)
    return tables


def main():
    root = Path(__file__).resolve().parents[1]
    validate_root(root)
    print("PORT_DATA PASS")


if __name__ == "__main__":
    main()
