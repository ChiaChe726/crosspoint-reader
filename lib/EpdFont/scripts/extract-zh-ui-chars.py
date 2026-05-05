#!/usr/bin/env python3
"""
Extract every CJK codepoint that actually appears in chinese.yaml.
Output (stdout) is the concatenated character set, useful as input to
pyftsubset --text=... when re-subsetting NotoSansCJKtc-zh-ui-subset.ttf.

Usage:
    python3 extract-zh-ui-chars.py > /tmp/zh-ui-chars.txt
"""
import re
import sys
from pathlib import Path

# Resolve chinese.yaml relative to this script's location
yaml_path = Path(__file__).resolve().parent.parent.parent.parent / \
    "lib" / "I18n" / "translations" / "chinese.yaml"
text = yaml_path.read_text(encoding="utf-8")
values = re.findall(r':\s*"([^"]*)"', text)
all_text = "".join(values)
cjk = sorted(set(c for c in all_text if 0x4E00 <= ord(c) <= 0x9FFF))
sys.stdout.write("".join(cjk))
print(f"\n# {len(cjk)} unique CJK codepoints", file=sys.stderr)
