# SPDX-License-Identifier: GPL-3.0-or-later
import re,sys
from dupes_load import load
iss={i['number']:i for i in load('issues')}
def kind(n):
    i=iss.get(n)
    if not i: return '?'
    if 'pull_request' not in i: return 'issue '+i['state']
    return 'PR '+('open' if i['state']=='open' else 'merged' if i['pull_request'].get('merged_at') else 'rejected')
texts=[(n,'text',(i['title'] or '')+'\n'+(i['body'] or '')) for n,i in iss.items()]
texts+=[(int(c['issue_url'].rsplit('/',1)[1]),'comment',c['body'] or '') for c in load('comments')]
texts+=[(int(c['pull_request_url'].rsplit('/',1)[1]),'review',(c['body'] or '')) for c in load('review')]
print(len(texts),'texts')
Q={
 'A. feedback stage count':r'StageCreationFeedbackCount|stage_creation_feedback|StageCreationFeedbacks|creation feedback|PipelineCreationFeedback|06566',
 'B. compute create crashes':r'vkCreateComputePipelines[^\n]{0,120}(signal|SIGSEGV|crash|fault|ended)|(signal 11|SIGSEGV|segfault)[^\n]{0,120}vkCreateComputePipelines',
 'C. limit on queued swaps':r'g_swap_done|g_swap_enqueued|kSwapsPending|show_swaps[^\n]{0,160}(queue|backlog|bound|limit|depth)|(queue|backlog|bound|limit|depth)[^\n]{0,160}show_swaps|SwapEnd[^\n]{0,120}(wait|block|back.?pressure|pace|throttl|bound|limit)|swap (queue|backlog)[^\n]{0,80}(limit|bound|grow|depth|stale)',
 'D. stale frames shown late':r'(stale|old|queued) (frames?|pictures?|swaps?)[^\n]{0,100}(behind|late|latency|catch up|pile|backlog)|frames? (pile|queue) up|back.?pressure',
}
for name,q in Q.items():
    hits={}
    for n,k,t in texts:
        for m in re.finditer(q,t,re.I):
            s=re.sub(r'\s+',' ',t[max(0,m.start()-60):m.end()+110]); hits.setdefault(n,[]).append((k,s))
    print('\n=====',name,':',len(hits),'numbers')
    for n in sorted(hits): print(f"#{n} [{kind(n)}] {(iss[n]['title'] if n in iss else '')[:80]} | {len(hits[n])}x {hits[n][0][0]}: {hits[n][0][1][:190]}")
