# SPDX-License-Identifier: GPL-3.0-or-later
"""swap-gpu.py BASE.apk HOSTDIR OUT.apk: BASE with the GPU host's three files from HOSTDIR
(build/gpu/host of a working copy), stripped as scripts/build-apk.sh does, aligned and signed."""
import os, shutil, subprocess, sys, tempfile, zipfile
base, host, out = sys.argv[1:4]
lab = r'C:\Users\soham\idroid-lab'
strip = lab + r'\ndk\android-ndk-r29\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-strip.exe'
tools = lab + r'\sdk\build-tools\android-37.0'
swap = {'libgpuhost.so': 'bin/gpu-host', 'libreims_vgpu.so': 'lib/libreims_vgpu.so',
        'libreims_vgpu_compile.so': 'bin/reims-vgpu-compile'}
if os.path.exists(os.path.join(host, 'lib/libidroid_vulkan.so')):  # (a diagnostic shim)
    swap['libidroid_vulkan.so'] = 'lib/libidroid_vulkan.so'
with tempfile.TemporaryDirectory() as t:
    new = {}
    for name, src in swap.items():
        raw = os.path.join(t, 'raw-' + name); done = os.path.join(t, name)
        shutil.copyfile(os.path.join(host, src), raw)
        subprocess.run([strip, '-o', done, raw], check=True)
        new['lib/arm64-v8a/' + name] = open(done, 'rb').read()
    plain = os.path.join(t, 'plain.apk'); used = set()
    with zipfile.ZipFile(base) as z, zipfile.ZipFile(plain, 'w') as o:
        for i in z.infolist():
            if i.filename.startswith('META-INF/') and i.filename.rsplit('.', 1)[-1] in ('SF', 'RSA', 'MF'):
                continue
            data = z.read(i.filename)
            if i.filename in new:
                print(f'{i.filename}: {len(data)} -> {len(new[i.filename])} bytes')
                data = new[i.filename]; used.add(i.filename)
            o.writestr(i, data, compress_type=i.compress_type)
    assert used == set(new), 'a library is not in the base'
    aligned = os.path.join(t, 'aligned.apk')
    subprocess.run([tools + r'\zipalign.exe', '-f', '-P', '16', '4', plain, aligned], check=True)
    java = ['java', '-jar', tools + r'\lib\apksigner.jar']
    subprocess.run(java + ['sign', '--ks', lab + r'\keys\idroid-mt6878.keystore', '--ks-pass', 'pass:android',
                           '--key-pass', 'pass:android', '--out', out, aligned], check=True)
    subprocess.run(java + ['verify', out], check=True)
print('made', out)
