#!/usr/bin/env python3
"""Helper to update TOML key=value lines in place (prevents duplicate keys and keeps globals above [sections])."""
import re


def apply(text: str, keys: dict[str, str]) -> str:
    remaining = dict(keys)
    lines = text.splitlines(keepends=True)
    out = []
    inserted = False
    for line in lines:
        stripped = line.lstrip()
        if not inserted and stripped.startswith('['):
            if remaining:
                for k, v in list(remaining.items()):
                    out.append(f'{k} = {v}\n')
                remaining.clear()
            inserted = True
        if stripped and not stripped.startswith('#') and not stripped.startswith('['):
            for k in list(remaining.keys()):
                m = re.match(rf'^(\s*{re.escape(k)}\s*=\s*)([^#\r\n]*)(.*)$', line)
                if m:
                    eol = '\r\n' if line.endswith('\r\n') else '\n'
                    line = f'{m.group(1)}{remaining.pop(k)}{m.group(3)}{eol}'
                    break
        out.append(line)
    if remaining:
        if out and not out[-1].endswith('\n'):
            out.append('\n')
        for k, v in remaining.items():
            out.append(f'{k} = {v}\n')
    return ''.join(out)
