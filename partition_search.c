#include "stdio.h"
#include "string.h"

#include "partition.h"

#define PARTITION_MAGIC             0XAABCDEFA
#define PARTITION_V2_MAGIC          0XDD1C2BFA
#define PARTITION_V4_MAGIC          0XFF3E4D1C
#define V4_TABLE_SIZE               (3072)

extern int char2int(unsigned char *data);
extern int table_read(struct partition_table *tbl, unsigned char *data);
extern int table_v2_read(struct partition_table *tbl, unsigned char *data);
extern int table_v4_read(struct partition_table *tbl, unsigned char *data);

int partition_search_table(unsigned char *data, struct partition_table *tbl)
{
	static int nofound = 1;
	uint8_t  buf[V4_TABLE_SIZE] = {0,};
	struct partition_table tmp_table;
	uint32_t magic;
	unsigned int p = (unsigned int)data;
	unsigned int end = p + FLASH_TABLE_SEARCH_MAX;

	do {
		memcpy(buf, (void *)p, 4);

		magic = char2int(buf);
		if (magic == PARTITION_MAGIC) {
			memcpy(buf, (void *)p, V4_TABLE_SIZE);
			if (table_read(&tmp_table, buf) == 0) {
				memcpy(tbl, &tmp_table, sizeof(struct partition_table));
				nofound = 0;
				tbl->table_version = 1;
				break;
			}
		}
		else if (magic == PARTITION_V2_MAGIC) {
			memcpy(buf, (void *)p, V4_TABLE_SIZE);
			if (table_v2_read(&tmp_table, buf) == 0) {
				memcpy(tbl, &tmp_table, sizeof(struct partition_table));
				nofound = 0;
				tbl->table_version = 2;
				break;
			}
		}
		else if (magic == PARTITION_V4_MAGIC) {
			memcpy(buf, (void *)p, V4_TABLE_SIZE);
			if (table_v4_read(&tmp_table, buf) == 0) {
				memcpy(tbl, &tmp_table, sizeof(struct partition_table));
				nofound = 0;
				tbl->table_version = 4;
				break;
			}
		}

		p++;
	} while (p < end);

	return nofound;
}
