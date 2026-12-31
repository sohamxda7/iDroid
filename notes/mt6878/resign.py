# SPDX-License-Identifier: GPL-3.0-or-later
"""resign.py IN.apk OUT.apk: an official build signed with the lab's key, so that it installs over the ones before it"""
import os, subprocess, sys, tempfile
src, out = sys.argv[1:3]; lab = r'C:\Users\soham\idroid-lab'; tools = lab + r'\sdk\build-tools\android-37.0'
java = ['java', '-jar', tools + r'\lib\apksigner.jar']
with tempfile.TemporaryDirectory() as t:
    aligned = os.path.join(t, 'aligned.apk')
    subprocess.run([tools + r'\zipalign.exe', '-f', '-P', '16', '4', src, aligned], check=True)
    subprocess.run(java + ['sign', '--ks', lab + r'\keys\idroid-mt6878.keystore', '--ks-pass', 'pass:android', '--key-pass', 'pass:android', '--out', out, aligned], check=True)
subprocess.run(java + ['verify', out], check=True); print('made', out)
