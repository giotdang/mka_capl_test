// wpa_supplicant KaY as device under test, virtual time, stubbed SecY.
#include "utils/includes.h"
#include "utils/common.h"
#include "utils/eloop.h"
#include "l2_packet/l2_packet.h"
#include "common/ieee802_1x_defs.h"
#include "pae/ieee802_1x_kay.h"
#include "pae/ieee802_1x_kay_i.h"
int64_t sim_now(void); void dut_tx(const u8*,int); extern int dut_bug;
time_t vtime(time_t*t){ return sim_now()/1000000000LL; }
struct T{int64_t at;eloop_timeout_handler h;void*a,*b;int used;}; static struct T tm_[64];
int eloop_register_timeout(unsigned s,unsigned us,eloop_timeout_handler h,void*a,void*b){for(int i=0;i<64;i++)if(!tm_[i].used){tm_[i]=(struct T){sim_now()+s*1000000000LL+us*1000LL,h,a,b,1};return 0;}abort();}
int eloop_cancel_timeout(eloop_timeout_handler h,void*a,void*b){int n=0;for(int i=0;i<64;i++)if(tm_[i].used&&tm_[i].h==h&&(a==ELOOP_ALL_CTX||tm_[i].a==a)&&(b==ELOOP_ALL_CTX||tm_[i].b==b)){tm_[i].used=0;n++;}return n;}
int eloop_is_timeout_registered(eloop_timeout_handler h,void*a,void*b){for(int i=0;i<64;i++)if(tm_[i].used&&tm_[i].h==h&&tm_[i].a==a)return 1;return 0;}
static int nx(void){int k=-1;for(int i=0;i<64;i++)if(tm_[i].used&&(k<0||tm_[i].at<tm_[k].at))k=i;return k;}
int64_t dut_next(void){int k=nx();return k<0?-1:tm_[k].at;} void dut_fire(void){int k=nx();tm_[k].used=0;tm_[k].h(tm_[k].a,tm_[k].b);}
static void(*rxcb)(void*,const u8*,const u8*,size_t);static void*rxctx;static int up=1;static u8 own[6];
struct l2_packet_data{int x;};static struct l2_packet_data L;
struct l2_packet_data*l2_packet_init(const char*i,const u8*o,unsigned short p,void(*cb)(void*,const u8*,const u8*,size_t),void*c,int h){rxcb=cb;rxctx=c;return &L;}
void l2_packet_deinit(struct l2_packet_data*l){rxcb=0;}
int l2_packet_send(struct l2_packet_data*l,const u8*d,u16 p,const u8*b,size_t n){u8 t[2000];memcpy(t,b,n);if(dut_bug==24)t[n-1]^=1;if(dut_bug==13)t[14]=1;dut_tx(t,n);return 0;}
void dut_rx(const u8*b,int n){ if(!up||!rxcb)return; if(dut_bug==22&&n>18+b[16]*256+b[17]&&n>60)return; if(dut_bug==20&&b[14]>3)return; if(dut_bug==25&&b[18]>3)return; if(dut_bug==17)for(int i=18;i+2<n;i+=2)if(b[i]==200&&!b[i+1]&&!b[i+2]&&b[i+3]==8)return; u8*c=malloc(n);memcpy(c,b,n);rxcb(rxctx,c+6,c,n);free(c);}
static int ok1(void*c,bool b){return 0;} static int cap(void*p,enum macsec_cap*c){*c=MACSEC_CAP_INTEG_AND_CONF_0_30_50;return 0;}
static int ini(void*c,struct macsec_init_params*p){return 0;} static int de(void*c){return 0;} static int rp(void*c,bool e,u32 w){return 0;} static int cs_(void*c,u64 x){return 0;}
static int rsa(void*c,struct receive_sa*s){return 0;} static int tsa(void*c,struct transmit_sa*s){return 0;} static int crsc(void*c,struct receive_sc*s,enum validate_frames v,enum confidentiality_offset o){return 0;}
static int drsc(void*c,struct receive_sc*s){return 0;} static int ctsc(void*c,struct transmit_sc*s,enum confidentiality_offset o){return 0;} static int dtsc(void*c,struct transmit_sc*s){return 0;}
static struct ieee802_1x_kay*K;static struct mka_key ck;static struct mka_key_name nm;static int pr,ci;
static void mk(void){ struct ieee802_1x_kay_ctx*x=calloc(1,sizeof*x);
 x->macsec_init=ini;x->macsec_deinit=de;x->macsec_get_capability=cap;x->enable_protect_frames=ok1;x->enable_encrypt=ok1;x->set_replay_protect=rp;x->set_current_cipher_suite=cs_;x->enable_controlled_port=ok1;
 x->get_receive_lowest_pn=x->set_receive_lowest_pn=x->create_receive_sa=x->delete_receive_sa=x->enable_receive_sa=x->disable_receive_sa=rsa;
 x->get_transmit_next_pn=x->set_transmit_next_pn=x->create_transmit_sa=x->delete_transmit_sa=x->enable_transmit_sa=x->disable_transmit_sa=tsa;
 x->create_receive_sc=crsc;x->delete_receive_sc=drsc;x->create_transmit_sc=ctsc;x->delete_transmit_sc=dtsc;
 K=ieee802_1x_kay_init(x,SHOULD_ENCRYPT,true,0,0,1,pr,ci,"sim",own); if(dut_bug==7)K->mka_hello_time=3000; ieee802_1x_kay_create_mka(K,&nm,&ck,0,PSK,false);}
void dut_init(const u8*m,const u8*cak,int cl,const u8*ckn,int nl,int prio,int cs){extern int wpa_debug_level;wpa_debug_level=getenv("DBG")?MSG_DEBUG:MSG_ERROR+1;memcpy(own,m,6);memcpy(ck.key,cak,cl);ck.len=cl;memcpy(nm.name,ckn,nl);nm.len=nl;pr=prio;ci=cs;mk();}
void dut_link(int s){up=s;if(!s){ieee802_1x_kay_deinit(K);K=0;}else mk();}
