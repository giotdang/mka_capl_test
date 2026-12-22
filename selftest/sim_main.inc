// Virtual clock, link and glue to the wpa_supplicant KaY.
extern "C" { void dut_init(const unsigned char*mac,const unsigned char*cak,int,const unsigned char*ckn,int,int prio,int cs);
 void dut_rx(const unsigned char*,int); int64_t dut_next(); void dut_fire(); void dut_link(int); int dut_bug; int64_t sim_now(){return g_now;} }
int64_t g_now=1000000000LL; static MsTimer* armed=nullptr; static int linkUp=1;
struct Fr{int64_t t;std::vector<uint8_t>b;int dir;}; static std::vector<Fr> q;
static int nPass,nFail,nInc,nSkip,verbose; static bool tcFail,tcInc; static std::string failed;
extern "C" void dut_tx(const unsigned char*p,int n){ if(!linkUp)return; std::vector<uint8_t>b(p,p+n); while(b.size()<60)b.push_back(0); q.push_back({g_now+300000,b,0}); }
static qword mac2q(const uint8_t*m){qword v=0;memcpy(&v,m,6);return v;}
void setTimer(MsTimer&t,capl_long ms){t.at=g_now+(int64_t)ms*1000000;armed=&t;} void cancelTimer(MsTimer&t){t.at=-1;}
void output(ethernetPacket&p){ std::vector<uint8_t>b(14); memcpy(&b[0],&p.destination,6);memcpy(&b[6],&p.source,6);b[12]=p.type>>8;b[13]=p.type;b.insert(b.end(),p.d,p.d+p.Length);
  q.push_back({g_now+1000,b,1}); if(linkUp)q.push_back({g_now+300000,b,2}); }
qword ethGetMacAddressAsNumber(const char*s){unsigned m[6];uint8_t b[6]; if(sscanf(s,"%x:%x:%x:%x:%x:%x",m,m+1,m+2,m+3,m+4,m+5)!=6)return 0;for(int i=0;i<6;i++)b[i]=m[i];return mac2q(b);}
capl_long ethGetMacAddressAsString(qword v,char*o,dword n){uint8_t b[8];memcpy(b,&v,8);snprintf(o,n,"%02X:%02X:%02X:%02X:%02X:%02X",b[0],b[1],b[2],b[3],b[4],b[5]);return 0;}
capl_long ethSetLinkStatus(capl_long,capl_long s){linkUp=s;dut_link(s);return 0;}
static void pcap(const std::vector<uint8_t>&b){ static FILE*f=nullptr; if(!getenv("PCAP"))return; if(!f){f=fopen(getenv("PCAP"),"wb");uint32_t h[6]={0xa1b2c3d4,0x00040002,0,0,65535,1};fwrite(h,4,6,f);} uint32_t r[4]={(uint32_t)(g_now/1000000000),(uint32_t)(g_now/1000%1000000),(uint32_t)b.size(),(uint32_t)b.size()};fwrite(r,4,4,f);fwrite(b.data(),1,b.size(),f);fflush(f);}
static void deliver(Fr f){ if(f.dir!=1)pcap(f.b); if(f.dir==2){dut_rx(f.b.data(),f.b.size());return;} ethernetPacket p;p.source=mac2q(&f.b[6]);p.destination=mac2q(&f.b[0]);p.type=f.b[12]*256+f.b[13];p.Length=f.b.size()-14;p.msgChannel=1;p.dir=f.dir;p.time_ns=g_now;memcpy(p.d,&f.b[14],p.Length);on_ethernetPacket(p);}
capl_long TestWaitForTimeoutSilent(int64_t ms){ if(ms<=0){fprintf(stderr,"RUNTIME ERROR: wait(0) hangs in CANoe\n");exit(3);} int64_t end=g_now+ms*1000000;
  for(;;){ int64_t t=end;int k=0;size_t qi=0; if(armed&&armed->at>=0&&armed->at<t){t=armed->at;k=1;} int64_t d=dut_next(); if(d>=0&&d<t){t=d;k=2;}
    for(size_t i=0;i<q.size();i++)if(q[i].t<t){t=q[i].t;k=3;qi=i;}
    if(t>g_now)g_now=t; if(!k)return 0; if(k==1){armed->at=-1;on_timer_tTesterHello();} else if(k==2)dut_fire(); else{Fr f=q[qi];q.erase(q.begin()+qi);deliver(f);} } }
TestCaseScope::TestCaseScope(const char*s):n(s){tcFail=tcInc=false; if(verbose)printf("== %s (t=%.1fs)\n",s,g_now/1e9);}
TestCaseScope::~TestCaseScope(){ if(tcFail){nFail++;failed+=" "+n.substr(7,4);}else if(tcInc)nInc++;else nPass++; }
#define ST(N,TAG,ACT) void N(const char*i,const char*f,...){ACT; if(verbose||TAG[0]=='F'&&verbose>=0){va_list a;va_start(a,f);printf("   %-5s %-12s ",TAG,i);vprintf(f,a);puts("");va_end(a);}}
ST(TestStep,"info",) ST(TestStepPass,"pass",) ST(TestStepFail,"FAIL",tcFail=true) ST(TestStepWarning,"WARN",) ST(TestStepInconclusive,"INC",tcInc=true)
void TestCaseTitle(const char*,const char*t){ if(strpbrk(t,"()")){puts("title has parenthesis");exit(3);} }
void TestCaseSkipped(const char*i,const char*t){nSkip++; if(verbose)printf("== %s skipped: %s\n",i,t);} void TestSetVerdictModule(int){nFail++;}
void write(const char*f,...){va_list a;va_start(a,f);vprintf(f,a);puts("");va_end(a);}
static int env(const char*n,int d){const char*e=getenv(n);return e?atoi(e):d;}
int main(){ verbose=env("V",0); dut_bug=env("BUG",0);
  // sample keys for the simulation only, not keys of a real device
  strcpy(cfgCakHex,getenv("CAK")?getenv("CAK"):"135bd758b0ee5c11c55ff6ab19fdb199"); strcpy(cfgCknHex,getenv("CKN")?getenv("CKN"):"96437a93ccf10d9dfe347846cce52c7d");
  MkaInitKeys(); static const uint8_t mac[6]={2,0,0,0,0x10,0};
  cfgMkaVersion=env("MKAVER",1); cfgCsXpn128=cfgCsXpn256=env("XPN",0); cfgDelayProtect=env("DP",0); int cs=env("CS",0); if(cs){cfgCsGcm128=env("BOTH",0);cfgCsGcm256=1;}
  dut_init(mac,gCak,gCakLen,gCkn,gCknLen,env("PRIO",16),cs); TestWaitForTimeoutSilent(3000);
  MainTest(); printf("BUG=%d pass=%d fail=%d inconclusive=%d skipped=%d simulated=%.0fs failed:%s\n",dut_bug,nPass,nFail,nInc,nSkip,g_now/1e9,failed.c_str()); return nFail!=0; }
