#include <zephyr/posix/sys/time.h>
#include <time.h>
#include <zephyr/kernel.h>
#include <zephyr/sys_clock.h>

#include "osal.h"

int osal_usleep(uint32 usec)
{
	k_usleep(usec);

	return 0;
}

void osal_get_monotonic_time(ec_timet *ts)
{
	clock_gettime(CLOCK_MONOTONIC, ts);
}


ec_timet osal_current_time(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_REALTIME, &ts);
	return ts;
}

void osal_time_diff(ec_timet *start, ec_timet *end, ec_timet *diff)
{
	osal_timespecsub(end, start, diff);
}

void osal_timer_start(osal_timert *self, uint32 timeout_usec)
{
	struct timespec start_time;
	struct timespec timeout;

	osal_get_monotonic_time(&start_time);
	osal_timespec_from_usec(timeout_usec, &timeout);
	osal_timespecadd(&start_time, &timeout, &self->stop_time);
}

boolean osal_timer_is_expired(osal_timert *self)
{
	struct timespec current_time;
	int is_not_yet_expired;

	osal_get_monotonic_time(&current_time);
	is_not_yet_expired = osal_timespeccmp(&current_time, &self->stop_time, <);

	return is_not_yet_expired == FALSE;
}

void *osal_malloc(size_t size)
{
   return malloc(size);
}

void osal_free(void *ptr)
{
   free(ptr);
}

void *osal_mutex_create(void)
{
	pthread_mutexattr_t mutexattr;
	osal_mutext *mutex;
	mutex = (osal_mutext *)osal_malloc(sizeof(osal_mutext));
	if (mutex)
	{
		pthread_mutexattr_init(&mutexattr);
		pthread_mutexattr_setprotocol(&mutexattr, PTHREAD_PRIO_INHERIT);
		pthread_mutex_init(mutex, &mutexattr);
	}
	return (void *)mutex;
}

void osal_mutex_destroy(void *mutex)
{
	pthread_mutex_destroy((osal_mutext *)mutex);
	osal_free(mutex);
}

void osal_mutex_lock(void *mutex)
{
	pthread_mutex_lock((osal_mutext *)mutex);
}

void osal_mutex_unlock(void *mutex)
{
	pthread_mutex_unlock((osal_mutext *)mutex);
}
