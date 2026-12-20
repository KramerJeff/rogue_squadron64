import pathlib
import re
import sys

LITERAL = re.compile(r'\brs64_milestone\(\s*"([^"]+)"\s*\)')
VARIABLE = re.compile(r'\brs64_milestone\(\s*([A-Za-z_]\w*)\s*\)')


def source_text(path):
    text = path.read_text(errors="replace")
    if path.suffix != ".patch":
        return text
    lines = []
    for line in text.splitlines():
        if line.startswith(("---", "+++", "@@", "-")):
            continue
        lines.append(line[1:])
    return "\n".join(lines)


def find_milestones(root):
    root = pathlib.Path(root)
    files = sorted((root / "port" / "patches").rglob("*.patch")) + sorted((root / "port" / "src").rglob("*.c"))
    names = set()
    for path in files:
        text = source_text(path)
        names.update(LITERAL.findall(text))
        for var in set(VARIABLE.findall(text)):
            names.update(re.findall(r'\b' + re.escape(var) + r'\s*=\s*"([^"]+)"', text))
    return sorted(names)


def render(names):
    body = "".join('    "%s",\n' % name for name in names)
    return "#include <stddef.h>\n\nconst char *const rs64_milestone_names[] = {\n" + body + "    NULL,\n};\n"


def main(argv):
    if len(argv) != 2:
        sys.stderr.write("usage: gen_milestones.py <repo> <out.c>\n")
        return 2
    names = find_milestones(argv[0])
    if not names:
        sys.stderr.write("gen_milestones: no milestones found under %s\n" % argv[0])
        return 1
    out = pathlib.Path(argv[1])
    text = render(names)
    if not out.exists() or out.read_text() != text:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
