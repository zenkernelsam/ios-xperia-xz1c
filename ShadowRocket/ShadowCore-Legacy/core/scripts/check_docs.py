#!/usr/bin/env python3
"""Check that the two handovers describe the tree that is actually here.

A handover is the one document whose failures are silent: a file list that stopped being true reads
exactly like one that is. So the checks below are mechanical, and two-directional where both halves
can rot - a path the docs name and the tree does not have, and a module the tree has that no handover
mentions.

    python3 scripts/check_docs.py        # exit 1 with every disagreement listed

What it checks, and what it deliberately does not:

1. **Every module on disk is named in a handover.** The direction that catches drift: a new
   `src/*.rs` that nobody wrote down is a module the next reader has to find by listing. Every root
   is checked the same way, the frontend's and the platform's included - a workspace member that no
   document mentions is exactly the drift this is for.
2. **Every path a handover names exists**, brace lists (`src/{a.rs,b.rs}`) expanded first, and a path
   is allowed to be relative to the crate or to the handover's own directory - the docs write both.
3. **Every interop section is named in a handover** (by its first word), because that list is how the
   reader knows what the gate covers.
4. **Every config key the parser accepts is named in a handover**, together with the JSON names of the
   node and top-level fields. A key nothing documents is a capability a config can use and a reader
   cannot find.

Not checked: prose. This says the inventories agree with the tree, not that every sentence is true -
that is what the rest of the file, and the tests it points at, are for.

One convention, because a checker that cannot be told "this is an example" forces the handovers to
stop giving examples: **a line that says `例如`/`例：` is describing a shape, not claiming a file**, and
its paths are skipped. The marker is greppable on purpose - marking a real claim as an example is a
thing a reviewer can see.
"""

import os
import re
import sys

DOCS = ["../SUPER_HANDOVER.md", "../HANDOVER_WINDOWS.md", "../KERNEL_PLAN.md"]
CRATE = "."
failures = []


def read(path):
    try:
        return open(path, encoding="utf-8").read()
    except OSError as e:
        failures.append(f"{path}: {e}")
        return ""


def expand(token):
    """`src/backend/{mod.rs,ss.rs}` -> the two paths it names, recursively."""
    m = re.search(r"\{([^{}]*)\}", token)
    if not m:
        return [token]
    out = []
    for part in m.group(1).split(","):
        out.extend(expand(token[: m.start()] + part.strip() + token[m.end() :]))
    return out


def check_modules_are_named(docs):
    """1. Every source file the crate builds from is mentioned somewhere."""
    for root in ("src", "scripts", "cli/src", "platform/src"):
        for base, _dirs, files in os.walk(root):
            for name in sorted(files):
                if not name.endswith((".rs", ".sh", ".py", ".go", ".tsv")):
                    continue
                rel = os.path.join(base, name)
                if not any(name in text for text in docs.values()):
                    failures.append(f"{rel}: no handover names it")


# A line that says "for example" is showing a shape; its paths are not claims about the tree.
ILLUSTRATIVE = ("例如", "例：", "e.g.")


def check_named_paths_exist(docs):
    """2. Every path-looking token exists (relative to the crate or to ShadowCore/)."""
    # The four roots the module walk covers, so a path in a handover is checked in the crate that
    # owns it: the kernel's `src/`, the harness's `scripts/`, the frontend's `cli/src/`, and the
    # platform seam's `platform/src/`.
    token = re.compile(r"(?:core/)?(?:(?:cli/|platform/)?src|scripts)/[A-Za-z0-9_./{},-]+")
    seen = set()
    for path, text in docs.items():
        for line in text.splitlines():
            if any(mark in line for mark in ILLUSTRATIVE):
                continue
            for raw in token.findall(line):
                for one in expand(raw):
                    if not one.endswith((".rs", ".sh", ".py", ".go", ".tsv")):
                        continue
                    if one in seen:
                        continue
                    seen.add(one)
                    stripped = one[len("core/") :] if one.startswith("core/") else one
                    # The docs write paths relative to the crate and relative to their own directory,
                    # because both are true depending on which section you are reading.
                    if not any(
                        os.path.exists(os.path.join(base, stripped)) for base in (CRATE, "..")
                    ):
                        failures.append(f"{path}: names {one}, which is not here")


def check_interop_sections(docs):
    """3. Every `=== name ===` section the harness runs is named in a handover."""
    script = read("scripts/interop.sh")
    for section in re.findall(r"===\s*([^=]+?)\s*===", script):
        if "$" in section:
            continue  # the per-cipher loop, whose name is built at run time
        first = section.split()[0]
        if not any(first in text for text in docs.values()):
            failures.append(f"interop section {section!r}: no handover names it")


def check_config_keys_are_named(docs):
    """4. Every key=value key, and every JSON name a node carries, is named in a handover."""
    config = read("src/config.rs")
    node = read("src/backend/mod.rs")
    keys = set(re.findall(r'^\s+"([a-z_0-9]+)"\s*=>', config, re.M))
    names = set(re.findall(r'^\s+pub ([a-z_0-9]+):', config, re.M))
    names |= set(re.findall(r'^\s+pub ([a-z_0-9]+):', node, re.M))
    names |= set(re.findall(r'(?:rename|alias)\s*=\s*"([A-Za-z_0-9]+)"', node))
    # A struct field is written in snake_case and read from JSON under its own name unless renamed.
    for name in sorted(keys | names):
        if name in ("kind", "class", "build", "depth"):
            continue  # registry rows, not config
        if not any(name in text for text in docs.values()):
            failures.append(f"config accepts {name!r}: no handover names it")


def main():
    docs = {path: read(path) for path in DOCS}
    check_modules_are_named(docs)
    check_named_paths_exist(docs)
    check_interop_sections(docs)
    check_config_keys_are_named(docs)

    if failures:
        print("[docs] the handovers and the tree disagree:")
        for line in failures:
            print(f"  {line}")
        print(f"[docs] {len(failures)} disagreement(s)")
        return 1
    print(
        "[docs] PASS - the handovers and the plan name every module, path, interop section and"
        " config key"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
