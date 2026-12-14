// A known failure: a leaf that answers its input's first number unchanged. The judge must refuse it.
pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    if input.len() != 8 {
        return Err(());
    }
    out[..4].copy_from_slice(&input[..4]);
    Ok(4)
}
