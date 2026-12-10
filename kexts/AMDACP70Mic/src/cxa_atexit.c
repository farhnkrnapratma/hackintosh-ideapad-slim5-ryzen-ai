// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// Upstream LLVM lowers C++ static destructors on Mach-O to __cxa_atexit
// calls, while Apple's clang puts them in __mod_term_func for kexts. The
// kernel exports no __cxa_atexit, so the kext brings its own: destructors are
// recorded here and run in reverse order when the kext stops (via _antimain,
// which c_stop.c calls).
#include <mach/mach_types.h>

#define MAX_DTORS 16

static struct {
	void (*fn)(void *);
	void *arg;
} dtors[MAX_DTORS];
static unsigned int ndtors;

int __cxa_atexit(void (*fn)(void *), void *arg, void *dso);
int __cxa_atexit(void (*fn)(void *), void *arg, void *dso)
{
	(void)dso;
	if (ndtors >= MAX_DTORS)
		return -1;
	dtors[ndtors].fn = fn;
	dtors[ndtors].arg = arg;
	ndtors++;
	return 0;
}

kern_return_t kext_run_dtors(kmod_info_t *ki, void *data);
kern_return_t kext_run_dtors(kmod_info_t *ki, void *data)
{
	(void)ki;
	(void)data;
	while (ndtors > 0) {
		ndtors--;
		dtors[ndtors].fn(dtors[ndtors].arg);
	}
	return KERN_SUCCESS;
}
