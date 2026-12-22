// Technica MKAdaemon (GPL-2.0-or-later, not included here) as device under test,
// virtual time, stubbed PHY. Main function is polled every 10 ms.
#include <time.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "mka_private.h"
int64_t sim_now(void); void dut_tx(const uint8_t*,int); extern int dut_bug;
int sim_clock(int c,struct timespec*t){t->tv_sec=sim_now()/1000000000LL;t->tv_nsec=sim_now()%1000000000LL;return 0;}
void sim_assert(void){fprintf(stderr,"MKAdaemon assertion\n");exit(4);}
void sim_print(char const*s,unsigned long n){static int d=-1;if(d<0)d=getenv("DBG")!=0;if(d)printf("      [%.2f] %s",sim_now()/1e9,s);}
static uint8_t own[6],rxb[2000];static int rxn,up=1;static int64_t nextT;static t_MKA_config C;static t_MKA_key cak,kek,ick;static t_MKA_ckn ckn;
t_MKA_result MKA_l2_init(t_MKA_bus b,uint16_t p){return MKA_OK;} void MKA_l2_deinit(t_MKA_bus b){}
t_MKA_result MKA_l2_transmit(t_MKA_bus b,uint8_t const*p,uint32_t n){dut_tx(p,n);return MKA_OK;}
t_MKA_result MKA_l2_receive(t_MKA_bus b,uint8_t*p,uint32_t*n){if(!rxn)return MKA_NOT_OK;memcpy(p,rxb,rxn);*n=rxn;rxn=0;return MKA_OK;}
t_MKA_result MKA_l2_getLocalAddr(t_MKA_bus b,uint8_t*a){memcpy(a,own,6);return MKA_OK;}
static t_MKA_result usy(t_MKA_bus b,t_MKA_SECY_config const*c,t_MKA_sci const*s){return MKA_OK;}
static t_MKA_result sc(t_MKA_bus b,t_MKA_sci const*s){return MKA_OK;}
static t_MKA_result add(t_MKA_bus b,uint8_t an,t_MKA_pn n,t_MKA_ssci s,t_MKA_key const*k,t_MKA_key const*h,t_MKA_key const*sa,t_MKA_ki const*ki,bool a){return MKA_OK;}
static t_MKA_result upd(t_MKA_bus b,uint8_t an,t_MKA_pn n,bool a){return MKA_OK;}
static t_MKA_result del(t_MKA_bus b,uint8_t an){return MKA_OK;}
static t_MKA_result npn(t_MKA_bus b,uint8_t an,t_MKA_pn*n){*n=1;return MKA_OK;}
static t_MKA_result st(t_MKA_bus b,t_MKA_stats_transmit_secy*a,t_MKA_stats_receive_secy*c,t_MKA_stats_transmit_sc*d,t_MKA_stats_receive_sc*e){return MKA_OK;}
static t_MKA_result k1(t_MKA_bus b,t_MKA_key*const c,t_MKA_ckn*const n){*c=cak;*n=ckn;return MKA_OK;}
static t_MKA_result k2(t_MKA_bus b,t_MKA_key*const k){*k=kek;return MKA_OK;} static t_MKA_result k3(t_MKA_bus b,t_MKA_key*const k){*k=ick;return MKA_OK;}
static int env(const char*n,int d){const char*e=getenv(n);return e?atoi(e):d;}
int64_t dut_next(void){return nextT;} void dut_fire(void){nextT=sim_now()+10000000LL;MKA_MainFunction();}
void dut_rx(const uint8_t*b,int n){if(!up||n>512)return;memcpy(rxb,b,n);rxn=n;MKA_MainFunction();}
void dut_link(int s){up=s;MKA_SetPortEnabled(0,s);}
void dut_init(const uint8_t*m,const uint8_t*c,int cl,const uint8_t*n,int nl,int prio,int cs){
  static const uint64_t all[4]={MKA_CS_ID_GCM_AES_128,MKA_CS_ID_GCM_AES_256,MKA_CS_ID_GCM_AES_XPN_128,MKA_CS_ID_GCM_AES_XPN_256}; int i,k=0;
  memcpy(own,m,6);memcpy(cak.key,c,cl);cak.length=cl;memcpy(ckn.name,n,nl);ckn.length=nl;
  MKA_DeriveKEK(&cak,&ckn,cl,&kek);MKA_DeriveICK(MKA_ALGORITHM_AGILITY,&cak,&ckn,cl,&ick);
  C.global_config.hello_time=2000;C.global_config.bounded_hello_time=500;C.global_config.life_time=6000;C.global_config.sak_retire_time=3000;C.global_config.transmit_null_xpn=true;C.global_config.secy_polling_ms=100000; if(env("RAMP",0)){static const int R[5]={100,200,400,800,800};C.global_config.hello_rampup_number=5;for(i=0;i<5;i++)C.global_config.hello_rampup[i]=R[i];}
  t_MKA_bus_config*b=&C.bus_config[0];b->enable=true;b->port_capabilities.mka=b->port_capabilities.macsec=true;b->port_capabilities.announcements=env("ANN",0);b->port_name="sim";b->controlled_port_name="simc";
  b->kay.enable=true;b->kay.actor_priority=prio;b->kay.actor_role=MKA_ROLE_AUTO;b->kay.macsec_capable=MKA_MACSEC_INT_CONF_0;b->kay.macsec_desired=true;b->kay.replay_protect=true;b->kay.delay_protect=env("DP",0);b->kay.pcpt_activation=MKA_ACTIVATE_ALWAYS;
  b->logon_nid.unauth_allowed=MKA_UNAUTH_NEVER;b->logon_nid.unsecure_allowed=MKA_UNSECURE_NEVER;b->logon_process.logon=true;b->impl.conf_offset_preference=MKA_CONFIDENTIALITY_OFFSET_0;
  t_MKA_PhyDrv_config p={usy,sc,sc,add,upd,del,add,upd,del,npn,st};b->impl.phy_driver=p;b->impl.key_mng.RetrieveCAKCKN=k1;b->impl.key_mng.RetrieveKEK=k2;b->impl.key_mng.RetrieveICK=k3;
  b->impl.cipher_preference[k++]=all[cs];for(i=0;i<4;i++)if(i!=cs)b->impl.cipher_preference[k++]=all[i];
  MKA_Init(&C);MKA_SetPortEnabled(0,true);nextT=sim_now()+10000000LL;}
