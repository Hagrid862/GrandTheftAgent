"""Recognize missing game content in the packaged Unreal log."""
import re

_MISSING = re.compile(
    r"(?:ERROR: The map|Log(?:Load|Linker|LevelStreaming|Streaming|UObjectGlobals): (?:Warning|Error):"
    r".*(?:SkipPackage:|Failed to (?:enter|find|load)|Couldn.t find file))"
    r".*?(?P<asset>/Game/Port/[A-Za-z0-9_/-]+(?:\.[A-Za-z0-9_/-]+)*)"
    r"|LogStringTable: (?:Warning|Error):.*?(?P<table>Port\.(?:Dialog|UI|Signs|Rehearsal))",
    re.IGNORECASE,
)


class MissingContent(RuntimeError):
    def __init__(self, path, asset):
        self.asset = asset
        super().__init__(f"Missing packaged content {asset}. See {path}")


def check_content(path, output, expected_missing=None):
    observed = False
    for match in _MISSING.finditer(output):
        asset = match["asset"] or match["table"]
        if asset != expected_missing:
            raise MissingContent(path, asset)
        observed = True
    if expected_missing and not observed:
        raise RuntimeError(f"No engine error for missing asset {expected_missing}. See {path}")
