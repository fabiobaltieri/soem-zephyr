struct fieldbus {
	ecx_contextt context;
	bool started;
	struct k_mutex  lock;
	uint8 group;
	int roundtrip_time;
	uint8 map[4096];
};

void fieldbus_initialize(struct fieldbus *fb);
int fieldbus_roundtrip(struct fieldbus *fb);
bool fieldbus_start(struct fieldbus *fb, uint8_t *map);
void fieldbus_stop(struct fieldbus *fb);
