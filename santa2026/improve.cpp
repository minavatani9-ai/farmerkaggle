// Tail re-solve: for each baseline puzzle, try to rebuild the last k targets with fewer instructions.
#define NOMAIN
#include "solver.cpp"
static vector<array<u64,4>> parseProg(const string&s){ vector<array<u64,4>> v; size_t i=0; while(i+2<s.size()){ if(s[i]=='['&&strchr("+-*/",s[i+1])&&s[i+2]==','){ char op=s[i+1]; i+=3; u64 n[3]; for(int k=0;k<3;k++){ while(!isdigit(s[i])) i++; u64 x=0; while(isdigit(s[i])){x=x*10+s[i]-'0';i++;} n[k]=x;} v.push_back({(u64)op,n[0],n[1],n[2]}); } else i++; } return v; }
static u64 applyOp(char op,u64 x,u64 y){ switch(op){case '+':return x+y;case '-':return x-y;case '*':return x*y;default:return x/y;} }
static bool checkProg(const Puzzle&P,const vector<array<u64,4>>&pr){ array<u64,NREG> r{}; for(size_t i=0;i<P.S.size();i++) r[i]=P.S[i]; set<u64> need(P.T.begin(),P.T.end()); for(u64 s:P.S) need.erase(s);
  for(auto&ins:pr){ char op=ins[0]; u64 x=r[ins[1]],y=r[ins[2]]; if(op=='/'&&(y==0||x%y)) return false; if(op=='-'&&x<=y) return false; u64 v; if(op=='*'){ i128 p=(i128)x*y; if(p>(i128)P.lim) return false; v=(u64)p;} else v=applyOp(op,x,y); if(v<1||v>P.lim) return false; r[ins[3]]=v; need.erase(v);} return need.empty(); }
thread_local long nodes=0; long maxNodes=4000;
static bool dfs(Solver& S,int used,int budget,Solver& res){
  if(S.R.empty()){ res=S; return true; }
  if(++nodes>maxNodes) return false;
  int r=S.R.size(); if(used+r>budget) return false;
  S.refreshP(); S.C.build();
  vector<pair<int,u64>> cand; vector<vector<Step>> sol;
  int room=budget-used-(r-1);
  for(u64 t:S.R){ vector<Step> st; int c=search(S.C,t,min(room,4),st); if(c){ cand.push_back({c,t}); sol.push_back(st);} }
  if(cand.empty() && room>=5){ for(u64 t:S.R){ vector<Step> st; if(search5(S.C,t,st)){ cand.push_back({5,t}); sol.push_back(st); break; } } }
  vector<int> idx(cand.size()); iota(idx.begin(),idx.end(),0); sort(idx.begin(),idx.end(),[&](int a,int b){return cand[a].first<cand[b].first;});
  for(int ii:idx){
    Solver T=S; size_t before=T.prog.size(); T.emit(sol[ii]); T.markDone(); int c=T.prog.size()-before;
    if(dfs(T,used+c,budget,res)) return true;
    if(nodes>maxNodes) return false;
  }
  return false;
}
int main(int argc,char**argv){
  string puz=argv[1], basef=argv[2], outp=argv[3]; int K=atoi(argv[4]); int lo=atoi(argv[5]),hi=atoi(argv[6]); int nth=atoi(argv[7]); maxNodes=argc>8?atol(argv[8]):4000;
  ifstream f(puz); string line; getline(f,line); vector<Puzzle> ps; map<string,int> pid;
  while(getline(f,line)){ auto c=splitCSV(line); Puzzle p; p.id=c[0]; p.S=parseArr(c[1]); p.T=parseArr(c[2]); p.lim=stoull(c[3]); pid[p.id]=ps.size(); ps.push_back(p); }
  ifstream g(basef); getline(g,line); vector<vector<array<u64,4>>> base(ps.size());
  while(getline(g,line)){ auto c=splitCSV(line); base[pid[c[0]]]=parseProg(c[1]); }
  hi=min<int>(hi,ps.size()); vector<vector<array<u64,4>>> best=base; atomic<int> nxt(lo); atomic<long> gain(0);
  auto work=[&](){ while(true){ int pi=nxt++; if(pi>=hi) break; auto&P=ps[pi]; auto&B=base[pi]; int n=B.size();
      vector<array<u64,NREG>> states; array<u64,NREG> r{}; for(size_t i=0;i<P.S.size();i++) r[i]=P.S[i];
      set<u64> need(P.T.begin(),P.T.end()); for(u64 s:P.S) need.erase(s);
      vector<int> ev; vector<set<u64>> remAt;
      for(int i=0;i<n;i++){ states.push_back(r); remAt.push_back(need); auto&ins=B[i]; u64 v=applyOp((char)ins[0],r[ins[1]],r[ins[2]]); r[ins[3]]=v; if(need.count(v)){ need.erase(v); ev.push_back(i);} }
      int m=ev.size(); int bl=n;
      for(int k=1;k<=K&&k<=m;k++){ int i0=(m-k-1>=0)?ev[m-k-1]+1:0; int L=n-i0; if(L<2) continue;
        Solver S; S.pz=P; memset(S.val,0,sizeof S.val); for(int j=0;j<NREG;j++){S.tier[j]=-1;S.touch[j]=0;}
        for(int j=0;j<NREG;j++) if(states[i0][j]){ S.val[j]=states[i0][j]; S.tier[j]=1; for(u64 t:P.T) if(t==S.val[j]) S.tier[j]=2; }
        S.R=remAt[i0]; S.required=S.R; S.C.F2.init(22); nodes=0; Solver res; res.C.F2.init(1);
        int slack=getenv("SLACK")?atoi(getenv("SLACK")):0; bool okd=dfs(S,0,L-1+slack,res); if(getenv("SLACK")) fprintf(stderr,"%s k=%d L=%d found=%d len=%zu nodes=%ld\n",P.id.c_str(),k,L,(int)okd,res.prog.size(),nodes); if(okd&&slack==0){ vector<array<u64,4>> np(B.begin(),B.begin()+i0); for(auto&x:res.prog) np.push_back(x);
          if((int)np.size()<bl && checkProg(P,np)){ bl=np.size(); best[pi]=np; fprintf(stderr,"IMPROVED %s k=%d %d -> %d\n",P.id.c_str(),k,n,bl); } }
      }
      gain+=n-bl; } };
  vector<thread> th; for(int i=0;i<nth;i++) th.emplace_back(work); for(auto&t:th) t.join();
  ofstream o(outp); o<<"id,program\n"; long tot=0; for(size_t i=0;i<ps.size();i++){ auto&pr=best[i]; string s="[";
    for(size_t k=0;k<pr.size();k++){ if(k) s+=","; s+="[\"\"";s+=(char)pr[k][0];s+="\"\","+to_string(pr[k][1])+","+to_string(pr[k][2])+","+to_string(pr[k][3])+"]"; } s+="]"; o<<ps[i].id<<",\""<<s<<"\"\n"; tot+=pr.size(); }
  fprintf(stderr,"TOTAL %ld gain %ld\n",tot,(long)gain); }
