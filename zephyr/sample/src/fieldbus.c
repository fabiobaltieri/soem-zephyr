#include <zephyr/kernel.h>

#include "soem/soem.h"
#include "fieldbus.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(fieldbus);

void fieldbus_initialize(struct fieldbus *fb)
{
	memset(fb, 0, sizeof(*fb));

	fb->group = 0;
	fb->roundtrip_time = 0;
}

int fieldbus_roundtrip(struct fieldbus *fb)
{
	ecx_contextt *context;
	ec_timet start, end, diff;
	int wkc;

	context = &fb->context;

	start = osal_current_time();

	k_mutex_lock(&fb->lock, K_FOREVER);
	ecx_send_processdata(context);
	wkc = ecx_receive_processdata(context, EC_TIMEOUTRET);
	k_mutex_unlock(&fb->lock);

	end = osal_current_time();
	osal_time_diff(&start, &end, &diff);
	fb->roundtrip_time = (int)(diff.tv_sec * 1000000 + diff.tv_nsec / 1000);

	return wkc;
}

bool fieldbus_start(struct fieldbus *fb, uint8_t *map)
{
	int ret;
	ecx_contextt *ctx;
	ec_groupt *grp;
	ec_slavet *slave;
	int i;

	ctx = &fb->context;
	grp = &ctx->grouplist[0];

	ret = ecx_init(ctx, "");
	LOG_INF("ecx_init: %d", ret);

	ret = ecx_config_init(ctx);
	LOG_INF("ecx_config_init: %d", ret);

	LOG_INF("%d slaves found", ctx->slavecount);

	ecx_config_map_group(ctx, map, 0);
	LOG_INF("ecx_config_map_group: %dO+%dI bytes from %d segments",
	       grp->Obytes, grp->Ibytes, grp->nsegments);

	for (i = 0; i < ctx->slavecount; i++) {
		LOG_INF("%d: %s in: %d out: %d", i,
			ctx->slavelist[i+1].name,
			ctx->slavelist[i+1].Ibytes,
			ctx->slavelist[i+1].Obytes);
	}

	LOG_INF("ecx_configdc");
	ecx_configdc(ctx);

	LOG_INF("ecx_statecheck");
	ecx_statecheck(ctx, 0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE * 4);

	LOG_INF("fieldbus_roundtrip");
	fieldbus_roundtrip(fb);

	LOG_INF("setting operational state...");
	/* Act on slave 0 (a virtual slave used for broadcasting) */
	slave = &ctx->slavelist[0];
	slave->state = EC_STATE_OPERATIONAL;
	ecx_writestate(ctx, 0);
	/* Poll the result ten times before giving up */
	for (i = 0; i < 10; ++i) {
		fieldbus_roundtrip(fb);
		ecx_statecheck(ctx, 0, EC_STATE_OPERATIONAL, EC_TIMEOUTSTATE / 10);
		if (slave->state == EC_STATE_OPERATIONAL) {
			LOG_INF("all slaves are now operational");
			return true;
		}
		LOG_INF(".");
	}
	LOG_WRN("Set OP failed.");

	return false;
}

void fieldbus_stop(struct fieldbus *fb)
{
	ecx_contextt *ctx;
	ec_slavet *slave;

	ctx = &fb->context;
	slave = &ctx->slavelist[0];

	LOG_INF("ecx_writestate EC_STATE_INIT");
	slave->state = EC_STATE_INIT;
	ecx_writestate(ctx, 0);

	LOG_INF("close");
	ecx_close(ctx);
}
