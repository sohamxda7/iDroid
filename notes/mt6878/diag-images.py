# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-images.py M2V_TREE: local test only. The library says of each picture of 128x128 or more that a pass can draw into how it is made: size, format, samples, tiling,
usage, flags, and where its memory comes from"""
import os, sys
p = os.path.join(sys.argv[1], 'crates/metal2vulkan-runtime/src/texture.rs'); s = open(p, encoding='utf-8').read()
a = '''        let started = crate::host_time();
        let (image, laid) = match planes {'''
assert s.count(a) == 1, s.count(a)
s = s.replace(a, '''        if info.extent.width >= 128
            && info.extent.height >= 128
            && info.usage.contains(vk::ImageUsageFlags::COLOR_ATTACHMENT)
        {
            let from = match bind {
                Bind::InPlace { .. } => "in-place",
                Bind::Pooled => "pooled",
                Bind::Transient => "transient",
                Bind::Heap { .. } => "heap",
            };
            eprintln!(
                "IMAGEDIAG {}x{} {} samples={} levels={} layers={} tiling={} storage={} usage={:#x} flags={:#x} from={from} metal={:?} mode={:?}",
                info.extent.width, info.extent.height, info.format.as_raw(), info.samples.as_raw(), info.mip_levels, info.array_layers, info.tiling.as_raw(),
                info.usage.contains(vk::ImageUsageFlags::STORAGE), info.usage.as_raw(), info.flags.as_raw(), d.usage, d.storage_mode
            );
        }
''' + a)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
