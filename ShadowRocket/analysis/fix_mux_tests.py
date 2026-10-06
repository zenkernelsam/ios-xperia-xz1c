import re

# One-off: the mux session's tests treated `drain()`'s concatenated buffer as if it were one datagram.
# That was survivable while the wire was bare, because KCP parses segments itself; with a cipher on the
# frame there is no length to split on, so the tests have to send datagrams the way a socket does.
path = "src/mux_session.rs"
source = open(path).read()

# The datagram form on this session too.
drain = re.compile(
    r"(pub fn drain\(&mut self\) -> Vec<u8> \{\s*\n\s*self\.kcp\.drain\(\)\s*\n\s*\})"
)
source, added = drain.subn(
    r"""\1

    /// The same, still in datagrams - which is the only shape a caller may hand back to a peer that
    /// wears a cipher, because a frame carries no length of its own to split a concatenation on.
    pub fn drain_datagrams(&mut self) -> Vec<Vec<u8>> {
        self.kcp.drain_datagrams()
    }""",
    source,
)
print("drain_datagrams added:", added)

# Every `let x = y.drain(); if !x.is_empty() { z.feed(&x) }` becomes a per-datagram loop.
plain = re.compile(
    r"let (\w+) = (\w+)\.drain\(\);\s*\n\s*if !\1\.is_empty\(\) \{\s*\n\s*"
    r"(\w+)\.feed\(&\1\)\.expect\(\"([^\"]+)\"\);\s*\n\s*\}"
)


def loop(match):
    _, sender, receiver, what = match.groups()
    return (
        f"for datagram in {sender}.drain_datagrams() {{\n"
        f"                {receiver}.feed(&datagram).expect(\"{what}\");\n"
        f"            }}"
    )


source, rewritten = plain.subn(loop, source)
print("loops rewritten:", rewritten)

# The one that drops datagrams on purpose has a body of its own.
dropped = re.compile(
    r"let to_b = a\.drain\(\);\s*\n\s*if !to_b\.is_empty\(\) \{\s*\n\s*"
    r"// The first two datagrams are thrown away: nothing arrives, so KCP resends\.\s*\n\s*"
    r"if dropped < 2 \{\s*\n\s*dropped \+= 1;\s*\n\s*\} else \{\s*\n\s*"
    r"b\.feed\(&to_b\)\.expect\(\"b takes it\"\);\s*\n\s*\}\s*\n\s*\}"
)
source, dropped_count = dropped.subn(
    """for datagram in a.drain_datagrams() {
                // The first two datagrams are thrown away: nothing arrives, so KCP resends.
                if dropped < 2 {
                    dropped += 1;
                } else {
                    b.feed(&datagram).expect("b takes it");
                }
            }""",
    source,
)
print("the dropping loop rewritten:", dropped_count)

# Tune stopped being Copy when it grew the cipher's key, so a test that builds two sessions from one
# tune clones it. Both uses, because the second is the one that would otherwise move it.
source = re.sub(
    r"Session::new\((\d+), (tune|plain)\)\.", r"Session::new(\1, \2.clone()).", source
)
print("tune clones:", len(re.findall(r"Session::new\(\d+, (tune|plain)\.clone\(\)\)", source)))

open(path, "w").write(source)
print("drain() left:", len(re.findall(r"\.drain\(\)", source)))