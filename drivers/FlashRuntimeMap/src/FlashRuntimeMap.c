// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// FlashRuntimeMap.efi - UEFI boot service driver loaded by OpenCore.
//
// Wraps gBS->GetMemoryMap. OpenCore installs its own GetMemoryMap override
// (which applies DevirtualiseMmio for Apple's boot.efi) before it loads the
// drivers from config.plist, so this hook sits outside OpenCore's: it sees the
// map after the 2 GiB MMIO window has been devirtualised and gives the RUNTIME
// attribute back to the top 32 MiB only (SPI flash + FCH registers), which the
// firmware's variable services need after ExitBootServices.
//
// No EDK2 needed: the few UEFI types used here are declared below.

#include "split.h"

#define KEEP_BASE 0xFE000000ULL
#define KEEP_END 0x100000000ULL

typedef uint64_t efi_status;
#define EFI_SUCCESS 0
#define EFI_BUFFER_TOO_SMALL 0x8000000000000005ULL
#define EFIAPI __attribute__((ms_abi))

typedef struct {
	uint64_t signature;
	uint32_t revision;
	uint32_t header_size;
	uint32_t crc32;
	uint32_t reserved;
} efi_table_header;

typedef efi_status(EFIAPI *get_memory_map_fn)(uint64_t *size, void *map, uint64_t *key,
					       uint64_t *desc_size, uint32_t *desc_version);

typedef struct {
	efi_table_header hdr;
	void *raise_tpl, *restore_tpl;
	void *allocate_pages, *free_pages;
	get_memory_map_fn get_memory_map;
	void *allocate_pool, *free_pool;
	void *create_event, *set_timer, *wait_for_event, *signal_event, *close_event, *check_event;
	void *install_protocol, *reinstall_protocol, *uninstall_protocol, *handle_protocol, *reserved;
	void *register_protocol_notify, *locate_handle, *locate_device_path, *install_config_table;
	void *load_image, *start_image, *exit, *unload_image, *exit_boot_services;
	void *get_next_monotonic_count, *stall, *set_watchdog_timer;
	void *connect_controller, *disconnect_controller;
	void *open_protocol, *close_protocol, *open_protocol_information;
	void *protocols_per_handle, *locate_handle_buffer, *locate_protocol;
	void *install_multiple, *uninstall_multiple;
	efi_status(EFIAPI *calculate_crc32)(void *data, uint64_t size, uint32_t *crc);
	void *copy_mem, *set_mem, *create_event_ex;
} efi_boot_services;

typedef struct {
	void *reset;
	efi_status(EFIAPI *output_string)(void *self, const uint16_t *s);
} efi_text_output;

typedef struct {
	efi_table_header hdr;
	uint16_t *firmware_vendor;
	uint32_t firmware_revision;
	void *console_in_handle, *con_in, *console_out_handle;
	efi_text_output *con_out;
	void *standard_error_handle, *std_err;
	void *runtime_services;
	efi_boot_services *boot_services;
} efi_system_table;

static get_memory_map_fn original_get_memory_map;

static efi_status EFIAPI hooked_get_memory_map(uint64_t *size, void *map, uint64_t *key,
					       uint64_t *desc_size, uint32_t *desc_version)
{
	uint64_t cap = size ? *size : 0, needed = 0;
	efi_status status = original_get_memory_map(size, map, key, desc_size, desc_version);

	if (status == EFI_BUFFER_TOO_SMALL && size && desc_size && *desc_size) {
		*size += 2 * *desc_size; /* room for a possible split */
		return status;
	}
	if (status != EFI_SUCCESS || !map || !size || !desc_size || !*desc_size)
		return status;

	if (keep_runtime_window(map, size, *desc_size, cap, KEEP_BASE, KEEP_END, &needed) < 0) {
		*size = needed;
		return EFI_BUFFER_TOO_SMALL;
	}
	return EFI_SUCCESS;
}

efi_status EFIAPI efi_main(void *image, efi_system_table *st)
{
	efi_boot_services *bs = st->boot_services;
	static const uint16_t msg[] = u"FlashRuntimeMap: GetMemoryMap hooked\r\n";

	(void)image;
	original_get_memory_map = bs->get_memory_map;
	bs->get_memory_map = hooked_get_memory_map;
	bs->hdr.crc32 = 0;
	bs->calculate_crc32(bs, bs->hdr.header_size, &bs->hdr.crc32);
	if (st->con_out)
		st->con_out->output_string(st->con_out, msg);
	return EFI_SUCCESS;
}
