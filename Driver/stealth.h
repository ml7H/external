#pragma once
#include <ntifs.h>
#include <ntddk.h>
#include <windef.h>

// Build-time seed - override in build script for unique binary/signature surface.
// Example: /DBUILD_SEED=0x7A3F1C2D
#ifndef BUILD_SEED
#define BUILD_SEED 0x5A17C0DEu
#endif

// Derive per-build tag/name fragments from seed so each build looks different.
#define _ST_CAT2(a,b) a##b
#define _ST_CAT(a,b) _ST_CAT2(a,b)
#define ST_TAG 'lOiE'  // pool tag (reversed chars, harmless)

#ifndef DEVICE_NAME_W
#define DEVICE_NAME_W L"\\Device\\{A1B2C3D4-7E8F-4A1B-9C2D-000000000001}"
#endif
#ifndef SYMLINK_NAME_W
#define SYMLINK_NAME_W L"\\??\\{A1B2C3D4-7E8F-4A1B-9C2D-000000000001}"
#endif

// Buffered IOCTLs. Method buffered only - no METHOD_NEITHER.
#define IOCTL_STEALTH_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x701, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define IOCTL_STEALTH_READ \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x702, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define IOCTL_STEALTH_WRITE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x703, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define IOCTL_STEALTH_QUERY_BASE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x704, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)

#define STEALTH_MAX_RW (0x1000u)

#pragma pack(push, 1)
typedef struct _ST_PING {
    UINT32 seed;
    UINT32 build;
} ST_PING, *PST_PING;

typedef struct _ST_READ {
    UINT32 pid;
    UINT32 size;
    UINT64 address;
    UINT64 out;      // user-mode buffer address
} ST_READ, *PST_READ;

typedef struct _ST_WRITE {
    UINT32 pid;
    UINT32 size;
    UINT64 address;
    UINT64 in;       // user-mode buffer address
} ST_WRITE, *PST_WRITE;

typedef struct _ST_QUERY_BASE {
    UINT32 pid;
    UINT32 reserved;
    UINT64 base;
} ST_QUERY_BASE, *PST_QUERY_BASE;
#pragma pack(pop)

typedef struct _DEVICE_EXT {
    ULONG active;
} DEVICE_EXT, *PDEVICE_EXT;

// Undocumented but stable export used by standard memory-copy path.
NTKERNELAPI NTSTATUS MmCopyVirtualMemory(
    IN PEPROCESS SourceProcess,
    IN PVOID SourceAddress,
    IN PEPROCESS TargetProcess,
    OUT PVOID TargetAddress,
    IN SIZE_T BufferSize,
    IN KPROCESSOR_MODE PreviousMode,
    OUT PSIZE_T ReturnSize
);

NTKERNELAPI PVOID PsGetProcessSectionBaseAddress(IN PEPROCESS Process);

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD DriverUnload;

_Dispatch_type_(IRP_MJ_CREATE) DRIVER_DISPATCH StealthCreateClose;
_Dispatch_type_(IRP_MJ_DEVICE_CONTROL) DRIVER_DISPATCH StealthDeviceControl;
