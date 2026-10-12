//! DLWDNSQuery's timer state, separate from any socket or transport timeout.
//! startWithQueue:0x1000a41d0, fireTimeoutAtTime:0x1000a4304,
//! DNSQueryDidQuery:number:0x1000e3ca4 and delay:0x1000a4ad0.

use std::time::{Duration, Instant};

const FIRST: Duration = Duration::from_secs(2);
const STEP: Duration = Duration::from_millis(1500);

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Tick {
    Wait,
    Retry,
    Fallback,
    FlushMdns,
    Finish,
}

pub(super) struct QueryClock {
    next: Option<Instant>,
    number: u8,
    fallback: bool,
    mdns: bool,
}

impl QueryClock {
    pub(super) fn new(now: Instant, mdns: bool, fallback: bool) -> Self {
        Self {
            next: Some(now + if mdns { STEP } else { FIRST }),
            number: 0,
            fallback,
            mdns,
        }
    }

    pub(super) fn next(&self) -> Option<Instant> {
        self.next
    }

    pub(super) fn enter_fallback(&mut self) {
        // sendDNSQuery:type:3 changes the flag, not the timer or number.
        self.fallback = true;
    }

    pub(super) fn fallback(&self) -> bool {
        self.fallback
    }

    pub(super) fn delay(&mut self, now: Instant) {
        if self.next.is_some() {
            self.next = Some(now + FIRST);
        }
    }

    pub(super) fn finish(&mut self) {
        self.next = None;
    }

    pub(super) fn fire(&mut self, now: Instant, has_ip: bool, has_fallback: bool) -> Tick {
        if self.next.is_none_or(|next| now < next) {
            return Tick::Wait;
        }
        self.number += 1;
        if has_ip || self.number > 3 || (self.fallback && self.number > 1) {
            self.finish();
            return Tick::Finish;
        }
        self.next = Some(now + STEP);
        // These are delegate actions. In particular a fallback query may
        // still rewrite a supported transport at tick one and call delay:.
        // The clock must not preempt that decision by closing it here.
        if self.mdns {
            return Tick::FlushMdns;
        }
        match self.number {
            1 | 3 => Tick::Retry,
            2 if has_fallback => {
                self.enter_fallback();
                Tick::Fallback
            }
            _ => Tick::Wait,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ordinary_clock_retries_at_two_and_five_and_finishes_at_six_and_a_half() {
        let start = Instant::now();
        let mut clock = QueryClock::new(start, false, false);
        for (ms, action) in [
            (1999, Tick::Wait),
            (2000, Tick::Retry),
            (3500, Tick::Wait),
            (5000, Tick::Retry),
            (6500, Tick::Finish),
        ] {
            assert_eq!(
                clock.fire(start + Duration::from_millis(ms), false, false),
                action
            );
        }
        assert!(clock.next().is_none());
    }

    #[test]
    fn partial_result_finishes_before_any_retry_or_fallback_action() {
        let start = Instant::now();
        let mut clock = QueryClock::new(start, false, false);
        assert_eq!(clock.fire(start + FIRST, true, true), Tick::Finish);
        assert!(clock.next().is_none());
    }

    #[test]
    fn fallback_joins_at_the_second_tick_without_rearming_the_query() {
        let start = Instant::now();
        let mut clock = QueryClock::new(start, false, false);
        assert_eq!(clock.fire(start + FIRST, false, true), Tick::Retry);
        assert_eq!(
            clock.fire(start + FIRST + STEP, false, true),
            Tick::Fallback
        );
        assert_eq!(clock.next(), Some(start + FIRST + STEP * 2));
        assert_eq!(
            clock.fire(start + FIRST + STEP * 2, false, true),
            Tick::Finish
        );
    }

    #[test]
    fn mdns_and_initial_fallback_reach_the_delegate_before_it_closes_or_rewrites() {
        let start = Instant::now();
        let mut mdns = QueryClock::new(start, true, false);
        assert_eq!(mdns.fire(start + STEP, false, true), Tick::FlushMdns);
        let mut fallback = QueryClock::new(start, false, true);
        assert_eq!(fallback.fire(start + FIRST, false, true), Tick::Retry);
        assert!(fallback.fallback());
        fallback.delay(start + FIRST);
        assert_eq!(fallback.next(), Some(start + FIRST * 2));
    }

    #[test]
    fn a_delayed_wakeup_advances_once_from_now_and_delay_cannot_restart_a_finished_query() {
        let start = Instant::now();
        let mut clock = QueryClock::new(start, false, false);
        assert_eq!(
            clock.fire(start + Duration::from_secs(8), false, false),
            Tick::Retry
        );
        assert_eq!(clock.next(), Some(start + Duration::from_millis(9500)));
        clock.delay(start + Duration::from_millis(8250));
        assert_eq!(clock.next(), Some(start + Duration::from_millis(10250)));
        clock.finish();
        clock.delay(start + Duration::from_secs(20));
        assert_eq!(clock.next(), None);
        assert_eq!(
            clock.fire(start + Duration::from_secs(100), false, false),
            Tick::Wait
        );
    }
}
