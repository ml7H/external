#include "stealth.h"

static UNICODE_STRING g_DeviceName;
static UNICODE_STRING g_SymLink;
static PDEVICE_OBJECT g_Device = NULL;

static NTSTATUS StCopyRead(_In_ PST_READ req) {
    PEPROCESS proc = NULL;
    SIZE_T copied = 0;
    NTSTATUS st;

    if (!req) return STATUS_INVALID_PARAMETER;
    if (req->size == 0 || req->size > STEALTH_MAX_RW) return STATUS_INVALID_BUFFER_SIZE;
    if (!req->address || !req->out || !req->pid) return STATUS_INVALID_PARAMETER;

    st = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)req->pid, &proc);
    if (!NT_SUCCESS(st)) return st;

    __try {
        ProbeForWrite((PVOID)(ULONG_PTR)req->out, req->size, 1);
        st = MmCopyVirtualMemory(proc, (PVOID)(ULONG_PTR)req->address,
                                 PsGetCurrentProcess(), (PVOID)(ULONG_PTR)req->out,
                                 req->size, KernelMode, &copied);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        st = GetExceptionCode();
    }

    ObDereferenceObject(proc);
    if (NT_SUCCESS(st) && copied != req->size) return STATUS_PARTIAL_COPY;
    return st;
}

#ifdef ALLOW_WRITE
static NTSTATUS StCopyWrite(_In_ PST_WRITE req) {
    PEPROCESS proc = NULL;
    SIZE_T copied = 0;
    NTSTATUS st;

    if (!req) return STATUS_INVALID_PARAMETER;
    if (req->size == 0 || req->size > STEALTH_MAX_RW) return STATUS_INVALID_BUFFER_SIZE;
    if (!req->address || !req->in || !req->pid) return STATUS_INVALID_PARAMETER;

    st = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)req->pid, &proc);
    if (!NT_SUCCESS(st)) return st;

    __try {
        ProbeForRead((PVOID)(ULONG_PTR)req->in, req->size, 1);
        st = MmCopyVirtualMemory(PsGetCurrentProcess(), (PVOID)(ULONG_PTR)req->in,
                                 proc, (PVOID)(ULONG_PTR)req->address,
                                 req->size, KernelMode, &copied);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        st = GetExceptionCode();
    }

    ObDereferenceObject(proc);
    if (NT_SUCCESS(st) && copied != req->size) return STATUS_PARTIAL_COPY;
    return st;
}
#endif

static NTSTATUS StQueryBase(_Inout_ PST_QUERY_BASE req) {
    PEPROCESS proc = NULL;
    NTSTATUS st;
    if (!req || !req->pid) return STATUS_INVALID_PARAMETER;
    st = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)req->pid, &proc);
    if (!NT_SUCCESS(st)) return st;
    req->base = (UINT64)(ULONG_PTR)PsGetProcessSectionBaseAddress(proc);
    ObDereferenceObject(proc);
    return req->base ? STATUS_SUCCESS : STATUS_NOT_FOUND;
}

_Use_decl_annotations_
NTSTATUS StealthCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
NTSTATUS StealthDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    NTSTATUS st = STATUS_INVALID_DEVICE_REQUEST;
    ULONG bytes = 0;
    PIO_STACK_LOCATION irpSp;
    PVOID buf;
    ULONG inLen;
    ULONG outLen;
    ULONG code;

    UNREFERENCED_PARAMETER(DeviceObject);

    irpSp = IoGetCurrentIrpStackLocation(Irp);
    buf = Irp->AssociatedIrp.SystemBuffer;
    inLen = irpSp->Parameters.DeviceIoControl.InputBufferLength;
    outLen = irpSp->Parameters.DeviceIoControl.OutputBufferLength;
    code = irpSp->Parameters.DeviceIoControl.IoControlCode;

    switch (code) {
    case IOCTL_STEALTH_PING:
        if (buf && inLen >= sizeof(ST_PING) && outLen >= sizeof(ST_PING)) {
            PST_PING p = (PST_PING)buf;
            p->seed = (UINT32)BUILD_SEED;
            p->build = 1;
            st = STATUS_SUCCESS;
            bytes = sizeof(ST_PING);
        } else {
            st = STATUS_BUFFER_TOO_SMALL;
        }
        break;
    case IOCTL_STEALTH_READ:
        if (buf && inLen >= sizeof(ST_READ) && outLen >= sizeof(ST_READ)) {
            st = StCopyRead((PST_READ)buf);
            bytes = sizeof(ST_READ);
        } else {
            st = STATUS_BUFFER_TOO_SMALL;
        }
        break;
#ifdef ALLOW_WRITE
    case IOCTL_STEALTH_WRITE:
        if (buf && inLen >= sizeof(ST_WRITE) && outLen >= sizeof(ST_WRITE)) {
            st = StCopyWrite((PST_WRITE)buf);
            bytes = sizeof(ST_WRITE);
        } else {
            st = STATUS_BUFFER_TOO_SMALL;
        }
        break;
#endif
    case IOCTL_STEALTH_QUERY_BASE:
        if (buf && inLen >= sizeof(ST_QUERY_BASE) && outLen >= sizeof(ST_QUERY_BASE)) {
            st = StQueryBase((PST_QUERY_BASE)buf);
            bytes = sizeof(ST_QUERY_BASE);
        } else {
            st = STATUS_BUFFER_TOO_SMALL;
        }
        break;
    default:
        st = STATUS_INVALID_DEVICE_REQUEST;
        bytes = 0;
        break;
    }

    Irp->IoStatus.Status = st;
    Irp->IoStatus.Information = bytes;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return st;
}

_Use_decl_annotations_
VOID DriverUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);
    if (g_Device) {
        IoDeleteSymbolicLink(&g_SymLink);
        IoDeleteDevice(g_Device);
        g_Device = NULL;
    }
}

_Use_decl_annotations_
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    NTSTATUS st;
    UNREFERENCED_PARAMETER(RegistryPath);

    RtlInitUnicodeString(&g_DeviceName, DEVICE_NAME_W);
    RtlInitUnicodeString(&g_SymLink, SYMLINK_NAME_W);

    st = IoCreateDevice(DriverObject, sizeof(DEVICE_EXT), &g_DeviceName,
                        FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &g_Device);
    if (!NT_SUCCESS(st)) return st;

    st = IoCreateSymbolicLink(&g_SymLink, &g_DeviceName);
    if (!NT_SUCCESS(st)) {
        IoDeleteDevice(g_Device);
        g_Device = NULL;
        return st;
    }

    for (UINT32 i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i) {
        DriverObject->MajorFunction[i] = StealthCreateClose;
    }
    DriverObject->MajorFunction[IRP_MJ_CREATE] = StealthCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = StealthCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = StealthDeviceControl;
    DriverObject->DriverUnload = DriverUnload;

    g_Device->Flags |= DO_BUFFERED_IO;
    g_Device->Flags &= ~DO_DEVICE_INITIALIZING;

    // Clear extension
    {
        PDEVICE_EXT ext = (PDEVICE_EXT)g_Device->DeviceExtension;
        if (ext) ext->active = 1;
    }

    return STATUS_SUCCESS;
}
