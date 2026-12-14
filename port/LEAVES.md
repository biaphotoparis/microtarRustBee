# What each leaf answers

A leaf is right when it answers exactly as microtar's own function does (`reference/microtar.c`, read it: it is the
specification), through the reference's driver (`harness/c/reference_driver.c`), which says here what the input and the
answer are. « Refused » means `Err(())`. Numbers are little-endian, 4 bytes each, unless said otherwise. The raw header
is the 512 bytes of a tar record as `mtar_raw_header_t` lays them: `name` 0..100, `mode` 100..108, `owner` 108..116,
`group` 116..124, `size` 124..136, `mtime` 136..148, `checksum` 148..156, `type` 156, `linkname` 157..257, then padding.

| Leaf | The original | Input | Answer |
| --- | --- | --- | --- |
| `round_up` | `round_up` | exactly 8 bytes: `n`, then `incr` (any other length, or `incr` zero: refused) | 4 bytes: the number the original returns (unsigned arithmetic, wrapping as C's does) |
| `checksum` | `checksum` | exactly 512 bytes, a raw header (any other length: refused) | 4 bytes: the number the original returns |
| `strerror` | `mtar_strerror` | exactly 4 bytes: an `int` (any other length: refused) | the bytes of the text the original returns, with no zero byte |
| `header_to_raw` | `header_to_raw` | exactly 220 bytes: `mode`, `owner`, `size`, `mtime`, `type` (five numbers), `name` (100 bytes), `linkname` (100 bytes). Refused when `name` or `linkname` holds no zero byte, or `mode` or `owner` is above `0o7777777` (the original would write past the field) | the 512 bytes of the raw header the original writes |
| `raw_to_header` | `raw_to_header` | exactly 512 bytes, a raw header. The original scans each number with `sscanf("%o")`, which runs on past a field that is not ended; it is given the 512 bytes and one zero byte after them. Refused when the checksum field does not begin with a zero byte and holds no number the scan takes (the original would compare with a number it never set), and when the checksum is right but `name` or `linkname` holds no zero byte | 4 bytes: the `int` the original returns; and, when it is 0, 220 bytes: the header the original loads (`mode`, `owner`, `size`, `mtime`, `type` as five numbers, `type` being the signed `char` widened; `name` and `linkname`, 100 bytes each, zero after the copied text), a number whose scan finds no digits being 0 |

**What a leaf's file may hold.** Rust over `core` alone: no `std`, no allocation, no `unsafe`, none of the words
`bee/reference/build-unit` lists, and no `#`. The build turns overflow checks on: where C wraps, write `wrapping_*`.
