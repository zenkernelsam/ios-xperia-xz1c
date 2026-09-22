//! Minimal short-Weierstrass EC over `num-bigint` — covers the curves ring
//! does not expose as raw-scalar operations: P-521 ECDH (ring has no P-521
//! agreement) and ECDSA signing from raw private scalars (ring only signs
//! from PKCS#8).
//!
//! Constant-time is not attempted — these paths run once per connection
//! (host-key verify, pubkey auth), matching the binary's use of them.

use num_bigint::{BigInt, BigUint, Sign};
use num_traits::{One, Signed, Zero};

/// Curve parameters — `a` is always `p - 3` (the NIST curves).
pub(crate) struct Curve {
    pub name: &'static str,
    /// SSH host-key algorithm name for this curve.
    pub algo: &'static str,
    pub p: BigUint,
    pub b: BigUint,
    pub n: BigUint,
    gx: BigUint,
    gy: BigUint,
    /// Field element byte length.
    pub len: usize,
}

fn h(s: &str) -> Vec<u8> {
    let s: String = s.chars().filter(|c| !c.is_whitespace()).collect();
    (0..s.len())
        .step_by(2)
        .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
        .collect()
}

fn u(s: &str) -> BigUint {
    BigUint::from_bytes_be(&h(s))
}

fn curve(
    name: &'static str,
    p: &str,
    b: &str,
    n: &str,
    gx: &str,
    gy: &str,
    len: usize,
) -> Curve {
    Curve {
        name,
        algo: match name {
            "nistp256" => "ecdsa-sha2-nistp256",
            "nistp384" => "ecdsa-sha2-nistp384",
            _ => "ecdsa-sha2-nistp521",
        },
        p: u(p),
        b: u(b),
        n: u(n),
        gx: u(gx),
        gy: u(gy),
        len,
    }
}

fn p256() -> Curve {
    curve(
        "nistp256",
        "FFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF",
        "5AC635D8AA3A93E7B3EBBD55769886BC651D06B0CC53B0F63BCE3C3E27D2604B",
        "FFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551",
        "6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296",
        "4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5",
        32,
    )
}

fn p384() -> Curve {
    curve(
        "nistp384",
        "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFE\
         FFFFFFFF0000000000000000FFFFFFFF",
        "B3312FA7E23EE7E4988E056BE3F82D19181D9C6EFE8141120314088F5013875A\
         C656398D8A2ED19D2A85C8EDD3EC2AEF",
        "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFC7634D81F4372DDF\
         581A0DB248B0A77AECEC196ACCC52973",
        "AA87CA22BE8B05378EB1C71EF320AD746E1D3B628BA79B9859F741E082542A38\
         5502F25DBF55296C3A545E3872760AB7",
        "3617DE4A96262C6F5D9E98BF9292DC29F8F41DBD289A147CE9DA3113B5F0B8C0\
         0A60B1CE1D7E819D7A431D7C90EA0E5F",
        48,
    )
}

fn p521() -> Curve {
    // Canonical P-521 (SECG secp521r1), 66-byte field elements.
    curve(
        "nistp521",
        "01FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF\
         FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF\
         FFFF",
        "0051953EB9618E1C9A1F929A21A0B68540EEA2DA725B99B315F3B8B489918EF1\
         09E156193951EC7E937B1652C0BD3BB1BF073573DF883D2C34F1EF451FD46B50\
         3F00",
        "01FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF\
         FFFA51868783BF2F966B7FCC0148F709A5D03BB5C9B8899C47AEBB6FB71E9138\
         6409",
        "00C6858E06B70404E9CD9E3ECB662395B4429C648139053FB521F828AF606B4D\
         3DBAA14B5E77EFE75928FE1DC127A2FFA8DE3348B3C1856A429BF97E7E31C2E5\
         BD66",
        "011839296A789A3BC0045C8A5FB42C7D1BD998F54449579B446817AFBD17273E\
         662C97EE72995EF42640C550B9013FAD0761353C7086A272C24088BE94769FD1\
         6650",
        66,
    )
}

use std::sync::OnceLock;
static C256: OnceLock<Curve> = OnceLock::new();
static C384: OnceLock<Curve> = OnceLock::new();
static C521: OnceLock<Curve> = OnceLock::new();
pub(crate) fn p256c() -> &'static Curve {
    C256.get_or_init(p256)
}
pub(crate) fn p384c() -> &'static Curve {
    C384.get_or_init(p384)
}
pub(crate) fn p521c() -> &'static Curve {
    C521.get_or_init(p521)
}

/// Resolve a curve by its SSH wire name.
pub(crate) fn by_name(name: &str) -> Option<&'static Curve> {
    match name {
        "nistp256" => Some(p256c()),
        "nistp384" => Some(p384c()),
        "nistp521" => Some(p521c()),
        _ => None,
    }
}

#[derive(Clone)]
pub(crate) struct Point {
    pub x: BigUint,
    pub y: BigUint,
    pub inf: bool,
}

impl Curve {
    pub fn g(&self) -> Point {
        Point {
            x: self.gx.clone(),
            y: self.gy.clone(),
            inf: false,
        }
    }
}

// --- field arithmetic -------------------------------------------------------

fn fadd(c: &Curve, a: &BigUint, b: &BigUint) -> BigUint {
    (a + b) % &c.p
}

fn fsub(c: &Curve, a: &BigUint, b: &BigUint) -> BigUint {
    if a >= b {
        (a - b) % &c.p
    } else {
        (&c.p + a - b) % &c.p
    }
}

fn fmul(c: &Curve, a: &BigUint, b: &BigUint) -> BigUint {
    (a * b) % &c.p
}

/// Modular inverse via extended Euclid on BigInt.
fn finv(p: &BigUint, a: &BigUint) -> BigUint {
    let m = BigInt::from_biguint(Sign::Plus, p.clone());
    let mut t = BigInt::zero();
    let mut newt = BigInt::one();
    let mut r = m.clone();
    let mut newr = BigInt::from_biguint(Sign::Plus, a.clone());
    while !newr.is_zero() {
        let q = &r / &newr;
        let tmp_t = &t - &q * &newt;
        t = newt;
        newt = tmp_t;
        let tmp_r = &r - &q * &newr;
        r = newr;
        newr = tmp_r;
    }
    if t.is_negative() {
        t += &m;
    }
    t.to_biguint().unwrap() % p
}

// --- affine point ops (fine at this scale) ---------------------------------

fn dbl(c: &Curve, pt: &Point) -> Point {
    if pt.inf || pt.y.is_zero() {
        return Point {
            x: BigUint::zero(),
            y: BigUint::zero(),
            inf: true,
        };
    }
    // a = -3 mod p for all NIST curves
    let a = fsub(c, &c.p, &BigUint::from(3u32));
    let num = fadd(
        c,
        &fmul(c, &BigUint::from(3u32), &fmul(c, &pt.x, &pt.x)),
        &a,
    );
    let den = finv(&c.p, &fmul(c, &BigUint::from(2u32), &pt.y));
    let lam = fmul(c, &num, &den);
    let x3 = fsub(c, &fsub(c, &fmul(c, &lam, &lam), &pt.x), &pt.x);
    let y3 = fsub(
        c,
        &fmul(c, &lam, &fsub(c, &pt.x, &x3)),
        &pt.y,
    );
    Point {
        x: x3,
        y: y3,
        inf: false,
    }
}

fn add(c: &Curve, p1: &Point, p2: &Point) -> Point {
    if p1.inf {
        return p2.clone();
    }
    if p2.inf {
        return p1.clone();
    }
    if p1.x == p2.x {
        if fadd(c, &p1.y, &p2.y).is_zero() {
            return Point {
                x: BigUint::zero(),
                y: BigUint::zero(),
                inf: true,
            };
        }
        return dbl(c, p1);
    }
    let lam = fmul(c, &fsub(c, &p2.y, &p1.y), &finv(&c.p, &fsub(c, &p2.x, &p1.x)));
    let x3 = fsub(c, &fsub(c, &fmul(c, &lam, &lam), &p1.x), &p2.x);
    let y3 = fsub(c, &fmul(c, &lam, &fsub(c, &p1.x, &x3)), &p1.y);
    Point {
        x: x3,
        y: y3,
        inf: false,
    }
}

pub(crate) fn scalar_mul(c: &Curve, k: &BigUint, p: &Point) -> Option<Point> {
    if k.is_zero() {
        return None;
    }
    let mut acc = Point {
        x: BigUint::zero(),
        y: BigUint::zero(),
        inf: true,
    };
    let mut base = p.clone();
    let bits = k.bits();
    for i in 0..bits {
        if k.bit(i) {
            acc = add(c, &acc, &base);
        }
        base = dbl(c, &base);
    }
    Some(acc)
}

pub(crate) fn encode_point(c: &Curve, p: &Point) -> Vec<u8> {
    let mut out = Vec::with_capacity(1 + 2 * c.len);
    out.push(4);
    out.extend_from_slice(&pad(&p.x, c.len));
    out.extend_from_slice(&pad(&p.y, c.len));
    out
}

fn pad(v: &BigUint, len: usize) -> Vec<u8> {
    let b = v.to_bytes_be();
    let mut out = vec![0u8; len.saturating_sub(b.len())];
    out.extend_from_slice(&b);
    out
}

pub(crate) fn decode_point(c: &Curve, data: &[u8]) -> Option<Point> {
    if data.len() != 1 + 2 * c.len || data[0] != 4 {
        return None;
    }
    let x = BigUint::from_bytes_be(&data[1..1 + c.len]);
    let y = BigUint::from_bytes_be(&data[1 + c.len..]);
    // on-curve check: y^2 == x^3 - 3x + b
    let lhs = fmul(c, &y, &y);
    let x3 = fmul(c, &fmul(c, &x, &x), &x);
    let rhs = fadd(
        c,
        &fsub(c, &x3, &fmul(c, &BigUint::from(3u32), &x)),
        &c.b,
    );
    if lhs != rhs {
        return None;
    }
    Some(Point {
        x,
        y,
        inf: false,
    })
}

// --- ECDSA ------------------------------------------------------------------

/// RFC 6979-free signing — random k, matching the binary's RNG-driven signer.
pub(crate) fn ecdsa_sign(
    c: &Curve,
    d: &BigUint,
    digest: &[u8],
) -> Option<(BigUint, BigUint)> {
    loop {
        let mut kb = vec![0u8; c.len];
        let _ = getrandom::fill(&mut kb);
        let k = BigUint::from_bytes_be(&kb) % &c.n;
        if k.is_zero() {
            continue;
        }
        let rpt = scalar_mul(c, &k, &c.g())?;
        let r = rpt.x % &c.n;
        if r.is_zero() {
            continue;
        }
        let z = BigUint::from_bytes_be(digest) % &c.n;
        let kinv = finv(&c.n, &k);
        // s = (z + r·d)·k⁻¹ mod n  — reuse fmul since n-mul is the same shape
        let s = {
            let rd = (&r * d) % &c.n;
            let zrd = (&z + &rd) % &c.n;
            (&zrd * &kinv) % &c.n
        };
        if s.is_zero() {
            continue;
        }
        return Some((r, s));
    }
}

pub(crate) fn ecdsa_verify(
    c: &Curve,
    q: &Point,
    digest: &[u8],
    r: &BigUint,
    s: &BigUint,
) -> bool {
    if r.is_zero() || s.is_zero() || r >= &c.n || s >= &c.n {
        return false;
    }
    let z = BigUint::from_bytes_be(digest) % &c.n;
    let w = finv(&c.n, s);
    let u1 = (&z * &w) % &c.n;
    let u2 = (r * &w) % &c.n;
    let p1 = match scalar_mul(c, &u1, &c.g()) {
        Some(p) => p,
        None => return false,
    };
    let p2 = match scalar_mul(c, &u2, q) {
        Some(p) => p,
        None => return false,
    };
    let sum = add(c, &p1, &p2);
    if sum.inf {
        return false;
    }
    (sum.x % &c.n) == *r
}
