//! The leaf `header_to_raw`: a header written as a raw tar record, as microtar's own `header_to_raw` writes it.
//! What it must answer: port/LEAVES.md.

fn le(input: &[u8], at: usize) -> u32 {
    u32::from_le_bytes([input[at], input[at + 1], input[at + 2], input[at + 3]])
}

/// Writes `value` in octal at the start of `field`, with at least `width` digits (zeros first); the bytes after stay.
fn octal(field: &mut [u8], value: u32, width: usize) {
    let mut digits = [0u8; 11];
    let mut count = 0;
    let mut rest = value;
    while rest != 0 {
        digits[count] = b'0' + (rest % 8) as u8;
        rest /= 8;
        count += 1;
    }
    let total = if count > width { count } else { width };
    let mut i = 0;
    while i < total {
        let from_end = total - 1 - i;
        field[i] = if from_end < count { digits[from_end] } else { b'0' };
        i += 1;
    }
}

/// The original's `strcpy`: the text up to its zero byte, or a refusal when there is none.
fn copy_text(from: &[u8], to: &mut [u8]) -> Result<(), ()> {
    let mut i = 0;
    while i < from.len() {
        if from[i] == 0 {
            return Ok(());
        }
        to[i] = from[i];
        i += 1;
    }
    Err(())
}

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    if input.len() != 220 || out.len() < 512 {
        return Err(());
    }
    let mode = le(input, 0);
    let owner = le(input, 4);
    let size = le(input, 8);
    let mtime = le(input, 12);
    let kind = le(input, 16);
    if mode > 0o7777777 || owner > 0o7777777 {
        return Err(());
    }
    let record = &mut out[..512];
    let mut i = 0;
    while i < 512 {
        record[i] = 0;
        i += 1;
    }
    copy_text(&input[20..120], &mut record[0..100])?;
    copy_text(&input[120..220], &mut record[157..257])?;
    octal(&mut record[100..108], mode, 1);
    octal(&mut record[108..116], owner, 1);
    octal(&mut record[124..136], size, 1);
    octal(&mut record[136..148], mtime, 1);
    record[156] = if kind != 0 { kind as u8 } else { b'0' };

    let mut sum: u32 = 256;
    let mut j = 0;
    while j < 148 {
        sum += record[j] as u32;
        j += 1;
    }
    j = 156;
    while j < 512 {
        sum += record[j] as u32;
        j += 1;
    }
    octal(&mut record[148..155], sum, 6);
    record[155] = b' ';
    Ok(512)
}
