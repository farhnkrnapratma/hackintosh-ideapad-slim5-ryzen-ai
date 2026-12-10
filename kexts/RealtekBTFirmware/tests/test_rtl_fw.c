// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Host test for rtl_fw.c. Runs the parser against the real firmware file and
// compares the result with what Linux btrtl reported on this laptop:
//   rom_version=1, key id 0, cfg_sz 6, total sz 71307

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/rtl_fw.h"

static unsigned char *slurp(const char *path, size_t *len)
{
	FILE *f = fopen(path, "rb");
	unsigned char *buf;
	long n;

	if (!f)
		return NULL;
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	rewind(f);
	buf = malloc((size_t)n);
	if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) {
		fclose(f);
		return NULL;
	}
	fclose(f);
	*len = (size_t)n;
	return buf;
}

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); return 1; } else printf("ok   %s\n", #cond); } while (0)

int main(int argc, char **argv)
{
	const char *fw_path = argc > 1 ? argv[1] : "/lib/firmware/rtl_bt/rtl8922au_fw.bin";
	const char *cfg_path = argc > 2 ? argv[2] : "/lib/firmware/rtl_bt/rtl8922au_config.bin";
	size_t fw_len, cfg_len, patch_len, need, total;
	unsigned char *fw = slurp(fw_path, &fw_len), *cfg = slurp(cfg_path, &cfg_len), *patch;
	int pid, err;
	uint32_t n, i, last_len = 0;
	uint8_t state = 0, params[1 + RTL_FRAG_LEN], last_index = 0;

	CHECK(fw && cfg, "cannot read %s or %s", fw_path, cfg_path);
	CHECK(rtl_fw_project_id(fw, fw_len, &pid) == 0 && pid == 44, "project id %d", pid);

	err = rtl_fw_build_patch(fw, fw_len, RTL_ROM_LMP_8922A, 1, 0, NULL, 0, &need);
	CHECK(err == 0, "size pass: %s", rtl_fw_strerror(err));
	patch = malloc(need + cfg_len);
	err = rtl_fw_build_patch(fw, fw_len, RTL_ROM_LMP_8922A, 1, 0, patch, need, &patch_len);
	CHECK(err == 0 && patch_len == need, "copy pass: %s", rtl_fw_strerror(err));
	memcpy(patch + patch_len, cfg, cfg_len);
	total = patch_len + cfg_len;
	printf("     patch %zu bytes + config %zu bytes = %zu\n", patch_len, cfg_len, total);
	CHECK(cfg_len == 6, "cfg size %zu", cfg_len);
	CHECK(total == 71307, "total %zu, Linux uploaded 71307", total);

	CHECK(rtl_fw_build_patch(fw, fw_len, 0x8852, 1, 0, NULL, 0, &need) == RTL_FW_ERR_PROJECT, "wrong chip accepted");
	CHECK(rtl_fw_build_patch(fw, fw_len, RTL_ROM_LMP_8922A, 7, 0, NULL, 0, &need) == RTL_FW_ERR_NODATA, "bogus ROM version accepted");

	n = rtl_fw_frag_count(total);
	for (i = 0; i < n; i++) {
		uint32_t plen = rtl_fw_frag(patch, total, i, n, &state, params);
		if (i == n - 1) { last_len = plen; last_index = params[0]; }
	}
	printf("     %u fragments, last index 0x%02x, last param len %u\n", n, last_index, last_len);
	CHECK(n == 71307 / 252 + 1, "fragment count");
	CHECK(last_index & 0x80, "end flag on last fragment");
	CHECK(last_len == 71307 % 252 + 1, "last fragment length");
	printf("all tests passed\n");
	return 0;
}
