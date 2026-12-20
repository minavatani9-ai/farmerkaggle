// Window re-solve by minimum-helper search. For window [i,j) of a baseline program: required values V (live-out of window + targets
// completed inside). Find derivation of V from state_i using fewer helper instructions; rename suffix registers; verify.
#define NOMAIN
#include "solver.cpp"
static vector<array<u64,4>> parseProg(const string&s){ vector<array<u64,4>> v; size_t i=0; while(i+2<s.size()){ if(s[i]=='['&&strchr("+-*/",s[i+1])&&s[i+2]==','){ char op=s[i+1]; i+=3; u64 n[3]; for(int k=0;k<3;k++){ while(!isdigit(s[i])) i++; u64 x=0; while(isdigit(s[i])){x=x*10+s[i]-'0';i++;} n[k]=x;} v.push_back({(u64)op,n[0],n[1],n[2]}); } else i++; } return v; }
static u64 applyOp(char op,u64 x,u64 y){ switch(op){case '+':return x+y;case '-':return x-y;case '*':return x*y;default:return x/y;} }
static bool checkProg(const Puzzle&P,const vector<array<u64,4>>&pr){ array<u64,NREG> r{}; for(size_t i=0;i<P.S.size();i++) r[i]=P.S[i]; set<u64> need(P.T.begin(),P.T.end()); for(u64 s:P.S) need.erase(s);
  for(auto&ins:pr){ char op=ins[0]; if(ins[1]>=NREG||ins[2]>=NREG||ins[3]>=NREG) return false; u64 x=r[ins[1]],y=r[ins[2]]; if(op=='/'&&(y==0||x%y)) return false; if(op=='-'&&x<=y) return false; u64 v; if(op=='*'){ i128 p=(i128)x*y; if(p>(i128)P.lim) return false; v=(u64)p;} else v=applyOp(op,x,y); if(v<1||v>P.lim) return false; r[ins[3]]=v; need.erase(v);} return need.empty(); }

struct VS{ vector<u64> pool; vector<u64> R; vector<Step> steps; };
static u64 LIM;
static inline bool inpool(const vector<u64>&p,u64 v){ return binary_search(p.begin(),p.end(),v); }
static void addpool(vector<u64>&p,u64 v){ p.insert(upper_bound(p.begin(),p.end(),v),v); }
static bool derive1(const vector<u64>&P,u64 v,Step&out){
  for(u64 c:P){
    if(v>c && inpool(P,v-c)){ out={'+',v-c,c,v}; return true; }
    if(v+c<=LIM && inpool(P,v+c)){ out={'-',v+c,c,v}; return true; }
    if(c>v && inpool(P,c-v)){ out={'-',c,c-v,v}; return true; }
    if(c>1 && v%c==0 && inpool(P,v/c)){ out={'*',v/c,c,v}; return true; }
    if(c>1 && (i128)v*c<=(i128)LIM && inpool(P,v*c)){ out={'/',v*c,c,v}; return true; }
    if(c%v==0 && inpool(P,c/v)){ out={'/',c,c/v,v}; return true; }
  }
  return false; }
static void closure(VS&s){ bool ch=true; while(ch&&!s.R.empty()){ ch=false; for(size_t k=0;k<s.R.size();k++){ Step st; if(derive1(s.pool,s.R[k],st)){ s.steps.push_back(st); addpool(s.pool,s.R[k]); s.R.erase(s.R.begin()+k); ch=true; break; } } } }
static long nodeCount=0, nodeCap=2000;
static bool ids(VS&s,int hl,VS&res,int beam){
  closure(s); if(s.R.empty()){ res=s; return true; }
  if(hl<=0||++nodeCount>nodeCap) return false;
  // F1 hash of pool
  unordered_map<u64,Step> F1; auto&P=s.pool; int n=P.size();
  auto addf=[&](char op,u64 a,u64 b){ u64 r; if(fwd(op,a,b,LIM,r)&&!inpool(P,r)&&!F1.count(r)) F1[r]={op,a,b,r}; };
  for(int i=0;i<n;i++){ u64 a=P[i]; addf('+',a,a); addf('*',a,a);
    for(int j=0;j<n;j++){ if(i==j) continue; u64 b=P[j]; if(i<j){addf('+',a,b);addf('*',a,b);} addf('-',a,b); addf('/',a,b);} }
  struct Cand{ int cost; vector<Step> st; int rem; };
  vector<Cand> cands; set<vector<u64>> seen;
  vector<BE> B1,B2;
  for(u64 v:s.R){ back(v,P,LIM,B1);
    for(auto&b:B1){ auto it=F1.find(b.x); if(it!=F1.end()){ vector<u64> key={b.x}; if(seen.insert(key).second) cands.push_back({1,{it->second},0}); } }
    if(hl>=2) for(auto&b:B1){ if(inpool(P,b.x)) continue; back(b.x,P,LIM,B2); for(auto&b2:B2){ auto it=F1.find(b2.x); if(it!=F1.end()){ vector<u64> key={b2.x,b.x}; if(seen.insert(key).second){ Step s2= b.flip? Step{b.op,b.c,b2.x,0}:Step{b.op,b2.x,b.c,0}; s2.r=0; 
        // second step produces b.x from b2.x: use mk(b2,b.x)
        Step st2=mk(b2,b.x); cands.push_back({2,{it->second,st2},0}); } } } }
  }
  for(auto&c:cands){ VS t=s; for(auto&st:c.st){ t.steps.push_back(st); addpool(t.pool,st.r); } // helper values may coincide with R
    for(auto&st:c.st){ auto it=find(t.R.begin(),t.R.end(),st.r); if(it!=t.R.end()) t.R.erase(it); }
    closure(t); c.rem=t.R.size(); }
  sort(cands.begin(),cands.end(),[](const Cand&a,const Cand&b){ if(a.rem!=b.rem) return a.rem<b.rem; return a.cost<b.cost; });
  int tried=0; for(auto&c:cands){ if(c.cost>hl) continue; if(tried++>=beam) break; VS t=s; for(auto&st:c.st){ t.steps.push_back(st); addpool(t.pool,st.r); auto it=find(t.R.begin(),t.R.end(),st.r); if(it!=t.R.end()) t.R.erase(it);} if(ids(t,hl-c.cost,res,beam)) return true; if(nodeCount>nodeCap) return false; }
  return false; }

int main(int argc,char**argv){
  string puz=argv[1], basef=argv[2], outp=argv[3]; int W=atoi(argv[4]); int lo=atoi(argv[5]),hi=atoi(argv[6]); int nth=atoi(argv[7]); nodeCap=atol(argv[8]); int beam=atoi(argv[9]); int prefixOnly=argc>10?atoi(argv[10]):0;
  ifstream f(puz); string line; getline(f,line); vector<Puzzle> ps; map<string,int> pid;
  while(getline(f,line)){ auto c=splitCSV(line); Puzzle p; p.id=c[0]; p.S=parseArr(c[1]); p.T=parseArr(c[2]); p.lim=stoull(c[3]); pid[p.id]=ps.size(); ps.push_back(p); }
  ifstream g(basef); getline(g,line); vector<vector<array<u64,4>>> base(ps.size());
  while(getline(g,line)){ auto c=splitCSV(line); base[pid[c[0]]]=parseProg(c[1]); }
  hi=min<int>(hi,ps.size()); vector<vector<array<u64,4>>> best=base; atomic<int> nxt(lo); atomic<long> gain(0), tried(0);
  auto work=[&](){ thread_local long nc; while(true){ int pi=nxt++; if(pi>=hi) break; auto&P=ps[pi]; LIM=P.lim; bool improvedAny=true; int rounds=0;
    while(improvedAny&&rounds++<6){ improvedAny=false; auto B=best[pi]; int n=B.size();
      vector<array<u64,NREG>> states; array<u64,NREG> r{}; for(size_t i=0;i<P.S.size();i++) r[i]=P.S[i];
      set<u64> need(P.T.begin(),P.T.end()); for(u64 s:P.S) need.erase(s); vector<int> ev;
      for(int i=0;i<n;i++){ states.push_back(r); auto&ins=B[i]; u64 v=applyOp((char)ins[0],r[ins[1]],r[ins[2]]); r[ins[3]]=v; if(need.count(v)){ need.erase(v); ev.push_back(i);} }
      states.push_back(r); int m=ev.size();
      for(int a=-1;a<m && !improvedAny;a++){ if(prefixOnly&&a>=0) break; int i=(a<0)?0:ev[a]+1;
        for(int w=1;w<=W&&a+w<m && !improvedAny;w++){ int j=ev[a+w]+1; int len=j-i; if(len<3) continue;
          // live-in regs of suffix
          set<int> written,live; for(int q=j;q<n;q++){ for(u64 x:{B[q][1],B[q][2]}) if(!written.count(x)) live.insert(x); written.insert(B[q][3]); }
          set<u64> Lvals; for(int q:live) Lvals.insert(states[j][q]);
          set<u64> present; for(int q=0;q<NREG;q++) if(states[i][q]) present.insert(states[i][q]);
          set<u64> V; for(u64 v:Lvals) if(!present.count(v)) V.insert(v);
          for(int q=a<0?0:a+1;q<=a+w;q++){} // targets completed in [i,j): ev[a+1..a+w]
          for(int q=a+1;q<=a+w;q++){ u64 v=applyOp((char)B[ev[q]][0],states[ev[q]][B[ev[q]][1]],states[ev[q]][B[ev[q]][2]]); if(!present.count(v)) V.insert(v); }
          int slack=getenv("SLACK")?atoi(getenv("SLACK")):0; int hb=len-1-(int)V.size()+slack; if(hb<0) continue;
          VS s0; for(u64 v:present) s0.pool.push_back(v); sort(s0.pool.begin(),s0.pool.end()); for(u64 v:V) s0.R.push_back(v);
          VS res; bool ok=false; nodeCount=0; tried++;
          for(int h=0;h<=hb&&!ok;h++){ nodeCount=0; VS t=s0; ok=ids(t,h,res,beam); }
          if(slack){ static mutex dm; lock_guard<mutex> lg(dm); fprintf(stderr,"diag %s [%d,%d) len=%d V=%zu hb=%d found=%d helpers_used=%zu\n",P.id.c_str(),i,j,len,V.size(),hb,(int)ok,ok?res.steps.size()-V.size():0); continue; }
          if(!ok) continue;
          // build register-level program via Solver emit
          Solver S; S.pz=P; memset(S.val,0,sizeof S.val); for(int q=0;q<NREG;q++){S.tier[q]=-1;S.touch[q]=0;}
          for(int q=0;q<NREG;q++) if(states[i][q]){ S.val[q]=states[i][q]; S.tier[q]= Lvals.count(states[i][q])?3:1; }
          S.R=set<u64>(V.begin(),V.end()); S.required=S.R;
          // protect all V values: tier 3 when created (emit sets 2 for R members; bump below)
          S.emit(res.steps);
          // protection: ensure all V and Lvals present
          bool good=true; array<u64,NREG> N{}; for(int q=0;q<NREG;q++) N[q]=S.val[q];
          // sigma
          vector<int> sigma(NREG,-1); vector<bool> usedN(NREG,false);
          for(int q:live){ u64 want=states[j][q]; int f=-1; for(int z=0;z<NREG;z++) if(!usedN[z]&&N[z]==want){f=z;break;} if(f<0){good=false;break;} sigma[q]=f; usedN[f]=true; }
          if(!good) continue;
          vector<int> freeN; for(int z=0;z<NREG;z++) if(!usedN[z]) freeN.push_back(z); size_t fi=0; for(int q=0;q<NREG;q++) if(sigma[q]<0) sigma[q]=freeN[fi++];
          vector<array<u64,4>> np(B.begin(),B.begin()+i); for(auto&x:S.prog) np.push_back(x);
          for(int q=j;q<n;q++) np.push_back({B[q][0],(u64)sigma[B[q][1]],(u64)sigma[B[q][2]],(u64)sigma[B[q][3]]});
          if((int)np.size()<n && checkProg(P,np)){ fprintf(stderr,"IMPROVED %s win[%d,%d) %d -> %zu\n",P.id.c_str(),i,j,n,np.size()); best[pi]=np; improvedAny=true; }
        } } } };
  };
  vector<thread> th; for(int i=0;i<nth;i++) th.emplace_back(work); for(auto&t:th) t.join();
  ofstream o(outp); o<<"id,program\n"; long tot=0; for(size_t i=0;i<ps.size();i++){ auto&pr=best[i]; string s="[";
    for(size_t k=0;k<pr.size();k++){ if(k) s+=","; s+="[\"\"";s+=(char)pr[k][0];s+="\"\","+to_string(pr[k][1])+","+to_string(pr[k][2])+","+to_string(pr[k][3])+"]"; } s+="]"; o<<ps[i].id<<",\""<<s<<"\"\n"; tot+=pr.size(); }
  fprintf(stderr,"TOTAL %ld windows_tried %ld\n",tot,(long)tried); }
