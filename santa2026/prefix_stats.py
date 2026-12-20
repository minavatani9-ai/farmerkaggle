import pandas as pd, json, collections
D='/tmp/claude-0/s/838952852115/scratchpad'
p=pd.read_csv(D+'/data/puzzles.csv').set_index('id'); s=pd.read_csv(D+'/base/submission.csv')
agg=collections.defaultdict(list)
for _,row in s.iterrows():
    pr=json.loads(row.program); P=p.loc[row.id]; S=json.loads(P.starting_values); T=set(json.loads(P.targets))-set(S)
    r=[0]*48
    for i,v in enumerate(S): r[i]=v
    need=set(T); ev=[]; states=[]
    for i,(op,a,b,d) in enumerate(pr):
        states.append(list(r)); x,y=r[a],r[b]; v={'+':x+y,'-':x-y,'*':x*y,'/':x//y}[op]; r[d]=v
        if v in need: need.discard(v); ev.append(i)
    n=len(pr)
    # live-in of suffix from position i0: registers read before written
    for k in (1,2,3,4,6):
        if k>len(ev): continue
        i0=ev[k-1]+1; written=set(); live=set()
        for (op,a,b,d) in pr[i0:]:
            for q in (a,b):
                if q not in written: live.add(q)
            written.add(d)
        st=states[i0] if i0<n else r
        init=[0]*48
        for i,v in enumerate(S): init[i]=v
        vals={st[q] for q in live}-set(S)  # values needing production
        agg[k].append((i0,len(vals)))
for k in agg:
    a=agg[k]; print('k',k,'avg prefix len',sum(x for x,_ in a)/len(a),'avg live values to produce',sum(y for _,y in a)/len(a),'avg slack',sum(x-y for x,y in a)/len(a))
