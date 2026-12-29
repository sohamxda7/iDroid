# SPDX-License-Identifier: GPL-3.0-or-later
"""swap-from.py BASE.apk DONOR.apk OUT.apk PREFIX...: BASE with the files of these names or prefixes taken from DONOR, aligned and signed."""
import os, subprocess, sys, tempfile, zipfile
base, donor, out, *names = sys.argv[1:]
lab = r'C:\Users\soham\idroid-lab'; tools = lab + r'\sdk\build-tools\android-37.0'
with tempfile.TemporaryDirectory() as t:
    plain = os.path.join(t, 'plain.apk'); n = 0
    with zipfile.ZipFile(base) as z, zipfile.ZipFile(donor) as d, zipfile.ZipFile(plain, 'w') as o:
        theirs = set(d.namelist())
        for i in z.infolist():
            if i.filename.startswith('META-INF/') and i.filename.rsplit('.', 1)[-1] in ('SF', 'RSA', 'MF'): continue
            data = z.read(i.filename)
            if any(i.filename.startswith(p) for p in names):
                assert i.filename in theirs, i.filename; new = d.read(i.filename)
                if new != data: print(f'{i.filename}: {len(data)} -> {len(new)} bytes'); data = new; n += 1
            o.writestr(i, data, compress_type=i.compress_type)
    assert n, 'nothing was swapped'
    aligned = os.path.join(t, 'aligned.apk')
    subprocess.run([tools + r'\zipalign.exe', '-f', '-P', '16', '4', plain, aligned], check=True)
    java = ['java', '-jar', tools + r'\lib\apksigner.jar']
    subprocess.run(java + ['sign', '--ks', lab + r'\keys\idroid-mt6878.keystore', '--ks-pass', 'pass:android', '--key-pass', 'pass:android', '--out', out, aligned], check=True)
    subprocess.run(java + ['verify', out], check=True)
print('made', out)
