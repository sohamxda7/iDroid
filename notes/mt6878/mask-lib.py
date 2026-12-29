# SPDX-License-Identifier: GPL-3.0-or-later
# mask-lib.py DECODE/mod.rs: a diagnostic, never for upstream: IDROID_DIAG_MASK=NAME:COUNT makes every render pipeline whose
# fragment function's name starts with NAME, and which has COUNT colour attachments, without any colour write.
import sys
p = sys.argv[1]; s = open(p, encoding='utf-8').read()
a = '''        let m = read::<RgfxRenderPipelineCreate>(message).ok_or(DecodeError::Malformed)?;
        let (vertex, vertex_key) = self
'''
b = '''        let mut masked = message.to_vec();
        let message = match diag_mask(&mut masked) {
            true => &masked[..],
            false => message,
        };
''' + a
assert s.count(a) == 1; s = s.replace(a, b)
a = '''/// A colour attachment of the wire as the platform's value: each field its own.
'''
b = '''/// (Diagnostic.) Clears the write masks of a create that `IDROID_DIAG_MASK` names.
fn diag_mask(message: &mut [u8]) -> bool {
    let Ok(wanted) = std::env::var("IDROID_DIAG_MASK") else {
        return false;
    };
    let Some((name, count)) = wanted.split_once(':') else {
        return false;
    };
    let Some(m) = read::<RgfxRenderPipelineCreate>(message) else {
        return false;
    };
    let named = str_tail(message, m.fragment_name_offset, m.fragment_name_len)
        .is_ok_and(|f| f.starts_with(name));
    if !named || count.parse() != Ok(m.color_attachment_count) {
        return false;
    }
    for i in 0..m.color_attachment_count.min(8) as usize {
        let at = std::mem::offset_of!(RgfxRenderPipelineCreate, colors)
            + i * size_of::<RgfxColorAttachmentDesc>()
            + std::mem::offset_of!(RgfxColorAttachmentDesc, write_mask);
        message[at..at + 4].fill(0);
    }
    eprintln!("diag: pipeline {:#x} ({wanted}) writes no colour", m.obj_id);
    true
}

''' + a
assert s.count(a) == 1; s = s.replace(a, b)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
