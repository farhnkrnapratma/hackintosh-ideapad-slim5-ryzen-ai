// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT OR Apache-2.0
// What Xcode normally generates for a kext target. The _start/_stop glue
// (_start/_stop) comes from MacKernelSDK's Library/kmod sources.
#include <mach/mach_types.h>

extern kern_return_t _start(kmod_info_t *ki, void *data);
extern kern_return_t _stop(kmod_info_t *ki, void *data);

__attribute__((visibility("default")))
KMOD_EXPLICIT_DECL(KEXT_BUNDLE_ID, KEXT_VERSION, _start, _stop)

__private_extern__ kmod_start_func_t *_realmain = 0;
extern kern_return_t kext_run_dtors(kmod_info_t *ki, void *data);
__private_extern__ kmod_stop_func_t *_antimain = kext_run_dtors;
__private_extern__ int _kext_apple_cc = __APPLE_CC__;
