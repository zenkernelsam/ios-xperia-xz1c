#!/usr/bin/env python3
"""Generate the HPACK tables in src/h2.rs from RFC 7541's own text.

The tables are the standard's, so they are read out of the standard rather than transcribed by
hand: 61 static entries and 257 Huffman codes are far past the number a person can copy without
making a mistake, and a mistake there is a decoder that works on most input.

    curl -O https://www.rfc-editor.org/rfc/rfc7541.txt
    python3 core/scripts/gen_hpack_tables.py rfc7541.txt

The tables are written between the @@HPACK-TABLES-BEGIN and @@HPACK-TABLES-END markers in
`core/src/h2.rs`, so running this again rewrites them and nothing else. What says the generation
was right is the RFC's own examples, which are tests in that file.
"""

import re
import sys

BEGIN = "// @@HPACK-TABLES-BEGIN"
END = "// @@HPACK-TABLES-END"


def read_static(lines):
    """Appendix A's table: `| index | name | value |`."""
    table = {}
    for line in lines:
        m = re.match(r"\s*\|\s*(\d+)\s*\|\s*([:a-z0-9\-]+)\s*\|\s*([^|]*?)\s*\|\s*$", line)
        if m and 1 <= int(m.group(1)) <= 61:
            table[int(m.group(1))] = (m.group(2), m.group(3))
    return table


def read_huffman(lines):
    """Appendix B's table: a symbol, its code as hex, and its length in bits."""
    table = {}
    row = re.compile(r"^\s*(\S.*?)\s*\|[01|]+\s+([0-9a-f]+)\s*\[\s*(\d+)\]\s*$")
    for line in lines:
        m = row.match(line)
        if not m:
            continue
        sym = re.search(r"\(\s*(\d+)\s*\)", m.group(1))
        if sym:
            table[int(sym.group(1))] = (int(m.group(2), 16), int(m.group(3)))
    return table


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 1
    lines = open(sys.argv[1], encoding="utf-8", errors="replace").read().split("\n")

    static = read_static(lines)
    huffman = read_huffman(lines)
    missing = [i for i in range(257) if i not in huffman]
    if len(static) != 61 or missing:
        raise SystemExit(f"the tables did not read: {len(static)} static, missing {missing[:8]}")
    # Two rows the RFC states in words as well as in the table, so a bad parse is caught here.
    assert huffman[47] == (0x18, 6) and huffman[256] == (0x3FFFFFFF, 30), "the parse is off"

    out = []
    out.append(
        "/// RFC 7541 Appendix A, in index order. Index 0 is unused: HPACK's indices are 1-based.\n"
    )
    out.append("///\n")
    out.append(
        "/// Generated from the RFC's own tables by `scripts/gen_hpack_tables.py` rather than\n"
    )
    out.append(
        "/// transcribed by hand; the RFC's example vectors in the tests below are what says the\n"
    )
    out.append("/// generation was right.\n")
    out.append("const STATIC: [(&str, &str); 62] = [\n    (\"\", \"\"),\n")
    for i in range(1, 62):
        out.append('    ("%s", "%s"),\n' % static[i])
    out.append("];\n\n")
    out.append(
        "/// RFC 7541 Appendix B: (code aligned to the LSB, bit length) per symbol; 256 is EOS.\n"
    )
    out.append("const HUFFMAN: [(u32, u8); 257] = [\n")
    for i in range(0, 257, 6):
        row = ", ".join("(0x%x, %d)" % huffman[j] for j in range(i, min(i + 6, 257)))
        out.append("    " + row + ",\n")
    out.append("];\n")
    block = "".join(out)

    path = "core/src/h2.rs"
    source = open(path, encoding="utf-8").read()
    start = source.index(BEGIN)
    end = source.index(END)
    if END not in source[start:]:
        raise SystemExit(f"{path} has no end marker")
    open(path, "w", encoding="utf-8").write(
        source[: start + len(BEGIN) + 1] + block + source[end:]
    )
    print(f"wrote {len(static)} static entries and {len(huffman)} huffman codes into {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
