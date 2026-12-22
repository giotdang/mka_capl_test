// Minimal stand-in for the CANoe runtime with virtual time.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdarg>
#include <string>
#include <vector>
typedef uint8_t byte; typedef int32_t capl_long; typedef uint32_t dword; typedef uint16_t word;
typedef uint64_t qword; typedef int64_t int64;
typedef int16_t capl_int;            // CAPL int has 16 bits
#define strlen(x) ((capl_long)::strlen(x))
#define elcount(a) ((capl_long)(sizeof(a)/sizeof((a)[0])))
extern int64_t g_now;
struct MsTimer { int64_t at=-1; };
// Network-based Ethernet. The simulation has one port, it matches every name.
struct ethernetPort { int32_t isValid=1; bool operator!=(const ethernetPort&o)const{return isValid!=o.isValid;} };
inline ethernetPort lookupEthernetPort(const char*){return ethernetPort();}
struct ethernetPacket {
  ethernetPort hwPort;
  qword source=0,destination=0; word type=0,Length=0,msgChannel=0; uint8_t dir=0; int64_t time_ns=0;
  uint8_t d[2000]={0};
  uint8_t& byte(int i){ if(i<0||i>=Length){fprintf(stderr,"RUNTIME ERROR: packet index %d of %d\n",i,Length);exit(3);} return d[i]; }
  word SetData(int o,uint8_t*s,int n){ memcpy(d+o,s,n); if(o+n>Length)Length=o+n; return n; }
};
enum { RX=0, TX=1 };
void output(ethernetPacket&);
void setTimer(MsTimer&,capl_long); void cancelTimer(MsTimer&);
inline int64_t timeNowInt64(){return g_now;}
inline dword random(dword n){ static uint32_t s=getenv("SEED")?atoi(getenv("SEED")):1; s=s*1664525u+1013904223u; return (s>>8)%n; }
qword ethGetMacAddressAsNumber(const char*); capl_long ethGetMacAddressAsString(qword,char*,dword);
capl_long ethSetLinkStatus(capl_long,capl_long);
inline capl_long ethSetLinkStatus(ethernetPort,capl_long s){return ethSetLinkStatus(1,s);}
capl_long TestWaitForTimeoutSilent(int64_t);
struct TestCaseScope{ std::string n; TestCaseScope(const char*); ~TestCaseScope(); };
#define P __attribute__((format(printf,2,3)))
void TestStep(const char*,const char*,...) P; void TestStepPass(const char*,const char*,...) P;
void TestStepFail(const char*,const char*,...) P; void TestStepWarning(const char*,const char*,...) P;
void TestStepInconclusive(const char*,const char*,...) P;
#undef P
void TestCaseTitle(const char*,const char*); inline void TestCaseDescription(const char*){}
inline void TestModuleTitle(const char*){} inline void TestModuleDescription(const char*){}
inline void TestGroupBegin(const char*,const char*){} inline void TestGroupEnd(){}
void TestCaseSkipped(const char*,const char*); void TestSetVerdictModule(int);
void write(const char*,...);
