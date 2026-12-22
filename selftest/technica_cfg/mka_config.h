// Compile-time configuration for the simulation of MKAdaemon.
#ifndef MKA_CONFIG_H_
#define MKA_CONFIG_H_
#include "mka_private.h"
#define MKA_CRITICAL_ENTER() (void)1
#define MKA_CRITICAL_LEAVE() (void)1
#define MKA_RUNNING_OS MKA_OS_LINUX
#define MKA_NUM_BUSES 1U
extern void sim_assert(void); extern void sim_print(char const*,unsigned long);
#define MKA_CFG_ASSERT_ACTION() sim_assert()
#define MKA_CFG_LOG_TO_BUFFER 0U
#define MKA_CFG_LOG_ACTION(t,l) sim_print(t,l)
#define MKA_CFG_EVENT_ACTION(b,e) (void)1
#define MKA_CFG_LOGGING_LEVEL MKA_LOGLEVEL_DEBUG
#define MKA_CFG_VERBOSITY 3U
#define MKA_LOG_FORMAT_STACK MKA_OFF
#define MKA_LOG_MAXLENGTH 256U
#define MKA_MAX_RAMPUP_ELEMS 100U
#define MKA_KS_HISTORY_SIZE 4U
#define MKA_GENERATE_RANDOM_SAK MKA_OFF
#define MKA_TRANSMIT_ON_PEER_LEARNT MKA_OFF
#endif
