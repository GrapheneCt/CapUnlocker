#include <kernel.h>
#include <kernel/threadmgr_internal.h>
#include <kernel/threadmgr_mono.h>
#include <appmgr.h>
#include <apputil.h>
#include <stdio.h>

extern int _sceGpsSelectDevice(unsigned int device);
extern int sceAppUtilCacheMount();

#define CAPUNLOCKER_DEVICE 0xFF547FBA // First 4 bytes of SHA1(CAPUNLOCKER)

#define capUnlockerGetVersion() _sceGpsSelectDevice(CAPUNLOCKER_DEVICE)

SceInt32 sceKernelThreadEntry(SceSize argSize, void *pArgBlock)
{
	return 0;
}

int main()
{
	int ret = 0;
	ret = capUnlockerGetVersion();
	if (ret <= 0)
	{
		printf("capUnlockerGetVersion(): CapUnlocker not loaded, or very old version!\n");
		return 0;
	}

	printf("capUnlockerGetVersion(): CapUnlocker version: %d\n", ret);

	ret = sceAppMgrGrowMemory(125 * 1024 * 1024, 1);
	printf("sceAppMgrGrowMemory(125 * 1024 * 1024): 0x%08X\n", ret);

	SceAppUtilInitParam init;
	SceAppUtilBootParam boot;
	memset(&init, 0, sizeof(SceAppUtilInitParam));
	memset(&boot, 0, sizeof(SceAppUtilBootParam));
	sceAppUtilInit(&init, &boot);

	ret = sceAppUtilCacheMount();
	printf("sceAppUtilCacheMount(): 0x%08X\n", ret);

	ret = sceKernelCreateThread(
		"test",
		sceKernelThreadEntry,
		SCE_KERNEL_PROCESS_PRIORITY_USER_DEFAULT,
		SCE_KERNEL_THREAD_STACK_SIZE_DEFAULT,
		0,
		SCE_KERNEL_CPU_MASK_USER_3,
		NULL);
	printf("sceKernelCreateThread(special thread): 0x%08X\n", ret);

	printf("Test completed, app waiting\n");
	sceKernelDelayThread(0xFFFFFFFF);

	return 0;
}