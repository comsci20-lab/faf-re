//! Delay distributions on a fixed grid: the arithmetic the model's formulas need (mixtures of uniform delays, the
//! maximum of independent delays, convolution, head-of-line waiting, quantiles and expected excess).

/// Milliseconds per bin.
pub const STEP: f64 = 0.5;
/// Bins: 15 s. Mass past the grid stands for "not delivered within 15 s".
pub const BINS: usize = 30_000;
/// Where mass past the grid counts in an expectation: the bench report's MISSING_MS.
pub const MISSING_MS: f64 = 10_000.0;

#[derive(Clone, Debug)]
pub struct Dist {
    pub pmf: Vec<f64>,
}

impl Dist {
    pub fn empty() -> Self {
        Dist { pmf: vec![0.0; BINS] }
    }

    pub fn uniform(lo: f64, hi: f64) -> Self {
        let mut d = Self::empty();
        d.add_uniform(lo, hi, 1.0);
        d
    }

    /// The centre of bin `i`.
    pub fn x(i: usize) -> f64 {
        (i as f64 + 0.5) * STEP
    }

    pub fn add_point(&mut self, x: f64, w: f64) {
        let i = (x.max(0.0) / STEP).floor() as usize;
        if i < BINS {
            self.pmf[i] += w;
        }
    }

    /// Weight `w` spread evenly over [lo, hi].
    pub fn add_uniform(&mut self, lo: f64, hi: f64, w: f64) {
        if w <= 0.0 {
            return;
        }
        let (lo, hi) = (lo.max(0.0), hi.max(0.0));
        if hi - lo < STEP {
            self.add_point(0.5 * (lo + hi), w);
            return;
        }
        let first = (lo / STEP).floor() as usize;
        let last = ((hi / STEP).ceil() as usize).min(BINS);
        let span = hi - lo;
        for i in first..last {
            let a = (i as f64 * STEP).max(lo);
            let b = ((i + 1) as f64 * STEP).min(hi);
            if b > a {
                self.pmf[i] += w * (b - a) / span;
            }
        }
    }

    pub fn mass(&self) -> f64 {
        self.pmf.iter().sum()
    }

    /// F at the upper edge of each bin.
    pub fn cdf(&self) -> Vec<f64> {
        let mut acc = 0.0;
        self.pmf
            .iter()
            .map(|p| {
                acc += p;
                acc.min(1.0)
            })
            .collect()
    }

    pub fn from_cdf(cdf: &[f64]) -> Self {
        let mut d = Self::empty();
        let mut prev = 0.0;
        for (i, &f) in cdf.iter().enumerate().take(BINS) {
            d.pmf[i] = (f - prev).max(0.0);
            prev = prev.max(f);
        }
        d
    }

    /// The smallest x with F(x) >= q (the bin's centre); infinity when the grid holds less than q.
    pub fn quantile(&self, q: f64) -> f64 {
        let mut acc = 0.0;
        for (i, p) in self.pmf.iter().enumerate() {
            acc += p;
            if acc >= q - 1e-12 {
                return Self::x(i);
            }
        }
        f64::INFINITY
    }

    /// P(X > c).
    pub fn tail(&self, c: f64) -> f64 {
        let below: f64 = self.pmf.iter().enumerate().filter(|(i, _)| Self::x(*i) <= c).map(|(_, p)| p).sum();
        (1.0 - below).max(0.0)
    }

    /// E[(X - c)+], mass past the grid counted at MISSING_MS.
    pub fn excess(&self, c: f64) -> f64 {
        let inside: f64 = self.pmf.iter().enumerate().map(|(i, p)| p * (Self::x(i) - c).max(0.0)).sum();
        inside + (1.0 - self.mass()).max(0.0) * (MISSING_MS - c).max(0.0)
    }

    #[cfg(test)]
    pub fn mean(&self) -> f64 {
        self.pmf.iter().enumerate().map(|(i, p)| p * Self::x(i)).sum::<f64>() / self.mass().max(1e-300)
    }

    /// The largest of `m` independent copies: F^m.
    pub fn max_iid(&self, m: u32) -> Dist {
        let c: Vec<f64> = self.cdf().iter().map(|f| f.powi(m as i32)).collect();
        Self::from_cdf(&c)
    }

    pub fn shift(&self, c: f64) -> Dist {
        let k = (c / STEP).round() as isize;
        let mut d = Self::empty();
        for (i, &p) in self.pmf.iter().enumerate() {
            let j = i as isize + k;
            if p > 0.0 && j >= 0 && (j as usize) < BINS {
                d.pmf[j as usize] += p;
            } else if p > 0.0 && j < 0 {
                d.pmf[0] += p;
            }
        }
        d
    }

    /// X + Y for independent X and Y (sparse over this one's support).
    pub fn convolve(&self, other: &Dist) -> Dist {
        let mut d = Self::empty();
        let nz: Vec<(usize, f64)> = other.pmf.iter().enumerate().filter(|(_, p)| **p > 1e-15).map(|(i, p)| (i, *p)).collect();
        for (i, &p) in self.pmf.iter().enumerate() {
            if p <= 1e-15 {
                continue;
            }
            for &(j, q) in &nz {
                let k = i + j;
                if k >= BINS {
                    break;
                }
                d.pmf[k] += p * q;
            }
        }
        d
    }

    /// Adds `w` times `other` moved later by `shift` ms.
    pub fn add_shifted(&mut self, other: &Dist, shift: f64, w: f64) {
        if w <= 0.0 {
            return;
        }
        let k = (shift / STEP).round() as isize;
        for (i, &p) in other.pmf.iter().enumerate() {
            if p <= 0.0 {
                continue;
            }
            let j = (i as isize + k).max(0) as usize;
            if j < BINS {
                self.pmf[j] += w * p;
            }
        }
    }

    /// Head-of-line waiting behind earlier items sent `period` ms apart, each with this delay independently:
    /// A_k = max(D_k, A_(k-1) - period), whose stationary law is F_A(x) = prod_(j>=0) F(x + j period).
    pub fn hol(&self, period: f64) -> Dist {
        let f = self.cdf();
        let k = (period / STEP).round() as usize;
        let mut c = vec![0.0; BINS];
        for i in 0..BINS {
            let mut prod = 1.0;
            let mut j = i;
            while j < BINS {
                prod *= f[j];
                if prod < 1e-300 {
                    break;
                }
                j += k.max(1);
            }
            c[i] = prod;
        }
        Self::from_cdf(&c)
    }
}

/// A small deterministic generator for the model's own sampling (xorshift64*).
pub struct Rng(u64);

impl Rng {
    pub fn new(seed: u64) -> Self {
        Rng(seed.wrapping_mul(0x9E37_79B9_7F4A_7C15) | 1)
    }

    pub fn unit(&mut self) -> f64 {
        self.0 ^= self.0 >> 12;
        self.0 ^= self.0 << 25;
        self.0 ^= self.0 >> 27;
        ((self.0.wrapping_mul(0x2545_F491_4F6C_DD1D) >> 11) as f64) / ((1u64 << 53) as f64)
    }
}

/// Samples by inverse CDF; past the grid: MISSING_MS.
pub fn sample(cdf: &[f64], rng: &mut Rng) -> f64 {
    let u = rng.unit();
    match cdf.binary_search_by(|f| f.partial_cmp(&u).unwrap()) {
        Ok(i) | Err(i) if i < cdf.len() => Dist::x(i),
        _ => MISSING_MS,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn uniform_quantiles() {
        let d = Dist::uniform(10.0, 30.0);
        assert!((d.quantile(0.5) - 20.0).abs() <= STEP);
        assert!((d.mean() - 20.0).abs() <= STEP);
        assert!((d.excess(20.0) - 2.5).abs() < 0.05); // E[(U(10,30)-20)+] = 10/2 * 1/2
    }

    #[test]
    fn max_of_two_uniforms() {
        // max of two U(0,1) has mean 2/3.
        let d = Dist::uniform(0.0, 100.0).max_iid(2);
        assert!((d.mean() - 66.67).abs() < 0.5);
    }

    #[test]
    fn convolution_of_uniforms() {
        let d = Dist::uniform(0.0, 100.0).convolve(&Dist::uniform(0.0, 100.0));
        assert!((d.mean() - 100.0).abs() < 1.0);
        assert!((d.quantile(0.5) - 100.0).abs() < 1.0);
    }

    #[test]
    fn hol_matches_the_recursion() {
        // A delay of 10 ms, or 350 ms with probability 0.1: compare the formula with A_k = max(D_k, A_(k-1) - 100).
        let mut d = Dist::empty();
        d.add_point(10.0, 0.9);
        d.add_point(350.0, 0.1);
        let h = d.hol(100.0);
        let mut rng = Rng::new(7);
        let mut a: f64 = 0.0;
        let mut n_over = 0usize;
        let n = 400_000;
        for _ in 0..n {
            let x: f64 = if rng.unit() < 0.1 { 350.0 } else { 10.0 };
            a = x.max(a - 100.0);
            if a > 100.0 {
                n_over += 1;
            }
        }
        let sim = n_over as f64 / n as f64;
        assert!((h.tail(100.0) - sim).abs() < 0.005, "formula {} recursion {}", h.tail(100.0), sim);
    }
}
