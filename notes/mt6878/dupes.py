# SPDX-License-Identifier: GPL-3.0-or-later
# dupes.py: every open pull request of upstream whose diff touches what our two fixes change
import json, re, subprocess, concurrent.futures as cf
def gh(*a): return subprocess.run(['gh', *a], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
Q = '''query($c:String){repository(owner:"tiann",name:"iDroid"){pullRequests(states:OPEN,first:50,after:$c){pageInfo{hasNextPage endCursor}
nodes{number title author{login} files(first:100){totalCount nodes{path}}}}}}'''
prs = []; c = None
while True:
    r = json.loads(gh('api', 'graphql', '-f', 'query=' + Q, *(['-f', 'c=' + c] if c else [])))['data']['repository']['pullRequests']
    prs += r['nodes']
    if not r['pageInfo']['hasNextPage']: break
    c = r['pageInfo']['endCursor']
hit = [p for p in prs if p['files']['totalCount'] > 100 or any(f['path'] == 'kernel/iokit.cpp' or f['path'].startswith('gpu/patches/metal2vulkan/') for f in p['files']['nodes'])]
print('open PRs', len(prs), '; touching kernel/iokit.cpp or metal2vulkan patches', len(hit))
A = re.compile(r'swap_end|SwapEnd|g_swap_done|g_swap_enqueued|g_swaps\b|show_swaps|kSwap')
B = re.compile(r'CreationFeedback|create_compute_pipelines|vkCreateComputePipelines|timed_creation')
def look(p):
    d = gh('pr', 'diff', str(p['number']), '-R', 'tiann/iDroid')
    ch = [l for l in d.split('\n') if l[:1] in '+-' and l[:3] not in ('+++', '---')]
    return p, len(d), sum(1 for l in ch if A.search(l)), sum(1 for l in ch if B.search(l))
with cf.ThreadPoolExecutor(6) as ex:
    R = list(ex.map(look, hit))
print('diffs that could not be read:', [p['number'] for p, n, a, b in R if not n])
for p, n, a, b in sorted(R, key=lambda r: -(r[2] + r[3])):
    if a or b: print(f"#{p['number']} {(p['author'] or {}).get('login')}: swap lines {a}, compute-create lines {b}: {p['title'][:110]}")
