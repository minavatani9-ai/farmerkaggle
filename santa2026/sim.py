import json
def simulate(start, targets, limit, regs, prog, strict_order=True):
    r=[0]*regs
    for i,v in enumerate(start): r[i]=v
    ti=0; seen=set(); first={}
    for k,(op,a,b,d) in enumerate(prog):
        x,y=r[a],r[b]
        if op=='+': v=x+y
        elif op=='-': v=x-y
        elif op=='*': v=x*y
        elif op=='/':
            if y==0: return False,'div0@%d'%k
            v=x//y
        else: return False,'badop'
        if v<0: return False,'neg@%d'%k
        if v>limit: return False,'limit@%d'%k
        r[d]=v
        if ti<len(targets) and v==targets[ti]:
            ti+=1
            while ti<len(targets) and targets[ti]==targets[ti-1]: ti+=1
    return ti==len(targets), ti
