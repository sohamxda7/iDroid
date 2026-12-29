# SPDX-License-Identifier: GPL-3.0-or-later
import re,glob,os
from dupes_load import load
iss={i['number']:i for i in load('issues')}
A=re.compile(r'stage_creation_feedback|StageCreationFeedback|PipelineCreationFeedback|create_compute_pipelines|vkCreateComputePipelines',re.I)
B=re.compile(r'g_swap_done|g_swap_enqueued|kSwap[A-Z]\w*|g_swaps\.size\(\)|g_swaps_changed\.wait|void swap_end|wait_hidden|max_?swaps|swaps?_in_flight|in_flight_swaps|pending_swaps',re.I)
for name,q in (('compute create or its feedback',A),('the swap queue',B)):
    print('=====',name)
    for f in sorted(glob.glob('diffs/*.diff'),key=lambda x:int(re.findall(r'\d+',x)[-1])):
        n=int(re.findall(r'\d+',os.path.basename(f))[0]); h=[l for l in open(f,encoding='utf-8',errors='replace') if re.match(r'[+-](?![+-])',l) and q.search(l)]
        if h: i=iss.get(n,{}); print(f"#{n} {i.get('state')} {i.get('title','')[:78]} | {len(h)}: "+' ## '.join(re.sub(r'\s+',' ',x)[:130] for x in h[:3]))
