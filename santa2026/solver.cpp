// Santa 2026 Elf Calculator solver: greedy cheapest-target-first with meet-in-the-middle search.
// Safe op subset: + - * and EXACT division; all values kept in [1, limit].
#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64; typedef __int128 i128;
static const int NREG=48;
struct Step{char op; u64 a,b,r;};
struct HSet{ vector<u64> t; u64 mask; 
  void init(int lg){ t.assign(1ull<<lg,0); mask=(1ull<<lg)-1; }
  void clear(){ fill(t.begin(),t.end(),0);} 
  static inline u64 h(u64 x){ x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33; return x;}
  inline void ins(u64 v){ u64 i=h(v)&mask; while(t[i]){ if(t[i]==v) return; i=(i+1)&mask;} t[i]=v; }
  inline bool has(u64 v) const { u64 i=h(v)&mask; while(t[i]){ if(t[i]==v) return true; i=(i+1)&mask;} return false; }
};
static inline bool fwd(char op,u64 a,u64 b,u64 lim,u64&r){
  switch(op){
    case '+': r=a+b; return r<=lim;
    case '-': if(a<=b) return false; r=a-b; return true;
    case '*': { i128 p=(i128)a*b; if(p>(i128)lim) return false; r=(u64)p; return true; }
    case '/': if(b==0||a%b) return false; r=a/b; return r>=1;
  } return false; }
struct BE{ u64 x; char op; u64 c; int flip; }; // flip0: t = x op c ; flip1: t = c op x
static void back(u64 t,const vector<u64>&P,u64 lim,vector<BE>&out){
  out.clear();
  auto add=[&](u64 x,char op,u64 c,int fl){ if(x>=1&&x<=lim&&x!=t) out.push_back({x,op,c,fl}); };
  for(u64 c:P){
    if(t>c) add(t-c,'+',c,0);
    if(t+c<=lim) add(t+c,'-',c,0);
    if(c>t) add(c-t,'-',c,1);
    if(c>1 && t%c==0) add(t/c,'*',c,0);
    if(c>1 && (i128)t*c<=(i128)lim) add(t*c,'/',c,0);
    if(c%t==0 && c/t>=1) add(c/t,'/',c,1);
  }
  if(t%2==0) add(t/2,'+',t/2,0);
  u64 s=(u64)sqrtl((long double)t); while(s*s>t) s--; while((s+1)*(s+1)<=t) s++;
  if(s*s==t&&s>1) add(s,'*',s,0);
}
struct F1e{u64 r; char op; u64 a,b;};
struct Ctx{
  u64 lim; vector<u64> P; vector<F1e> F1; unordered_map<u64,int> f1idx; HSet F2;
  void build(){
    F1.clear(); f1idx.clear(); F1.reserve(8000);
    auto addf=[&](char op,u64 a,u64 b){ u64 r; if(fwd(op,a,b,lim,r)&&!f1idx.count(r)){ f1idx[r]=F1.size(); F1.push_back({r,op,a,b}); } };
    int n=P.size();
    for(int i=0;i<n;i++){ u64 a=P[i]; addf('+',a,a); addf('*',a,a); addf('/',a,a);
      for(int j=0;j<n;j++){ if(i==j) continue; u64 b=P[j]; if(i<j){ addf('+',a,b); addf('*',a,b);} addf('-',a,b); addf('/',a,b);} }
    F2.clear();
    for(auto&e:F1){ u64 u=e.r; u64 r;
      auto tr=[&](u64 c){ if(fwd('+',u,c,lim,r)) F2.ins(r); if(fwd('*',u,c,lim,r)) F2.ins(r); if(fwd('-',u,c,lim,r)) F2.ins(r); if(fwd('-',c,u,lim,r)) F2.ins(r); if(fwd('/',u,c,lim,r)) F2.ins(r); if(fwd('/',c,u,lim,r)) F2.ins(r); };
      for(u64 c:P) tr(c); tr(u);
    }
  }
  bool inP(u64 v){ return binary_search(P.begin(),P.end(),v); }
  // decode F1 value -> step
  Step st1(u64 v){ auto&e=F1[f1idx[v]]; return {e.op,e.a,e.b,e.r}; }
  // decode F2 value -> steps
  bool dec2(u64 v,vector<Step>&out){
    for(auto&e:F1){ u64 u=e.r; u64 r;
      auto tr=[&](u64 c)->bool{ char ops[6]={'+','*','-','-','/','/'};
        for(int k=0;k<6;k++){ u64 a=u,b=c; if(k==3||k==5) swap(a,b); if(fwd(ops[k],a,b,lim,r)&&r==v){ out.push_back({e.op,e.a,e.b,e.r}); out.push_back({ops[k],a,b,v}); return true;} } return false; };
      for(u64 c:P) if(tr(c)) return true; if(tr(u)) return true; }
    return false; }
};
static Step mk(const BE&b,u64 t){ return b.flip? Step{b.op,b.c,b.x,t}:Step{b.op,b.x,b.c,t}; }
// find cheapest program for t with cost<=maxc. returns cost or 0
static int search(Ctx&C,u64 t,int maxc,vector<Step>&out){
  out.clear(); auto&P=C.P; u64 lim=C.lim;
  if(C.f1idx.count(t)){ out.push_back(C.st1(t)); return 1; }
  vector<BE> B1,B2; back(t,P,lim,B1);
  if(maxc<2) return 0;
  for(auto&b:B1) if(C.f1idx.count(b.x)){ out.push_back(C.st1(b.x)); out.push_back(mk(b,t)); return 2; }
  if(maxc<3) return 0;
  for(auto&b:B1) if(C.F2.has(b.x)){ C.dec2(b.x,out); out.push_back(mk(b,t)); return 3; }
  for(auto&b:B1){ back(b.x,P,lim,B2); for(auto&b2:B2) if(C.f1idx.count(b2.x)){ out.push_back(C.st1(b2.x)); out.push_back(mk(b2,b.x)); out.push_back(mk(b,t)); return 3; } }
  // tree: t = x op y ; y in F1, x in F1
  auto tree=[&](bool xF2)->bool{
    for(auto&ey:C.F1){ u64 y=ey.r; u64 x;
      u64 cand[6]; int nc=0; 
      if(t>y) cand[nc++]=t-y;                // t=x+y
      if(t+y<=lim) cand[nc++]=t+y;           // t=x-y
      if(y>t) cand[nc++]=y-t;                // t=y-x
      if(y>1&&t%y==0) cand[nc++]=t/y;        // t=x*y
      if(y>1&&(i128)t*y<=(i128)lim) cand[nc++]=t*y; // t=x/y
      if(y%t==0) cand[nc++]=y/t;             // t=y/x
      for(int k=0;k<nc;k++){ x=cand[k]; if(x<1||x>lim) continue;
        bool ok= xF2? C.F2.has(x): C.f1idx.count(x)>0; if(!ok) continue;
        // determine op
        char op; u64 a,b; u64 r;
        static const char ops[6]={'+','-','-','*','/','/'}; // cand order may skip; recompute by trying
        bool found=false; const char tops[6]={'+','-','*','/'};
        for(char o:tops){ if(fwd(o,x,y,lim,r)&&r==t){op=o;a=x;b=y;found=true;break;} if(fwd(o,y,x,lim,r)&&r==t){op=o;a=y;b=x;found=true;break;} }
        if(!found) continue;
        if(xF2) C.dec2(x,out); else out.push_back(C.st1(x));
        out.push_back(C.st1(y)); out.push_back({op,a,b,t}); return true; }
    } return false; };
  if(tree(false)) return 3;
  if(maxc<4) return 0;
  // B2 intersect F2
  for(auto&b:B1){ back(b.x,P,lim,B2); for(auto&b2:B2) if(C.F2.has(b2.x)){ C.dec2(b2.x,out); out.push_back(mk(b2,b.x)); out.push_back(mk(b,t)); return 4; } }
  if(tree(true)) return 4;
  return 0;
}

static bool search5(Ctx&C,u64 t,vector<Step>&out){
  out.clear(); auto&P=C.P; u64 lim=C.lim;
  // (a) tree: x,y both in F2
  const char tops[4]={'+','-','*','/'};
  for(u64 yi=0;yi<C.F2.t.size();yi++){ u64 y=C.F2.t[yi]; if(!y) continue;
    u64 cand[6]; int nc=0;
    if(t>y) cand[nc++]=t-y; if(t+y<=lim) cand[nc++]=t+y; if(y>t) cand[nc++]=y-t;
    if(y>1&&t%y==0) cand[nc++]=t/y; if(y>1&&(i128)t*y<=(i128)lim) cand[nc++]=t*y; if(y%t==0) cand[nc++]=y/t;
    for(int k=0;k<nc;k++){ u64 x=cand[k]; if(x<1||x>lim||!C.F2.has(x)) continue; u64 r; bool f=false; char op=0; u64 a=0,b=0;
      for(char o:tops){ if(fwd(o,x,y,lim,r)&&r==t){op=o;a=x;b=y;f=true;break;} if(fwd(o,y,x,lim,r)&&r==t){op=o;a=y;b=x;f=true;break;} }
      if(!f) continue; C.dec2(x,out); C.dec2(y,out); out.push_back({op,a,b,t}); return true; }
  }
  // (b) B3 intersect F2
  vector<BE> B1,B2,B3; back(t,P,lim,B1);
  for(auto&b1:B1){ back(b1.x,P,lim,B2); for(auto&b2:B2){ back(b2.x,P,lim,B3); for(auto&b3:B3) if(C.F2.has(b3.x)){ C.dec2(b3.x,out); out.push_back(mk(b3,b2.x)); out.push_back(mk(b2,b1.x)); out.push_back(mk(b1,t)); return true; } } }
  return false; }
struct Puzzle{ string id; vector<u64> S,T; u64 lim; };
struct Solver{
  Puzzle pz; u64 val[NREG]; int tier[NREG]; long touch[NREG]; long clk=0;
  vector<array<u64,4>> prog; // op,a,b,dest as (opchar,slotA,slotB,dest)
  vector<char> pop; vector<int> pa,pb,pd;
  set<u64> R; set<u64> required; // remaining required targets
  set<u64> helper; Ctx C;
  void init(){ memset(val,0,sizeof val); for(int i=0;i<NREG;i++){tier[i]=-1;touch[i]=0;}
    for(size_t i=0;i<pz.S.size();i++){ val[i]=pz.S[i]; tier[i]=1; touch[i]=0; }
    for(u64 t:pz.T) R.insert(t); required=R; }
  void refreshP(){ vector<u64> P; for(int i=0;i<NREG;i++) if(val[i]) P.push_back(val[i]); sort(P.begin(),P.end()); P.erase(unique(P.begin(),P.end()),P.end()); C.P=P; C.lim=pz.lim; }
  void markDone(){ for(int i=0;i<NREG;i++) if(val[i]&&R.count(val[i])){ R.erase(val[i]); if(tier[i]<2) tier[i]=2; } }
  int slotOf(u64 v){ for(int i=0;i<NREG;i++) if(val[i]==v) return i; return -1; }
  void emit(const vector<Step>&steps){
    // dedupe steps and drop those whose result already in registers
    for(size_t k=0;k<steps.size();k++){ const Step&s=steps[k];
      if(slotOf(s.r)>=0) continue; // already there
      int sa=slotOf(s.a), sb=slotOf(s.b); if(sa<0||sb<0){ fprintf(stderr,"missing operand\n"); abort(); }
      // protected: slots holding values used by later steps
      set<u64> need; for(size_t j=k+1;j<steps.size();j++){ need.insert(steps[j].a); need.insert(steps[j].b); }
      int best=-1; long bs=LONG_MAX;
      for(int i=0;i<NREG;i++){
        if(val[i]&&need.count(val[i])) continue; // keep needed
        long sc = val[i]==0? -1000000000L : (long)tier[i]*1000000L + touch[i];
        if(i==sa||i==sb){ /* allowed to overwrite operand */ }
        if(sc<bs){bs=sc;best=i;}
      }
      prog.push_back({(u64)s.op,(u64)sa,(u64)sb,(u64)best});
      val[best]=s.r; tier[best]=0; touch[best]=++clk; if(R.count(s.r)){ R.erase(s.r); tier[best]=2; }
      touch[sa]=clk; touch[sb]=clk;
    }
  }
  bool run(){
    init(); markDone(); int guard=0;
    while(!R.empty()){
      if(++guard>400) return false;
      auto T0=chrono::steady_clock::now(); refreshP(); C.build(); auto T1=chrono::steady_clock::now();
      int bestc=99; u64 bt=0; vector<Step> bs;
      for(u64 t:R){ vector<Step> s; int c=search(C,t,4,s); if(c&&c<bestc){bestc=c;bt=t;bs=s;} }
      auto T2=chrono::steady_clock::now(); if(getenv("DBG")) fprintf(stderr,"it P=%zu F1=%zu R=%zu build=%.3f search=%.3f best=%d\n",C.P.size(),C.F1.size(),R.size(),chrono::duration<double>(T1-T0).count(),chrono::duration<double>(T2-T1).count(),bestc);
      if(bestc<99){ if(getenv("DBG")) fprintf(stderr,"  c%d t=%llu\n",bestc,bt); emit(bs); markDone(); continue; }
      { bool got=false; for(u64 t:R){ vector<Step> s5; if(search5(C,t,s5)){ if(getenv("DBG")) fprintf(stderr,"  c5 t=%llu steps=%zu\n",t,s5.size()); emit(s5); markDone(); got=true; break; } } if(got) continue; }
      // fallback: add the F1/F2 value closest to some remaining target to the pool
      u64 bestgap=~0ULL, bu=0; int bl=0;
      for(u64 t:R){
        auto consider=[&](u64 u,int lvl){ if(C.inP(u)) return; u64 g=u>t?u-t:t-u; if(g<bestgap){bestgap=g;bu=u;bl=lvl;} };
        for(auto&e:C.F1) consider(e.r,1);
        for(u64 i=0;i<C.F2.t.size();i++) if(C.F2.t[i]) consider(C.F2.t[i],2);
      }
      if(bestgap==~0ULL) return false;
      vector<Step> st; if(bl==1) st.push_back(C.st1(bu)); else C.dec2(bu,st);
      if(getenv("DBG")) fprintf(stderr,"  fallback u=%llu gap=%llu lvl=%d\n",bu,bestgap,bl); emit(st); markDone();
    }
    return true;
  }
};
// helper targets are also in R; they are ok to be built but not required. They remain required in loop; fine.
static vector<u64> parseArr(const string&s){ vector<u64> v; u64 cur=0; bool in=false; for(char ch:s){ if(isdigit(ch)){cur=cur*10+(ch-'0');in=true;} else if(in){v.push_back(cur);cur=0;in=false;} } if(in) v.push_back(cur); return v; }
static vector<string> splitCSV(const string&l){ vector<string> r; string cur; bool q=false; for(char ch:l){ if(ch=='"') q=!q; else if(ch==','&&!q){r.push_back(cur);cur.clear();} else cur+=ch; } r.push_back(cur); return r; }
#ifndef NOMAIN
int main(int argc,char**argv){
  string path=argv[1]; string outp=argv[2]; int lo=argc>3?atoi(argv[3]):0, hi=argc>4?atoi(argv[4]):1000000; int nth=argc>5?atoi(argv[5]):4;
  ifstream f(path); string line; getline(f,line); vector<Puzzle> ps;
  while(getline(f,line)){ auto c=splitCSV(line); Puzzle p; p.id=c[0]; p.S=parseArr(c[1]); p.T=parseArr(c[2]); p.lim=stoull(c[3]); ps.push_back(p); }
  hi=min<int>(hi,ps.size()); vector<string> res(ps.size()); vector<int> len(ps.size(),-1); atomic<int> nxt(lo);
  auto work=[&](){ Solver* s=new Solver(); s->C.F2.init(22); delete s; 
    while(true){ int i=nxt++; if(i>=hi) break; Solver S; S.pz=ps[i]; S.C.F2.init(22);
      bool ok=S.run(); string o="[";
      for(size_t k=0;k<S.prog.size();k++){ if(k) o+=","; o+="[\""; o+=(char)S.prog[k][0]; o+="\","+to_string(S.prog[k][1])+","+to_string(S.prog[k][2])+","+to_string(S.prog[k][3])+"]"; } o+="]";
      res[i]=ps[i].id+",\""+[&]{string r;for(char ch:o){ if(ch=='"') r+="\"\""; else r+=ch;} return r;}()+"\""; len[i]=ok?(int)S.prog.size():-1;
      fprintf(stderr,"%s nt=%zu len=%d ok=%d\n",ps[i].id.c_str(),ps[i].T.size(),(int)S.prog.size(),(int)ok); }
  };
  vector<thread> th; for(int i=0;i<nth;i++) th.emplace_back(work); for(auto&t:th) t.join();
  ofstream o(outp); o<<"id,program\n"; long tot=0; for(int i=lo;i<hi;i++){ o<<res[i]<<"\n"; tot+=max(0,len[i]); } fprintf(stderr,"TOTAL %ld\n",tot);
}
#endif
