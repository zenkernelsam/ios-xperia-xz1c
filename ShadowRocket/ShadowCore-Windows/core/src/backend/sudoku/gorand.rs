//! Bit-exact port of Go `math/rand`'s `rngSource` — PacketTunnel's Sudoku
//! table builder is a C port of this generator (Park-Miller `seedrand`,
//! `rngCooked` feedback vector XOR, lagged-Fibonacci `Uint64`, Lemire
//! `int31n`, Fisher-Yates `Shuffle`), verified function-by-function in IDA.
//! The table shuffle must emit the identical stream or the decode map will
//! not match the peer's.

use super::rng_cooked::RNG_COOKED;

const RNG_LEN: usize = 607;
const RNG_TAP: usize = 273;
const INT32_MAX: i64 = 2147483647;
const RNG_MASK: u64 = (1 << 63) - 1;

pub(crate) struct GoRand {
    tap: usize,
    feed: usize,
    vec: [i64; RNG_LEN],
}

fn seedrand(x: i32) -> i32 {
    const A: i32 = 48271;
    const Q: i32 = 44488;
    const R: i32 = 3399;
    let hi = x / Q;
    let lo = x % Q;
    let mut x = A * lo - R * hi;
    if x < 0 {
        x += INT32_MAX as i32;
    }
    x
}

impl GoRand {
    /// `rand.NewSource(seed)` — `Seed` with `% int32max`, negative wrap,
    /// 0 -> 89482311, 20 warm-up draws, then `x<<40 ^ x'<<20 ^ x'' ^ cooked`.
    pub fn new(seed: i64) -> Self {
        let mut r = GoRand {
            tap: 0,
            feed: RNG_LEN - RNG_TAP,
            vec: [0; RNG_LEN],
        };
        let mut seed = seed % INT32_MAX;
        if seed < 0 {
            seed += INT32_MAX;
        }
        if seed == 0 {
            seed = 89482311;
        }
        let mut x = seed as i32;
        for i in -20..RNG_LEN as i32 {
            x = seedrand(x);
            if i >= 0 {
                let mut u = (x as i64) << 40;
                x = seedrand(x);
                u ^= (x as i64) << 20;
                x = seedrand(x);
                u ^= x as i64;
                u ^= RNG_COOKED[i as usize];
                r.vec[i as usize] = u;
            }
        }
        r
    }

    /// `rngSource.Uint64` — additive lagged Fibonacci, tap trails feed by 273.
    fn uint64(&mut self) -> u64 {
        self.tap = if self.tap == 0 {
            RNG_LEN - 1
        } else {
            self.tap - 1
        };
        self.feed = if self.feed == 0 {
            RNG_LEN - 1
        } else {
            self.feed - 1
        };
        let x = self.vec[self.feed].wrapping_add(self.vec[self.tap]);
        self.vec[self.feed] = x;
        x as u64
    }

    fn int63(&mut self) -> i64 {
        (self.uint64() & RNG_MASK) as i64
    }

    /// `Rand.Uint32` = `Int63 >> 31`.
    fn uint32(&mut self) -> u32 {
        (self.int63() >> 31) as u32
    }

    /// `Rand.Int31` = `Int63 >> 32`.
    fn int31(&mut self) -> i32 {
        (self.int63() >> 32) as i32
    }

    /// `Rand.int31n` — Lemire fast path used by `Shuffle` (unlike the public
    /// `Int31n`, which uses modulo rejection to preserve the Go-1 stream).
    fn int31n(&mut self, n: i32) -> i32 {
        let n = n as u32;
        let mut v = self.uint32();
        let mut prod = (v as u64) * (n as u64);
        let mut low = prod as u32;
        if low < n {
            let thresh = n.wrapping_neg() % n;
            while low < thresh {
                v = self.uint32();
                prod = (v as u64) * (n as u64);
                low = prod as u32;
            }
        }
        (prod >> 32) as i32
    }

    /// `Rand.Intn` for n < 2^31 — public `Int31n` rejection + modulo path.
    /// Cosmetic padding/perm draws in the peer use this; kept faithful anyway.
    #[allow(dead_code)]
    pub fn intn(&mut self, n: i32) -> i32 {
        debug_assert!(n > 0);
        if n & (n - 1) == 0 {
            return self.int31() & (n - 1);
        }
        let max = (((1u32 << 31) - 1) - (1u32 << 31) % (n as u32)) as i32;
        let mut v = self.int31();
        while v > max {
            v = self.int31();
        }
        v % n
    }

    /// `Rand.Shuffle` — Fisher-Yates, `int31n` for our sizes (n < 2^31).
    pub fn shuffle<T>(&mut self, slice: &mut [T]) {
        let mut i = slice.len() as i64 - 1;
        while i > 0 {
            let j = self.int31n((i + 1) as i32) as usize;
            slice.swap(i as usize, j);
            i -= 1;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Vectors produced by `go run` (`math/rand` `New(NewSource(seed))`) on
    /// the vendored Go toolchain — the exact generator PacketTunnel ports.
    #[test]
    fn bit_exact_with_go() {
        let cases: &[(i64, [i64; 6], [i32; 8], [i32; 10])] = &[
            (
                0,
                [
                    8717895732742165505,
                    2259404117704393152,
                    6050128673802995827,
                    501233450539197794,
                    3390393562759376202,
                    2669985732393126063,
                ],
                [4, 4, 3, 6, 5, 6, 7, 7],
                [3, 7, 4, 6, 1, 8, 0, 5, 2, 9],
            ),
            (
                1,
                [
                    5577006791947779410,
                    8674665223082153551,
                    6129484611666145821,
                    4037200794235010051,
                    3916589616287113937,
                    6334824724549167320,
                ],
                [1, 7, 7, 9, 1, 8, 5, 0],
                [1, 7, 4, 0, 9, 2, 3, 5, 8, 6],
            ),
            (
                42,
                [
                    3440579354231278675,
                    608747136543856411,
                    5571782338101878760,
                    1926012586526624009,
                    404153945743547657,
                    3534334367214237261,
                ],
                [5, 7, 8, 0, 3, 5, 7, 6],
                [2, 5, 7, 9, 6, 8, 1, 4, 0, 3],
            ),
            (
                0xdeadbeef,
                [
                    1330705773207360813,
                    5458755235804870962,
                    284838655411448835,
                    740490451392429083,
                    4876478644336091064,
                    6464428147051219602,
                ],
                [1, 5, 7, 8, 1, 6, 2, 0],
                [9, 6, 2, 4, 8, 3, 7, 0, 5, 1],
            ),
            (
                -1,
                [
                    3644962268338389676,
                    550171362161912239,
                    3094056749125766625,
                    5185619287625335803,
                    5303699392440114477,
                    2885068457955727142,
                ],
                [1, 2, 4, 6, 3, 6, 5, 0],
                [8, 4, 7, 5, 1, 6, 9, 2, 0, 3],
            ),
            (
                12345678901234567,
                [
                    6419806339194180404,
                    542685343873158653,
                    3351879380600977718,
                    1876996421848642519,
                    8923702976513208603,
                    714671024153860683,
                ],
                [2, 7, 3, 5, 7, 4, 3, 6],
                [7, 9, 4, 3, 8, 5, 1, 2, 0, 6],
            ),
        ];
        for &(seed, ref i63, ref in10, ref shuf) in cases {
            let mut r = GoRand::new(seed);
            for (i, &want) in i63.iter().enumerate() {
                assert_eq!(r.int63(), want, "seed {seed} int63[{i}]");
            }
            let mut r = GoRand::new(seed);
            for (i, &want) in in10.iter().enumerate() {
                assert_eq!(r.intn(10), want, "seed {seed} intn[{i}]");
            }
            let mut r = GoRand::new(seed);
            let mut arr: Vec<i32> = (0..10).collect();
            r.shuffle(&mut arr);
            assert_eq!(&arr[..], &shuf[..], "seed {seed} shuffle");
        }
    }
}
