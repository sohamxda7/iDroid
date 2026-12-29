# SPDX-License-Identifier: GPL-3.0-or-later
import json,glob
def load(d):
    r={}
    for f in glob.glob(d+'/*.json'):
        try: v=json.load(open(f,encoding='utf-8'))
        except Exception as e: print('bad',f,e); continue
        if isinstance(v,list):
            for i in v: r[i['id']]=i
    return list(r.values())
