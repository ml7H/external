#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>

// Build-time configuration for unique builds.
// Override with /DSTEALTH_DEVICE_NAME=L"\\\\.\\YourName" and matching IOCTLs.
#ifndef STEALTH_DEVICE_NAME
#define STEALTH_DEVICE_NAME L"\\\\.\\{A1B2C3D4-7E8F-4A1B-9C2D-000000000001}"
#endif

#ifndef STEALTH_IOCTL_PING
#define STEALTH_IOCTL_PING CTL_CODE(FILE_DEVICE_UNKNOWN, 0x701, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#endif
#ifndef STEALTH_IOCTL_READ
#define STEALTH_IOCTL_READ CTL_CODE(FILE_DEVICE_UNKNOWN, 0x702, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#endif
#ifndef STEALTH_IOCTL_WRITE
#define STEALTH_IOCTL_WRITE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x703, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#endif
#ifndef STEALTH_IOCTL_QUERY_BASE
#define STEALTH_IOCTL_QUERY_BASE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x704, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#endif

#pragma pack(push, 1)
struct ST_PING {
    uint32_t seed;
    uint32_t build;
};
struct ST_READ {
    uint32_t pid;
    uint32_t size;
    uint64_t address;
    uint64_t out;
};
struct ST_WRITE {
    uint32_t pid;
    uint32_t size;
    uint64_t address;
    uint64_t in;
};
struct ST_QUERY_BASE {
    uint32_t pid;
    uint32_t reserved;
    uint64_t base;
};
#pragma pack(pop)

class StealthComm {
public:
    StealthComm() = default;
    ~StealthComm() { Disconnect(); }

    bool Connect() {
        if (h_ && h_ != INVALID_HANDLE_VALUE) return true;
        h_ = CreateFileW(STEALTH_DEVICE_NAME, GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        return h_ != INVALID_HANDLE_VALUE;
    }

    void Disconnect() {
        if (h_ && h_ != INVALID_HANDLE_VALUE) {
            CloseHandle(h_);
            h_ = INVALID_HANDLE_VALUE;
        }
    }

    bool Ready() const { return h_ && h_ != INVALID_HANDLE_VALUE; }

    bool Ping(uint32_t* seedOut = nullptr) {
        if (!Ready()) return false;
        ST_PING p{};
        DWORD bytes = 0;
        BOOL ok = DeviceIoControl(h_, STEALTH_IOCTL_PING, &p, sizeof(p), &p, sizeof(p), &bytes, nullptr);
        if (ok && seedOut) *seedOut = p.seed;
        return ok == TRUE;
    }

    bool ReadRaw(uint32_t pid, uint64_t address, void* out, uint32_t size) {
        if (!Ready() || !out || !address || !size) return false;
        ST_READ req{};
        req.pid = pid;
        req.size = size;
        req.address = address;
        req.out = (uint64_t)(uintptr_t)out;
        DWORD bytes = 0;
        return DeviceIoControl(h_, STEALTH_IOCTL_READ, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr) == TRUE;
    }

    template<typename T>
    T Read(uint32_t pid, uint64_t address) {
        T value{};
        ReadRaw(pid, address, &value, sizeof(T));
        return value;
    }

#ifdef ALLOW_WRITE
    bool WriteRaw(uint32_t pid, uint64_t address, const void* in, uint32_t size) {
        if (!Ready() || !in || !address || !size) return false;
        ST_WRITE req{};
        req.pid = pid;
        req.size = size;
        req.address = address;
        req.in = (uint64_t)(uintptr_t)in;
        DWORD bytes = 0;
        return DeviceIoControl(h_, STEALTH_IOCTL_WRITE, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr) == TRUE;
    }

    template<typename T>
    bool Write(uint32_t pid, uint64_t address, const T& value) {
        return WriteRaw(pid, address, &value, sizeof(T));
    }
#endif

    uint64_t QueryBase(uint32_t pid) {
        if (!Ready() || !pid) return 0;
        ST_QUERY_BASE req{};
        req.pid = pid;
        DWORD bytes = 0;
        if (!DeviceIoControl(h_, STEALTH_IOCTL_QUERY_BASE, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr))
            return 0;
        return req.base;
    }

private:
    HANDLE h_ = INVALID_HANDLE_VALUE;
};
