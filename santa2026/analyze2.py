import pandas as pd, json, math, collections
D='/tmp/claude-0/s/838952852115/scratchpad'
p=pd.read_csv(D+'/data/puzzles.csv').set_index('id'); s=pd.read_csv(D+'/base/submission.csv')
bins=collections.defaultdict(lambda:[0,0]); pos=collections.defaultdict(lambda:[0,0]); order_asc=0; ordn=0; tail=0
for _,row in s.iterrows():
    pr=json.loads(row.program); P=p.loc[row.id]; T=sorted(set(json.loads(P.targets))-set(json.loads(P.starting_values))); S=json.loads(P.starting_values)
    r=[0]*48
    for i,v in enumerate(S): r[i]=v
    need=set(T); events=[]
    for i,(op,a,b,d) in enumerate(pr):
        x,y=r[a],r[b]; v={'+':x+y,'-':x-y,'*':x*y,'/':x//y}[op]; r[d]=v
        if v in need: need.discard(v); events.append((i,v))
    prev=-1; vs=[v for _,v in events]
    # order of completion vs ascending
    idx={t:k for k,t in enumerate(T)}
    for a,b in zip(vs,vs[1:]):
        ordn+=1; order_asc+= b>a
    tail+= len(pr)-1-events[-1][0] if events else 0
    gaps={t:(t-(T[k-1] if k else 0)) for k,t in enumerate(T)}
    for k,(i,v) in enumerate(events):
        c=i-prev; prev=i
        b=int(math.log2(gaps[v]+1)//4*4)
        bins[b][0]+=c; bins[b][1]+=1
        pos[min(k,10)][0]+=c; pos[min(k,10)][1]+=1
print('asc fraction of consecutive completions',order_asc/ordn,'tail instrs',tail)
for b in sorted(bins): print('gapbits',b,'-',b+3,'n',bins[b][1],'avg cost',round(bins[b][0]/bins[b][1],2))
for k in sorted(pos): print('completion #',k,'avg',round(pos[k][0]/pos[k][1],2))
