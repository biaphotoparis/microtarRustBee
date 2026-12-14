//! The port: microtar's leaves, one module each, rewritten in Rust.
//!
//! This file is the project's own (a candidate cannot change it). A leaf is one file, `src/<leaf>.rs`, and one
//! function, `answer`: the bytes it is given in, the bytes it answers written at the start of `out` (which is
//! zeroed and large enough for every right answer), and their count; or `Err(())`, a refusal. What each leaf
//! answers is said in `port/LEAVES.md`. A leaf uses `core` and nothing else: no `std`, no allocation, no `unsafe`.
//!
//! One leaf is built at a time (`--cfg unit="<leaf>"`, bee/reference/build-unit): a leaf's binary holds that leaf
//! and nothing of the others.
#![no_std]
#![forbid(unsafe_code)]

/// What every leaf is: bytes in, bytes out at the start of `out` and their count, or a refusal.
pub type Leaf = fn(&[u8], &mut [u8]) -> Result<usize, ()>;

#[cfg(unit = "round_up")]
pub mod round_up;
#[cfg(unit = "round_up")]
pub const ANSWER: Leaf = round_up::answer;

#[cfg(unit = "checksum")]
pub mod checksum;
#[cfg(unit = "checksum")]
pub const ANSWER: Leaf = checksum::answer;

#[cfg(unit = "strerror")]
pub mod strerror;
#[cfg(unit = "strerror")]
pub const ANSWER: Leaf = strerror::answer;

#[cfg(unit = "header_to_raw")]
pub mod header_to_raw;
#[cfg(unit = "header_to_raw")]
pub const ANSWER: Leaf = header_to_raw::answer;

#[cfg(unit = "raw_to_header")]
pub mod raw_to_header;
#[cfg(unit = "raw_to_header")]
pub const ANSWER: Leaf = raw_to_header::answer;
