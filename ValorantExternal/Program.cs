using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Numerics;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;

namespace RuntimeBrokerSvc
{
    internal static class Offsets
    {
        public const ulong UWorldKey = 0x9015538;
        public const ulong UWorldState = 0x9015500;
        public const int PersistentLevel = 0x38;
        public const int GameInstance = 0x1A8;
        public const int LocalPlayersArray = 0x40;
        public const int LocalPlayerController = 0x38;
        public const int LocalPlayerPawn = 0x460;
        public const int ControlRotation = 0x440;
        public const int CameraManager = 0x478;
        public const int CameraPosition = 0x1280;
        public const int CameraRotation = 0x128C;
        public const int CameraFov = 0x1298;
        public const int ActorArray = 0xA0;
        public const int ActorCount = 0xA8;
        public const int ActorId = 0x18;
        public const int UniqueId = 0x38;
        public const int Dormant = 0x100;
        public const int PlayerState = 0x3F0;
        public const int CurrentMesh = 0x430;
        public const int MeshComponent = 0x430;
        public const int BoneArray = 0x5C0;
        public const int BoneCount = BoneArray + 0x8;
        public const int ComponentToWorld = 0x250;
        public const int RootComponent = 0x230;
        public const int RootPosition = 0x164;
        public const int DamageHandler = 0xA10;
        public const int Health = 0x1B0;
        public const int TeamComponent = 0x628;
        public const int TeamId = 0xF8;
        public const int OutlineState = 0x1360;
        public const int AcknowledgedPawn = 0x460;
        public const int PlayerCameraManager = 0x478;
        public const int MyHUD = 0x470;
    }

    internal struct Vec3
    {
        public float X;
        public float Y;
        public float Z;

        public Vec3(float x, float y, float z)
        {
            X = x;
            Y = y;
            Z = z;
        }

        public static Vec3 operator +(Vec3 a, Vec3 b) => new Vec3(a.X + b.X, a.Y + b.Y, a.Z + b.Z);
        public static Vec3 operator -(Vec3 a, Vec3 b) => new Vec3(a.X - b.X, a.Y - b.Y, a.Z - b.Z);
        public static Vec3 operator *(Vec3 a, float s) => new Vec3(a.X * s, a.Y * s, a.Z * s);

        public float Length() => (float)Math.Sqrt(X * X + Y * Y + Z * Z);

        public float Dot(Vec3 b) => X * b.X + Y * b.Y + Z * b.Z;

        public float Distance(Vec3 b) => (this - b).Length();
    }

    internal struct Vec2
    {
        public float X;
        public float Y;

        public Vec2(float x, float y)
        {
            X = x;
            Y = y;
        }
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct FMinimalViewInfo
    {
        public Vec3 Location;
        public Vec3 Rotation;
        public float Fov;
    }

    internal static class MathEx
    {
        public static float Clamp(float v, float min, float max)
        {
            if (v < min) return min;
            if (v > max) return max;
            return v;
        }

        public static float DegToRad(float deg) => deg * (float)Math.PI / 180f;
    }

    [StructLayout(LayoutKind.Explicit, Size = 0x30)]
    internal struct FTransform
    {
        [FieldOffset(0x00)] public Vector4 Rotation;
        [FieldOffset(0x10)] public Vector3 Translation;
        [FieldOffset(0x20)] public Vector3 Scale3D;
    }

    internal static class Math3D
    {
        public static Matrix4x4 TransformToMatrix(in FTransform t)
        {
            Quaternion q = new Quaternion(t.Rotation.X, t.Rotation.Y, t.Rotation.Z, t.Rotation.W);
            Matrix4x4 m = Matrix4x4.CreateFromQuaternion(q);
            m.M11 *= t.Scale3D.X; m.M12 *= t.Scale3D.X; m.M13 *= t.Scale3D.X;
            m.M21 *= t.Scale3D.Y; m.M22 *= t.Scale3D.Y; m.M23 *= t.Scale3D.Y;
            m.M31 *= t.Scale3D.Z; m.M32 *= t.Scale3D.Z; m.M33 *= t.Scale3D.Z;
            m.M41 = t.Translation.X;
            m.M42 = t.Translation.Y;
            m.M43 = t.Translation.Z;
            m.M44 = 1f;
            return m;
        }

        public static bool WorldToScreen(Vec3 world, in FMinimalViewInfo cam, int width, int height, out Vec2 screen)
        {
            screen = default;
            Matrix4x4 rot = Matrix4x4.CreateFromYawPitchRoll(
                MathEx.DegToRad(cam.Rotation.Y),
                MathEx.DegToRad(cam.Rotation.X),
                MathEx.DegToRad(cam.Rotation.Z));

            Vec3 forward = new Vec3(rot.M11, rot.M12, rot.M13);
            Vec3 right = new Vec3(rot.M21, rot.M22, rot.M23);
            Vec3 up = new Vec3(rot.M31, rot.M32, rot.M33);

            Vec3 delta = world - cam.Location;
            float x = delta.Dot(right);
            float y = delta.Dot(up);
            float z = delta.Dot(forward);

            if (z < 1f)
                return false;

            float fovRad = MathEx.DegToRad(cam.Fov);
            float tan = (float)Math.Tan(fovRad * 0.5f);
            float cx = width * 0.5f;
            float cy = height * 0.5f;
            float aspect = (float)width / Math.Max(1, height);

            screen.X = cx + x * (cx / tan) / (z * aspect);
            screen.Y = cy - y * (cx / tan) / z;
            return screen.X >= -50 && screen.X <= width + 50 && screen.Y >= -50 && screen.Y <= height + 50;
        }
    }

    internal static class Native
    {
        public const uint PROCESS_QUERY_INFORMATION = 0x0400;
        public const uint PROCESS_VM_READ = 0x0010;
        public const int GWL_EXSTYLE = -20;
        public const int WS_EX_LAYERED = 0x00080000;
        public const int WS_EX_TRANSPARENT = 0x00000020;
        public const int WS_EX_TOPMOST = 0x00000008;
        public const int WS_EX_TOOLWINDOW = 0x00000080;
        public const int WS_EX_NOACTIVATE = 0x08000000;
        public const uint LWA_ALPHA = 0x00000002;
        public const uint LWA_COLORKEY = 0x00000001;
        public static readonly IntPtr HWND_TOPMOST = new IntPtr(-1);
        public const uint SWP_NOMOVE = 0x0002;
        public const uint SWP_NOSIZE = 0x0001;
        public const uint SWP_SHOWWINDOW = 0x0040;
        public const int VK_INSERT = 0x2D;
        public const int VK_END = 0x23;
        public const int VK_F1 = 0x70;
        public const int VK_F2 = 0x71;
        public const int VK_F3 = 0x72;
        public const int VK_F4 = 0x73;
        public const int VK_F5 = 0x74;
        public const int VK_F6 = 0x75;
        public const int VK_RBUTTON = 0x02;
        public const int VK_XBUTTON1 = 0x05;
        public const int VK_LSHIFT = 0xA0;
        public const int VK_MENU = 0x12;

        [DllImport("user32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        public static extern IntPtr FindWindowW(string lpClassName, string lpWindowName);

        [DllImport("user32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);

        [DllImport("user32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        public static extern bool SetWindowLong(IntPtr hWnd, int nIndex, int dwNewLong);

        [DllImport("user32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        public static extern int GetWindowLong(IntPtr hWnd, int nIndex);

        [DllImport("user32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        public static extern bool SetLayeredWindowAttributes(IntPtr hWnd, uint crKey, byte bAlpha, uint dwFlags);

        [DllImport("user32.dll", SetLastError = true)]
        public static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, uint uFlags);

        [DllImport("user32.dll", SetLastError = true)]
        public static extern IntPtr GetForegroundWindow();

        [DllImport("user32.dll", SetLastError = true)]
        public static extern IntPtr GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);

        [DllImport("kernel32.dll", SetLastError = true)]
        public static extern IntPtr OpenProcess(uint dwDesiredAccess, [MarshalAs(UnmanagedType.Bool)] bool bInheritHandle, uint dwProcessId);

        [DllImport("kernel32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        public static extern bool CloseHandle(IntPtr hObject);

        [DllImport("psapi.dll", SetLastError = true)]
        public static extern bool ReadProcessMemory(IntPtr hProcess, uint lpBaseAddress, IntPtr lpBuffer, int dwSize, out int lpNumberOfBytesRead);

        [DllImport("psapi.dll", SetLastError = true)]
        public static extern bool ReadProcessMemory(IntPtr hProcess, uint lpBaseAddress, byte[] lpBuffer, int dwSize, out int lpNumberOfBytesRead);

        [DllImport("psapi.dll", SetLastError = true)]
        public static extern bool WriteProcessMemory(IntPtr hProcess, uint lpBaseAddress, byte[] lpBuffer, int dwSize, out int lpNumberOfBytesRead);

        [DllImport("kernel32.dll", SetLastError = true)]
        public static extern uint GetCurrentProcessId();

        [DllImport("kernel32.dll", SetLastError = true)]
        public static extern bool VirtualQueryEx(IntPtr hProcess, uint lpAddress, out MEMORY_BASIC_INFORMATION lpBuffer, int dwLength);

        [DllImport("user32.dll", SetLastError = true)]
        public static extern short GetAsyncKeyState(int vKey);

        [DllImport("user32.dll", SetLastError = true)]
        public static extern bool ClientToScreen(IntPtr hWnd, out POINT lpPoint);

        [DllImport("user32.dll", SetLastError = true)]
        public static extern bool ScreenToClient(IntPtr hWnd, out POINT lpPoint);

        [DllImport("d3d11.dll", SetLastError = true)]
        public static extern D3D_FEATURE_LEVEL D3D11CreateDeviceAndSwapChain(IntPtr pAdapter, D3D_DRIVER_TYPE DriverType, IntPtr pSoftware VertexProcessing, uint Flags, uint pFeatureLevels, uint FeatureLevelCount, uint SDKVersion, out IntPtr pSwapChain, out IntPtr pDevice, out D3D_FEATURE_LEVEL pFeatureLevel, out uint pSwapChainFlags);

        [DllImport("dxgi.dll", SetLastError = true)]
        public static extern void GetDesc(IntPtr pDesc);

        [DllImport("d3d11.dll", SetLastError = true)]
        public static extern void Release(IntPtr p);

        public static readonly int[] ValidFeatureLevels = { 0x1100, 0x1110, 0x1120, 0x1130, 0x1140, 0x1190, 0x1200 };

        public class RECT
        {
            public int Left;
            public int Top;
            public int Right;
            public int Bottom;

            public int Width() => Right - Left;
            public int Height() => Bottom - Top;
        }

        public class POINT
        {
            public int X;
            public int Y;
        }
    }
}