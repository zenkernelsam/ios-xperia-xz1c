//! §6.20: policy groups, and the speed test that decides which member a group uses.
//!
//! A `DLWGroup` is a set of members with a strategy - **select**, **url-test**, **fallback** or
//! **load-balance** - and `DLWGroupTester` decides which member is in use. The rule manager reaches it
//! by name (`lookupMatchedPolicy:group:`), so a rule whose policy is a group's name ends up at whichever
//! member the group picks.
//!
//! What the spec records, and what is here:
//!
//! - The fields: `name`, `type`, `URL`, the members, `selected`/`next`, and the timings `speedTest`,
//!   `interval`, `timeout`, `tolerance`, `time`.
//! - The tester's parts: the probing round (start, next, finish), the lookups (`_lookupNextPolicy`,
//!   `_lookupNextServerId`, `_resetPolicyGroup`), and the switching rule
//!   (`_applyInterimResultIfNeeded:notifyProxy:`, `_needsUpdatePolicyWithWinner:currentKey:` with
//!   `currentMinTime` and `tolerance`).
//! - The four strategies by name.
//!
//! Two things are deliberately not:
//!
//! - **The probes are not parallel.** The spec records `_parallelCountForServerCount`, a concurrency
//!   derived from the member count; here a round asks for one member after another. That is a timing
//!   choice and not a different decision - the winner is the same either way - and running them at once
//!   needs threads that would only make the tests less deterministic than the numbers they inject.
//! - **`load-balance`'s distribution rule is not recorded.** The spec names the strategy and records
//!   `_lookupNextServerId`, which is where "the next member" is kept; that a flow goes to the next live
//!   member in turn is the reading here, and it is written down rather than left to look like a fact.
//!
//! The probe itself is a parameter: a caller passes a closure that measures one member, and the real
//! one - dial through the member and time it - is one implementation of that.
//!
//! Numbers a test can set make the switching rule checkable; a stopwatch on a shared machine would only
//! make it noisy.

use std::collections::HashMap;

/// What a group does with its members.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Strategy {
    /// The member the user chose (`selected`), and the next one in order when it stops working.
    Select,
    /// The member with the smallest measured time, switched to only when the winner beats the member in
    /// use by more than `tolerance`.
    UrlTest,
    /// The first member that answers, in order, by answering and not by speed.
    Fallback,
    /// Every live member in turn, so the group's flows do not all take one node.
    LoadBalance,
}

impl Strategy {
    /// The name a config and a rule use, which is also the spec's word for it.
    pub fn name(self) -> &'static str {
        match self {
            Strategy::Select => "select",
            Strategy::UrlTest => "url-test",
            Strategy::Fallback => "fallback",
            Strategy::LoadBalance => "load-balance",
        }
    }

    /// The strategy a config named, or `None` for a name that is not one of the four.
    pub fn parse(name: &str) -> Option<Strategy> {
        match name.trim().to_ascii_lowercase().as_str() {
            "select" => Some(Strategy::Select),
            "url-test" | "url_test" | "urltest" => Some(Strategy::UrlTest),
            "fallback" => Some(Strategy::Fallback),
            "load-balance" | "load_balance" | "loadbalance" => Some(Strategy::LoadBalance),
            _ => None,
        }
    }
}

/// One member's last measurement: how long it took, or that it did not answer.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Measured {
    /// It answered, in this many milliseconds.
    Took(u64),
    /// It did not answer: the probe failed, or took longer than the group's `timeout`.
    Unreachable,
}

/// A group of members and the strategy that picks between them.
#[derive(Clone, Debug)]
pub struct Group {
    pub name: String,
    pub strategy: Strategy,
    /// The members, by name, in the order the group lists them - which is what `fallback` and the
    /// `next` of `select` are about.
    pub members: Vec<String>,
    /// `URL`: what the probing asks each member to reach. Empty means the group does not measure.
    pub url: String,
    /// `interval`: how long a round's numbers stand before another round is due.
    pub interval: u64,
    /// `timeout`: how long one probe may take before its member is counted unreachable.
    pub timeout: u64,
    /// `tolerance`: the margin a new winner has to beat the member in use by before the group switches.
    pub tolerance: u64,
    /// `selected`: the member a `select` group is pinned to.
    pub selected: Option<String>,
    /// What each member last measured.
    times: HashMap<String, Measured>,
    /// When the last round finished, on the caller's clock.
    tested_at: Option<u64>,
    /// Where `load-balance` has got to.
    next: usize,
    /// The member in use, which is what a rule's group policy resolves to.
    current: Option<String>,
}

impl Group {
    /// A group with no measurements yet. The member in use is the first one, which is what a group that
    /// has not been tested can honestly offer.
    pub fn new(name: &str, strategy: Strategy, members: &[&str]) -> Group {
        let mut group = Group {
            name: name.to_string(),
            strategy,
            members: members.iter().map(|m| m.to_string()).collect(),
            url: String::new(),
            interval: 300,
            timeout: 5,
            tolerance: 50,
            selected: None,
            times: HashMap::new(),
            tested_at: None,
            next: 0,
            current: None,
        };
        group.current = group.members.first().cloned();
        group
    }

    pub fn url(mut self, url: &str) -> Group {
        self.url = url.to_string();
        self
    }

    pub fn timings(mut self, interval: u64, timeout: u64, tolerance: u64) -> Group {
        self.interval = interval;
        self.timeout = timeout;
        self.tolerance = tolerance;
        self
    }

    /// Pin a `select` group to a member.
    pub fn pin(mut self, member: &str) -> Group {
        self.selected = Some(member.to_string());
        self.current = Some(member.to_string());
        self
    }

    /// The member in use, which is what a rule naming this group ends up at.
    pub fn current(&self) -> Option<&str> {
        self.current.as_deref()
    }

    /// The member a *new flow* goes to.
    ///
    /// For every strategy but `load-balance` that is simply the member in use. `load-balance` hands out
    /// the next live member in turn and moves its turn on, which is what `_lookupNextServerId` is
    /// consulted for - a rotation of flows and not of testing rounds: advancing it once per round would
    /// send every flow in between to the same node, which is the opposite of balancing.
    pub fn pick(&mut self) -> Option<String> {
        if self.strategy != Strategy::LoadBalance {
            return self.current.clone();
        }
        let live: Vec<String> = self
            .members
            .iter()
            .filter(|member| self.answers(member))
            .cloned()
            .collect();
        if live.is_empty() {
            return self.current.clone();
        }
        let member = live[self.next % live.len()].clone();
        self.next = self.next.wrapping_add(1);
        self.current = Some(member.clone());
        Some(member)
    }

    /// What one member last measured.
    pub fn measured(&self, member: &str) -> Option<Measured> {
        self.times.get(member).copied()
    }

    /// Whether another round is due, and when the last one was.
    pub fn due(&self, now: u64) -> bool {
        match self.tested_at {
            None => true,
            Some(at) => now >= at.saturating_add(self.interval),
        }
    }

    /// The members a round covers: all of them, in the group's order.
    pub fn to_probe(&self) -> Vec<String> {
        self.members.clone()
    }

    /// Take one round's results and decide the member in use, which is `_finishTesting` plus the
    /// switching rule.
    ///
    /// The rule is the spec's: the current member is only replaced when the new winner beats it by more
    /// than `tolerance` - or when the current member did not answer at all, in which case there is
    /// nothing to be tolerant about.
    pub fn finish(&mut self, now: u64, results: &[(String, Measured)]) -> Option<String> {
        for (member, measured) in results {
            if self.members.contains(member) {
                self.times.insert(member.clone(), *measured);
            }
        }
        self.tested_at = Some(now);

        let winner = self.winner();
        let switched = match (winner.as_deref(), self.current.as_deref()) {
            (Some(winner), Some(current)) => self.should_switch(winner, current),
            (Some(_), None) => true,
            (None, _) => false,
        };
        if switched {
            self.current = winner;
        }
        self.current.clone()
    }

    /// The member the strategy would pick out of the current numbers, before tolerance is applied.
    fn winner(&self) -> Option<String> {
        match self.strategy {
            Strategy::Select => {
                // The pinned member while it answers; the next in order when it does not.
                let from = self
                    .selected
                    .as_ref()
                    .and_then(|pinned| self.members.iter().position(|m| m == pinned))
                    .unwrap_or(0);
                (0..self.members.len())
                    .map(|offset| &self.members[(from + offset) % self.members.len()])
                    .find(|member| self.answers(member))
                    .cloned()
            }
            Strategy::UrlTest => self
                .members
                .iter()
                .filter_map(|member| match self.times.get(member) {
                    Some(Measured::Took(ms)) => Some((*ms, member)),
                    _ => None,
                })
                .min()
                .map(|(_, member)| member.clone()),
            Strategy::Fallback => self
                .members
                .iter()
                .find(|member| self.answers(member))
                .cloned(),
            Strategy::LoadBalance => {
                // Nothing to decide here: this strategy's member is whichever one the next flow takes,
                // and that is `pick`'s business rather than a round's. A round only decides which
                // members are still worth handing a flow to.
                None
            }
        }
    }

    /// Whether this member answered the last time it was asked.
    ///
    /// A member that has never been asked counts as answering, because a group that has not been tested
    /// yet must still offer something: refusing every member until the first round finishes would make
    /// a group unusable for the length of its `interval`.
    fn answers(&self, member: &str) -> bool {
        !matches!(self.times.get(member), Some(Measured::Unreachable))
    }

    /// `_needsUpdatePolicyWithWinner:currentKey:`: whether the winner is enough of an improvement.
    fn should_switch(&self, winner: &str, current: &str) -> bool {
        if winner == current {
            return false;
        }
        // Nothing to be tolerant about when the member in use is not answering.
        let Some(Measured::Took(current_time)) = self.times.get(current).copied() else {
            return true;
        };
        // A strategy that does not time its members has no margin to compare, so the order decides.
        let Some(Measured::Took(winner_time)) = self.times.get(winner).copied() else {
            return true;
        };
        match self.strategy {
            Strategy::UrlTest => winner_time + self.tolerance < current_time,
            _ => true,
        }
    }
}

/// Run a round: ask `probe` about every member and hand the answers to the group.
///
/// `probe` is what measures one member: the real one opens a flow through that member to the group's
/// `URL` and times it, and a test passes one that returns numbers it chose. A probe that returns `None`
/// is a member that did not answer, which is the only thing the group needs to know about a failure.
pub fn round<F>(group: &mut Group, now: u64, mut probe: F) -> Option<String>
where
    F: FnMut(&str) -> Option<u64>,
{
    let results: Vec<(String, Measured)> = group
        .to_probe()
        .into_iter()
        .map(|member| {
            let measured = match probe(&member) {
                Some(ms) if ms <= group.timeout.saturating_mul(1000) => Measured::Took(ms),
                _ => Measured::Unreachable,
            };
            (member, measured)
        })
        .collect();
    group.finish(now, &results)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn taken(results: &[(&str, u64)]) -> Vec<(String, Measured)> {
        results
            .iter()
            .map(|(name, ms)| (name.to_string(), Measured::Took(*ms)))
            .collect()
    }

    /// The four strategies are the spec's four names, and nothing else is one.
    #[test]
    fn the_four_strategies_are_the_ones_the_spec_names() {
        assert_eq!(Strategy::parse("select"), Some(Strategy::Select));
        assert_eq!(Strategy::parse("url-test"), Some(Strategy::UrlTest));
        assert_eq!(Strategy::parse("fallback"), Some(Strategy::Fallback));
        assert_eq!(Strategy::parse("load-balance"), Some(Strategy::LoadBalance));
        assert_eq!(Strategy::parse("URL-Test"), Some(Strategy::UrlTest));
        assert_eq!(Strategy::parse("random"), None);
        assert_eq!(Strategy::UrlTest.name(), "url-test");
    }

    /// A group that has not been tested yet still offers a member: refusing every flow until the first
    /// round finishes would make a group unusable for the length of its interval.
    #[test]
    fn an_untested_group_offers_its_first_member() {
        let group = Group::new("auto", Strategy::UrlTest, &["a", "b"]);
        assert_eq!(group.current(), Some("a"));
        assert!(group.due(0), "and a round is due straight away");
    }

    /// `url-test` takes the smallest time, and only gives up the member in use when the winner beats it
    /// by more than `tolerance` - which is what the field is for.
    #[test]
    fn url_test_switches_only_when_the_margin_is_bigger_than_the_tolerance() {
        let mut group = Group::new("auto", Strategy::UrlTest, &["a", "b"])
            .url("https://probe.test/")
            .timings(300, 5, 50);
        // `a` is in use and takes 100ms; `b` takes 80ms, which is inside the 50ms tolerance.
        assert_eq!(
            group.finish(0, &taken(&[("a", 100), ("b", 80)])),
            Some("a".into())
        );
        assert_eq!(group.measured("b"), Some(Measured::Took(80)));

        // Now `b` wins by 70ms, which is more than the tolerance: the group switches.
        assert_eq!(
            group.finish(300, &taken(&[("a", 150), ("b", 80)])),
            Some("b".into())
        );

        // And it stays there while it is the winner.
        assert_eq!(
            group.finish(600, &taken(&[("a", 90), ("b", 100)])),
            Some("b".into())
        );
    }

    /// A member that stops answering is left at once, with nothing to be tolerant about.
    #[test]
    fn a_member_that_stops_answering_is_left_without_waiting_for_a_margin() {
        let mut group = Group::new("auto", Strategy::UrlTest, &["a", "b"]).timings(300, 5, 1000);
        assert_eq!(
            group.finish(0, &taken(&[("a", 10), ("b", 900)])),
            Some("a".into())
        );
        assert_eq!(
            group.finish(
                300,
                &[
                    ("a".to_string(), Measured::Unreachable),
                    ("b".to_string(), Measured::Took(900)),
                ]
            ),
            Some("b".into()),
            "900ms beats nothing at all"
        );
    }

    /// `fallback` is about answering, not about speed: the first member in order that answers wins even
    /// when a later one is much faster.
    #[test]
    fn fallback_takes_the_first_member_that_answers() {
        let mut group = Group::new("fb", Strategy::Fallback, &["a", "b", "c"]).timings(300, 5, 50);
        assert_eq!(
            group.finish(0, &taken(&[("a", 900), ("b", 10), ("c", 20)])),
            Some("a".into()),
            "the order is the strategy"
        );
        assert_eq!(
            group.finish(
                300,
                &[
                    ("a".to_string(), Measured::Unreachable),
                    ("b".to_string(), Measured::Took(10)),
                    ("c".to_string(), Measured::Took(20)),
                ]
            ),
            Some("b".into())
        );
    }

    /// `select` is pinned to the member the user chose, and moves to the next one *in the group's order*
    /// when it stops answering.
    #[test]
    fn select_is_pinned_and_moves_on_in_order() {
        let mut group = Group::new("pinned", Strategy::Select, &["a", "b", "c"]).pin("b");
        assert_eq!(group.current(), Some("b"));
        assert_eq!(
            group.finish(
                0,
                &[
                    ("a".to_string(), Measured::Took(1)),
                    ("b".to_string(), Measured::Took(2)),
                    ("c".to_string(), Measured::Took(3)),
                ]
            ),
            Some("b".into()),
            "speed does not move a pinned group"
        );
        assert_eq!(
            group.finish(
                300,
                &[
                    ("a".to_string(), Measured::Took(1)),
                    ("b".to_string(), Measured::Unreachable),
                    ("c".to_string(), Measured::Took(3)),
                ]
            ),
            Some("c".into()),
            "the next one in order, not the fastest"
        );
    }

    /// `load-balance` goes round the members that answer, skipping the ones that do not - and it goes
    /// round *flows*, not rounds: the turn moves whenever a flow is handed a member.
    #[test]
    fn load_balance_goes_round_the_live_members() {
        let mut group = Group::new("lb", Strategy::LoadBalance, &["a", "b", "c"]);
        assert_eq!(
            group.finish(0, &taken(&[("a", 1), ("b", 2), ("c", 3)])),
            Some("a".into())
        );
        assert_eq!(group.pick(), Some("a".into()));
        assert_eq!(group.pick(), Some("b".into()));
        assert_eq!(group.pick(), Some("c".into()));
        assert_eq!(group.pick(), Some("a".into()), "and round again");

        // With the middle one gone, the rotation is over the two that are left.
        group.finish(
            1,
            &[
                ("a".to_string(), Measured::Took(1)),
                ("b".to_string(), Measured::Unreachable),
                ("c".to_string(), Measured::Took(3)),
            ],
        );
        let mut seen = Vec::new();
        for _ in 0..6 {
            seen.push(group.pick());
        }
        assert!(
            seen.iter().all(|member| member.as_deref() != Some("b")),
            "a member that does not answer is not handed a flow: {seen:?}"
        );
        assert!(
            seen.iter().any(|member| member.as_deref() == Some("a"))
                && seen.iter().any(|member| member.as_deref() == Some("c")),
            "and the ones that do take turns: {seen:?}"
        );

        // A group whose every member is down still offers the one in use rather than nothing: refusing
        // flows is the caller's decision, not a gap in the group.
        group.finish(
            2,
            &[
                ("a".to_string(), Measured::Unreachable),
                ("b".to_string(), Measured::Unreachable),
                ("c".to_string(), Measured::Unreachable),
            ],
        );
        assert!(group.pick().is_some());
    }

    /// A round is due on the interval and not before, which is what `interval` is for.
    #[test]
    fn a_round_is_due_on_the_interval() {
        let mut group = Group::new("auto", Strategy::UrlTest, &["a"]).timings(300, 5, 50);
        assert!(group.due(0));
        group.finish(100, &taken(&[("a", 10)]));
        assert!(!group.due(200), "100 + 300 has not arrived");
        assert!(!group.due(399));
        assert!(group.due(400), "and now it has");
    }

    /// The probe is the only part with a clock in it, and a probe that never answers is a member that
    /// does not answer.
    #[test]
    fn a_round_is_driven_by_the_probe_it_is_given() {
        let mut group = Group::new("auto", Strategy::UrlTest, &["a", "b"]).timings(300, 5, 50);
        let asked = std::cell::RefCell::new(Vec::new());
        let member = round(&mut group, 0, |name| {
            asked.borrow_mut().push(name.to_string());
            match name {
                "a" => None,
                _ => Some(12),
            }
        });
        assert_eq!(asked.into_inner(), vec!["a".to_string(), "b".to_string()]);
        assert_eq!(member, Some("b".into()), "the one that answered");
        assert_eq!(group.measured("a"), Some(Measured::Unreachable));
        assert_eq!(group.measured("b"), Some(Measured::Took(12)));
    }

    /// A probe that takes longer than the group's `timeout` counts as not answering, so a member that
    /// hangs cannot be the winner.
    #[test]
    fn a_probe_over_the_timeout_is_not_an_answer() {
        let mut group =
            Group::new("auto", Strategy::UrlTest, &["slow", "quick"]).timings(300, 2, 50);
        let member = round(&mut group, 0, |name| {
            if name == "slow" {
                Some(9_000)
            } else {
                Some(30)
            }
        });
        assert_eq!(group.measured("slow"), Some(Measured::Unreachable));
        assert_eq!(member, Some("quick".into()));
    }

    /// A member a config does not list is not a member: a probe's answer about a stranger cannot move
    /// the group.
    #[test]
    fn a_stranger_is_not_a_member() {
        let mut group = Group::new("auto", Strategy::UrlTest, &["a"]);
        group.finish(
            0,
            &[
                ("a".to_string(), Measured::Took(100)),
                ("stranger".to_string(), Measured::Took(1)),
            ],
        );
        assert_eq!(group.current(), Some("a"));
        assert_eq!(group.measured("stranger"), None);
    }
}
