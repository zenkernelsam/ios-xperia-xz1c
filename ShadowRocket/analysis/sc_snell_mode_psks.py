"""Find one psk per mix mode, so the shaped interop can cover all three rules.

A third implementation of the profile, written from the same engine evidence as the Rust one: if this
and `snell_v6_profile.rs` disagree, one of them is wrong, and the peer is what settles which.

Scratch, not part of any build: run it next to `sc_snell_modes.sh`.
"""
import hashlib

M = (1 << 64) - 1
GAMMA = 0x9E3779B97F4A7C15
DOMAIN_MUL = 0xD6E8FEB86659FD93
NS_ADD = 0xA0761D6478BD642F
COEF_B = 0x589965CC75374CC3
ADD_B = 0x33A213EC50FFE2E9
COEF_A = 0xE7037ED1A0B428DB
ADD_A = 0x8F3907F7B2B80C35
SEED = bytes.fromhex("8d41a7135ce209bb702fd6943318c06e4a9125fdb80377ac")
SEEDS = {
    5: 0xB46C2E7D9A1538F1,   # profile
    0: 0x5D9217C083E64AB9,   # prefix
    2: 0xA71F0C54D8396E2B,   # motif
    3: 0x3E8A91B52740F6CD,   # salt
    16: 0xC9F4260B7D1E835A,  # mix
    21: 0x62D0B5E19C4A783F,  # chunk
    28: 0x917B3C48E6A205D4,  # write
}


def sm64(x):
    x &= M
    x ^= x >> 30
    x = (x * 0xBF58476D1CE4E5B9) & M
    x ^= x >> 27
    x = (x * 0x94D049BB133111EB) & M
    x ^= x >> 31
    return x & M


def rotl(x, n):
    return ((x << n) | (x >> (64 - n))) & M


def rotr(x, n):
    return ((x >> n) | (x << (64 - n))) & M


def nsp(secret, label, seed):
    w = [int.from_bytes(secret[i * 8:i * 8 + 8], "little") for i in range(4)]
    mixed = ((label * DOMAIN_MUL) & M) ^ ((seed + NS_ADD) & M) ^ w[0] \
        ^ ((w[1] + GAMMA) & M) ^ rotl(w[2], 17) ^ rotr(w[3], 11)
    return sm64(mixed)


def fold(ns, label, a, b):
    x = (ns ^ ((b * COEF_B + ADD_B) & M) ^ ((label * GAMMA) & M) ^ ((a * COEF_A + ADD_A) & M)) & M
    y = sm64(x)
    return (y ^ (y >> 32)) & 0xFFFFFFFF


def family(label):
    if label in (0, 1, 14, 15, 33, 34):
        return 0
    if label == 2:
        return 2
    if 16 <= label <= 20:
        return 16
    if 21 <= label <= 26:
        return 21
    if label >= 28:
        return 28
    return 5


def pick(raw, lo, hi):
    return lo + raw % (hi - lo + 1)


def mix_shape(psk):
    secret = hashlib.blake2b(SEED + psk, digest_size=32).digest()
    n = {k: nsp(secret, k, v) for k, v in SEEDS.items()}
    st = lambda label, dom: fold(n[family(label)], label, 0, dom)  # noqa: E731
    rounds = pick(st(17, 0), 1, 3)
    stride = pick(st(18, 0), 2, 13)
    offbase = pick(st(19, 0), 0, 15)
    block = pick(st(20, 0), 8, 0x40)
    hs_min = pick(st(14, 0x7053), 0x10, 0x60)
    hs_max = min(hs_min + pick(st(15, 0x7053), 0x10, 0xA0), 0x80)
    hs_min = min(hs_min, hs_max)
    salt_block = 16 + pick(st(33, 0x7053), hs_min, hs_max)
    return st(16, 0) % 3, rounds, stride, offbase, block, salt_block


if __name__ == "__main__":
    found = {}
    i = 0
    while len(found) < 3 and i < 5000:
        psk = ("shadowcore-mix-%d" % i).encode()
        mode = mix_shape(psk)[0]
        if mode not in found:
            found[mode] = psk
        i += 1
    for mode in sorted(found):
        psk = found[mode]
        m, rounds, stride, offbase, block, salt = mix_shape(psk)
        print("%s %d rounds=%d stride=%d offbase=%d block=%d salt_block=%d"
              % (psk.decode(), m, rounds, stride, offbase, block, salt))
