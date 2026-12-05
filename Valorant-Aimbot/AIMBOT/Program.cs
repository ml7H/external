using System;
using System.Runtime.InteropServices;
using System.Threading;

namespace Immortal
{
    internal static class Program
    {
        private const uint PROCESS_QUERY_LIMITED_INFORMATION = 0x1000;
        private const uint PROCESS_VM_READ = 0x0010;
        private const uint TH32CS_SNAPPROCESS = 0x00000002;

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern IntPtr OpenProcess(uint access, bool inherit, int pid);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool CloseHandle(IntPtr handle);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern IntPtr CreateToolhelp32Snapshot(uint flags, uint pid);

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern bool Process32FirstW(IntPtr snapshot, ref PROCESSENTRY32W entry);

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern bool Process32NextW(IntPtr snapshot, ref PROCESSENTRY32W entry);

        [DllImport("user32.dll")]
        private static extern short GetAsyncKeyState(int vKey);

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        private struct PROCESSENTRY32W
        {
            public uint dwSize;
            public uint cntUsage;
            public uint th32ProcessID;
            public IntPtr th32DefaultHeapID;
            public uint th32ModuleID;
            public uint cntThreads;
            public uint th32ParentProcessID;
            public int pcPriClassBase;
            public uint dwFlags;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)]
            public string szExeFile;
        }

        private static int FindPid(string name)
        {
            IntPtr snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snap == IntPtr.Zero || snap == new IntPtr(-1)) return 0;
            try
            {
                var entry = new PROCESSENTRY32W { dwSize = (uint)Marshal.SizeOf<PROCESSENTRY32W>() };
                if (!Process32FirstW(snap, ref entry)) return 0;
                do
                {
                    if (string.Equals(entry.szExeFile, name, StringComparison.OrdinalIgnoreCase))
                        return (int)entry.th32ProcessID;
                } while (Process32NextW(snap, ref entry));
            }
            finally
            {
                CloseHandle(snap);
            }
            return 0;
        }

        [STAThread]
        private static void Main(string[] args)
        {
            Console.Title = "RuntimeBrokerSvc";
            Console.WriteLine("[*] External memory check - no injection, no driver.");
            Console.WriteLine("[*] Looking for VALORANT-Win64-Shipping.exe...");

            int pid = 0;
            for (int i = 0; i < 30 && pid == 0; i++)
            {
                pid = FindPid("VALORANT-Win64-Shipping.exe");
                if (pid == 0) Thread.Sleep(1000);
            }

            if (pid == 0)
            {
                Console.WriteLine("[!] Process not found. Start Valorant first.");
                return;
            }

            IntPtr hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, false, pid);
            if (hProc == IntPtr.Zero)
            {
                Console.WriteLine("[!] OpenProcess failed. Run as admin.");
                return;
            }

            try
            {
                Console.WriteLine($"[+] Attached read-only handle to pid={pid} handle=0x{hProc.ToInt64():X}");
                Console.WriteLine("[*] F4 = exit. This entrypoint is a safe probe only; use ValorantExternal overlay for ESP/aim.");

                while (true)
                {
                    if ((GetAsyncKeyState(0x73) & 1) != 0) break; // VK_F4
                    if ((GetAsyncKeyState(0x2D) & 1) != 0)         // VK_INSERT
                        Console.WriteLine("[*] Toggle requested (no-op in probe build).");
                    Thread.Sleep(50);
                }
            }
            finally
            {
                CloseHandle(hProc);
            }

            Console.WriteLine("[+] Clean exit.");
        }
    }
}
