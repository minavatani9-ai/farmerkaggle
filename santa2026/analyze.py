import pandas as pd, json, sys
D='/tmp/claude-0/s/838952852115/scratchpad'
p=pd.read_csv(D+'/data/puzzles.csv').set_index('id'); s=pd.read_csv(D+'/base/submission.csv')
dead=0; dup=0; tot=0; perpuz=[]
for _,row in s.iterrows():
    pr=json.loads(row.program); P=p.loc[row.id]; T=set(json.loads(P.targets)); S=json.loads(P.starting_values)
    r=[0]*48
    for i,v in enumerate(S): r[i]=v
    n=len(pr); vals=[]; used=[False]*n; last=[None]*48
    for i,(op,a,b,d) in enumerate(pr):
        for q in (a,b):
            if last[q] is not None: used[last[q]]=True
        x,y=r[a],r[b]; v={'+':x+y,'-':x-y,'*':x*y,'/':x//y}[op]; r[d]=v; last[d]=i; vals.append(v)
    # first occurrence of targets
    need=set(T)-set(S); first=set()
    for i,v in enumerate(vals):
        if v in need: need.discard(v); first.add(i)
    d_=sum(1 for i in range(n) if not used[i] and i not in first)
    dead+=d_; tot+=n
    # duplicate value recomputation
    seen=set(S); 
    for v in vals:
        if v in seen: dup+=1
        seen.add(v)
print('instructions',tot,'unused non-target-first',dead,'recompute-existing-value',dup)
