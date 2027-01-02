// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef REALTEK_BT_FIRMWARE_HPP
#define REALTEK_BT_FIRMWARE_HPP

#include <IOKit/IOService.h>
#include <IOKit/IOBufferMemoryDescriptor.h>
#include <IOKit/usb/IOUSBHostDevice.h>
#include <IOKit/usb/IOUSBHostInterface.h>
#include <IOKit/usb/IOUSBHostPipe.h>

/*
 * Uploads the patch firmware to a Realtek USB Bluetooth controller, then gets
 * out of the way. start() always fails on purpose: IOKit then offers the
 * device to the next driver in the same match category, which is the normal
 * USB/Bluetooth stack, and it sees a controller that is already patched.
 */
class RealtekBTFirmware : public IOService {
	OSDeclareDefaultStructors(RealtekBTFirmware)

public:
	bool start(IOService *provider) override;

private:
	struct LocalVersion {
		uint8_t hciVer;
		uint16_t hciRev;
		uint8_t lmpVer;
		uint16_t lmpSubver;
	};

	IOUSBHostDevice *device = nullptr;
	IOUSBHostInterface *interface = nullptr;
	IOUSBHostPipe *eventPipe = nullptr;
	IOBufferMemoryDescriptor *eventBuffer = nullptr;

	bool openDevice(IOUSBHostDevice *dev);
	void closeDevice();
	bool upload();

	IOReturn sendCommand(uint16_t opcode, const uint8_t *params, uint8_t plen);
	IOReturn waitCommandComplete(uint16_t opcode, uint8_t *ret, uint32_t retCap,
				     uint32_t *retLen, uint32_t timeoutMs);
	IOReturn command(uint16_t opcode, const uint8_t *params, uint8_t plen,
			 uint8_t *ret, uint32_t retCap, uint32_t *retLen,
			 uint32_t timeoutMs = 2000);

	bool readLocalVersion(LocalVersion *v);
};

#endif
