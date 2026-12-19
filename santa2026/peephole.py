import pandas as pd, json, sys, itertools
from verify import check
D='/tmp/claude-0/s/838952852115/scratchpad'
OPS='+-*/'
def ap(op,x,y):
    if op=='+': return x+y
    if op=='-': return x-y if x>y else None
    if op=='*': return x*y
    if op=='/': return x//y if y and x%y==0 else None
def prune(prog,S,T,lim):
    # simulate, find defs
    n=len(prog); r=[0]*48; defi=[-1]*48; need=set(T)-set(S); first={}; reads=[]
    for i,(op,a,b,d) in enumerate(prog):
        reads.append((defi[a],defi[b]))
        v=ap(op,r[a],r[b])
        if v is None or v<1 or v>lim: return None
        r[d]=v; defi[d]=i
        if v in need and v not in first: first[v]=i
    if len(first)<len(need): return None
    needed=set(first.values()); stack=list(needed)
    while stack:
        i=stack.pop()
        for j in reads[i]:
            if j>=0 and j not in needed: needed.add(j); stack.append(j)
    return [prog[i] for i in range(n) if i in needed]
def improve(P_S,P_T,lim,prog):
    cur=prune(prog,P_S,P_T,lim); 
    if cur is None: return prog
    changed=True
    while changed:
        changed=False
        r=[0]*48
        for i,v in enumerate(P_S): r[i]=v
        states=[]
        for (op,a,b,d) in cur:
            states.append(list(r)); r[d]=ap(op,r[a],r[b])
        for i,(op,a,b,d) in enumerate(cur):
            st=states[i]; v=ap(op,st[a],st[b]); seen={}
            # alternatives
            vals={}
            for ra in range(48):
                if st[ra]==0: continue
                for rb in range(48):
                    if st[rb]==0: continue
                    for o in OPS:
                        if (o,ra,rb)==(op,a,b): continue
                        if o in '+*' and ra>rb and False: pass
                        if ap(o,st[ra],st[rb])==v:
                            cand=list(cur); cand[i]=(o,ra,rb,d)
                            pr=prune(cand,P_S,P_T,lim)
                            if pr is not None and len(pr)<len(cur):
                                cur=pr; changed=True; break
                    if changed: break
                if changed: break
            if changed: break
    return cur
if __name__=='__main__':
    p=pd.read_csv(D+'/data/puzzles.csv').set_index('id'); s=pd.read_csv(D+'/base/submission.csv')
    lo,hi=int(sys.argv[1]),int(sys.argv[2]); tot=0; out=[]
    for _,row in s.iloc[lo:hi].iterrows():
        P=p.loc[row.id]; S=json.loads(P.starting_values); T=json.loads(P.targets); prog=[tuple(x) for x in json.loads(row.program)]
        new=improve(S,T,int(P.value_limit),prog)
        ok,_=check(S,T,int(P.value_limit),48,[list(x) for x in new])
        if len(new)<len(prog) and ok: print(row.id,len(prog),'->',len(new),flush=True)
        tot+=len(prog)-len(new) if ok else 0
    print('gain',tot)
