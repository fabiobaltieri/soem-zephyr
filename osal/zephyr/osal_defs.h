#ifndef _osal_defs_
#define _osal_defs_

#include <pthread.h>
#include <sys/time.h>

// define if debug printf is needed
//#define EC_DEBUG

#ifdef EC_DEBUG
#define EC_PRINT printk
#else
#define EC_PRINT(...) do {} while (0)
#endif

#ifndef OSAL_PACKED
#define OSAL_PACKED_BEGIN
#define OSAL_PACKED  __attribute__((__packed__))
#define OSAL_PACKED_END
#endif

#define ec_timet struct timespec

#define OSAL_THREAD_HANDLE pthread_t *
#define OSAL_THREAD_FUNC void
#define OSAL_THREAD_FUNC_RT void

#define osal_mutext pthread_mutex_t

#endif
