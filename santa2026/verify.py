import sys, json, csv
import pandas as pd
def check(start,targets,limit,regs,prog):
    r=[0]*regs
    for i,v in enumerate(start): r[i]=v
    need=set(targets)-set(start)
    if len(prog)>10**6: return False,'long'
    for k,ins in enumerate(prog):
        op,a,b,d=ins
        if not(0<=a<regs and 0<=b<regs and 0<=d<regs): return False,'idx'
        x,y=r[a],r[b]
        if op=='+': v=x+y
        elif op=='-': v=x-y
        elif op=='*': v=x*y
        elif op=='/':
            if y==0 or x%y: return False,'div@%d'%k
            v=x//y
        else: return False,'op'
        if v<1 or v>limit: return False,'range@%d v=%d'%(k,v)
        r[d]=v; need.discard(v)
    return (not need), len(need)
if __name__=='__main__':
    puz=pd.read_csv(sys.argv[1]).set_index('id'); sub=pd.read_csv(sys.argv[2])
    tot=0; bad=0
    for _,row in sub.iterrows():
        p=puz.loc[row.id]; prog=json.loads(row.program)
        ok,info=check(json.loads(p.starting_values),json.loads(p.targets),int(p.value_limit),int(p.registers),prog)
        if ok: tot+=len(prog)
        else: bad+=1; print('BAD',row.id,info)
    print('rows',len(sub),'bad',bad,'total_len(valid)',tot)
