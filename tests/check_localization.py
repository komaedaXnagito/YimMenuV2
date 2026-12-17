"""Check the built-in Chinese UI catalog without starting the game."""

import re
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "src"
MANAGER = SRC / "core/frontend/manager"
LITERAL = r'"((?:\\.|[^"\\])*)"'
ENTRY = re.compile(r"\{\s*" + LITERAL + r",\s*" + LITERAL + r"\s*\}")
PLACEHOLDER = re.compile(r"%[- +#0\d.*hljztL]*[a-zA-Z%]|\{[^}]*\}")
LOOKUP = re.compile(
    r"(?:\bTR|Localization::(?:TrWithId|Format)|Notifications::Show|"
    r"make_shared<(?:Group|Category|TabItem|CollapsingHeaderItem|Button)>)\(\s*" + LITERAL
)
COMMAND = re.compile(r'\b\w+\s+_\w*\s*[({]\s*"[^"]*"\s*,\s*' + LITERAL + r",\s*" + LITERAL)
MESSAGE = re.compile(r'Notifications::Show\(\s*"[^"]+",\s*' + LITERAL)
OPTION = re.compile(r'\{[^{}\n",]+,\s*' + LITERAL + r"\s*\}")


def catalog():
    source = (MANAGER / "Localization.cpp").read_text(encoding="utf-8")
    includes = re.findall(r'#include "(zh/[^"]+\.inc)"', source)
    for name in includes:
        source += "\n" + (MANAGER / name).read_text(encoding="utf-8")
    translations = {}
    for key, value in ENTRY.findall(source):
        if not value or key in translations:
            raise ValueError(f"Empty or duplicate translation for {key!r}")
        if PLACEHOLDER.findall(key) != PLACEHOLDER.findall(value):
            raise ValueError(f"Format mismatch for {key!r} and {value!r}")
        translations[key] = value
    return translations


def labels(path):
    source = path.read_text(encoding="utf-8")
    source = re.sub(r"(?m)^\s*//.*$", "", source)
    # Concatenate adjacent C++ string literals such as the first-run notice.
    source = re.sub(r'(?<!\\)"\s*\n\s*"', "", source)
    yield from LOOKUP.findall(source)
    yield from MESSAGE.findall(source)
    yield from re.findall(r'CommandItem>\(\s*"[^"]*"_J,\s*' + LITERAL, source)
    for label, hint in COMMAND.findall(source):
        yield label
        yield hint
    if "ListCommand " in source:
        yield from OPTION.findall(source)


if __name__ == "__main__":
    translations = catalog()
    checked = set()
    missing = set()
    for path in SRC.rglob("*"):
        if path.suffix not in {".cpp", ".hpp"} or "fonts" in path.parts or path.name == "Localization.cpp":
            continue
        for label in labels(path):
            key = label.partition("##")[0]
            if not key.strip() or key == "YimMenuV2" or not key.isascii():
                continue
            checked.add(key)
            if key not in translations:
                missing.add(f"{path.relative_to(SRC)}  {key!r}")
    if missing:
        raise SystemExit("\n".join(sorted(missing)))
    print(f"{len(translations)} translations, {len(checked)} distinct static labels checked.")
