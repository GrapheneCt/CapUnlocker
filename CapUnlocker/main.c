/*
 * Copyright (c) 2020,2026 Graphene
 */

#include <kernel.h>
#include <taihen.h>

#define CAPUNLOCKER_DEVICE 0xFF547FBA // First 4 bytes of SHA1(CAPUNLOCKER)
#define CAPUNLOCKER_VERSION 1

#define BUDGET_ID_CURRENT 0

static tai_hook_ref_t s_hookRef[6];

// This is needed due to the way BudgetIDtoBudgetObj() function in SceProcessmgr is designed
static int sceKernelGrowBudget_patched(SceUID budgetId, int index, SceSize size)
{
	int ret = TAI_NEXT(sceKernelGrowBudget_patched, s_hookRef[0], budgetId, index, size);
	if (ret == SCE_KERNEL_ERROR_DIFFERENT_UID_CLASS)
	{
		ret = TAI_NEXT(sceKernelGrowBudget_patched, s_hookRef[0], BUDGET_ID_CURRENT, index, size);
	}

	return ret;
}

// Can safely always return 1, SceAppMgr only uses it only for budget management
static int sceSblACMgrIsWebCoreOrWebKitProcess_patched(SceUID pid)
{
	return 1;
}

static int isAllowedToMount_patched(int a1)
{
	return 1;
}

static int isIllegalAffinity_patched(int a1, int a2, int a3)
{
	return 0;
}

// We can just return 0 since it is only used in VM cap check functions
static int strcmp_patched(const char *str1, const char *str2)
{
	return 0;
}

// GPS's chooseDevice, used as version getter
static int chooseDevice_patched(unsigned int device)
{
	if (device == CAPUNLOCKER_DEVICE)
	{
		return CAPUNLOCKER_VERSION;
	}
	return TAI_NEXT(chooseDevice_patched, s_hookRef[5], device);
}

int module_start(SceSize args, const void * argp)
{
	tai_module_info_t info;
	info.size = sizeof(tai_module_info_t);
	info.modid = SCE_UID_INVALID_UID;
	taiGetModuleInfoForKernel(KERNEL_PID, "SceAppMgr", &info);

	// DMR part 1
	switch (info.module_nid)
	{
	case 0x94CEFE4B: // 3.55
	case 0xDFBC288C: // 3.57
	case 0xDBB29DB7: // 3.60
		taiHookFunctionImportForKernel(KERNEL_PID, &s_hookRef[0], "SceAppMgr", 0x7A69DE86, 0x029378AC, sceKernelGrowBudget_patched);
	case 0x1C9879D6: // 3.65
		taiHookFunctionImportForKernel(KERNEL_PID, &s_hookRef[0], "SceAppMgr", 0xEB1F8EF7, 0x48DD3348, sceKernelGrowBudget_patched);
		break;
	default:
		return SCE_KERNEL_START_NO_RESIDENT;
	}

	// DMR part 2: Allow apps with any budget type (by default only mini budget apps are allowed)
	taiInjectDataForKernel(KERNEL_PID, info.modid, 0, 0xF774, "\x17\xE0", 2);
	taiHookFunctionImportForKernel(KERNEL_PID, &s_hookRef[1], "SceAppMgr", 0x9AD8E213, 0x0139FC20, sceSblACMgrIsWebCoreOrWebKitProcess_patched);

	// Allow mounting nongame partitions
	taiHookFunctionOffsetForKernel(KERNEL_PID, &s_hookRef[2], info.modid, 0, 0x15d54, 1, isAllowedToMount_patched);

	info.modid = SCE_UID_INVALID_UID;
	taiGetModuleInfoForKernel(KERNEL_PID, "SceKernelThreadMgr", &info);

	// Allow 4th core for all apps
	taiHookFunctionOffsetForKernel(KERNEL_PID, &s_hookRef[3], info.modid, 0, 0x114C, 1, isIllegalAffinity_patched);

	// Allow VM functions
	taiHookFunctionImportForKernel(KERNEL_PID, &s_hookRef[4], "SceKernelThreadMgr", TAI_ANY_LIBRARY, 0x0B33BC43, strcmp_patched);

	//Fixing Henkaku sins...
	int swVer = sceKernelSysrootGetSystemSwVersion();
	if (swVer > 0x03610000)
	{
		taiInjectDataForKernel(KERNEL_PID, info.modid, 0, 0x628A, "\x0D\xE0", 2);
	}
	else
	{
		taiInjectDataForKernel(KERNEL_PID, info.modid, 0, 0x6222, "\x0D\xE0", 2);
	}

	// Version getter hook
	info.modid = SCE_UID_INVALID_UID;
	taiGetModuleInfoForKernel(KERNEL_PID, "SceGps", &info);
	taiHookFunctionOffsetForKernel(KERNEL_PID, &s_hookRef[5], info.modid, 0, 0x3110, 1, chooseDevice_patched);

	info.modid = SCE_UID_INVALID_UID;
	taiGetModuleInfoForKernel(KERNEL_PID, "SceGpuEs4", &info);

	// Sync object limit
	taiInjectDataForKernel(KERNEL_PID, info.modid, 0, 0x184A, "\x00\x22", 2);

	// RT limit
	taiInjectDataForKernel(KERNEL_PID, info.modid, 0, 0x36C, "\x0A\xE0", 2);

	return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void * argp)
{
	return SCE_KERNEL_STOP_SUCCESS;
}
