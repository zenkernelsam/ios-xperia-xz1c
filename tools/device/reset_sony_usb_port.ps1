<#
.SYNOPSIS
Zero-unplug Windows USB port software reset helper for Sony Xperia XZ1 Compact (BH905ND69G).

.DESCRIPTION
1. Restarts USB\VID_0FCE&PID_0DDE\BH905ND69G via `pnputil /restart-device`.
2. If `pnputil` fails (or -ForceHubCycle is passed), cycles the specified Root Hub port
   (default: USB\ROOT_HUB30\4&189b8544&0&0 Port 8) via SetupAPI + IOCTL_USB_HUB_CYCLE_PORT (0x00220444).
3. Supports `-InstallScheduledTask` (run ONCE from an elevated PowerShell) to register
   the `ResetSonyUsbPort` scheduled task so non-elevated callers (including controller.py)
   can trigger `schtasks /run /tn ResetSonyUsbPort` with zero UAC prompts and zero cable replugs.
#>
[CmdletBinding()]
param(
    [string]$InstanceId = 'USB\VID_0FCE&PID_0DDE\BH905ND69G',
    [string]$RootHubInstanceId = 'USB\ROOT_HUB30\4&189b8544&0&0',
    [int]$HubPort = 8,
    [string]$TaskName = 'ResetSonyUsbPort',
    [switch]$InstallScheduledTask,
    [switch]$RunViaScheduledTask,
    [switch]$ForceHubCycle,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

function Test-IsAdministrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Write-ResultJson {
    param([hashtable]$Payload)
    $Payload | ConvertTo-Json -Compress
}

function Invoke-UsbHubCyclePort {
    param(
        [Parameter(Mandatory = $true)][string]$HubInstanceId,
        [Parameter(Mandatory = $true)][int]$PortNumber
    )
    if (-not ('SonyUsbHubCycler' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;

public static class SonyUsbHubCycler
{
    private static readonly Guid GUID_DEVINTERFACE_USB_HUB =
        new Guid("f18a0e88-c30c-11d0-8815-00a0c906bed8");

    private const uint DIGCF_PRESENT = 0x00000002;
    private const uint DIGCF_DEVICEINTERFACE = 0x00000010;
    private const uint GENERIC_WRITE = 0x40000000;
    private const uint FILE_SHARE_READ = 0x00000001;
    private const uint FILE_SHARE_WRITE = 0x00000002;
    private const uint OPEN_EXISTING = 3;
    private const uint IOCTL_USB_HUB_CYCLE_PORT = 0x00220444;
    private static readonly IntPtr INVALID_HANDLE_VALUE = new IntPtr(-1);

    [StructLayout(LayoutKind.Sequential)]
    private struct SP_DEVICE_INTERFACE_DATA
    {
        public int cbSize;
        public Guid InterfaceClassGuid;
        public int Flags;
        public IntPtr Reserved;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct USB_CYCLE_PORT_PARAMS
    {
        public uint ConnectionIndex;
        public uint StatusReturned;
    }

    [DllImport("setupapi.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr SetupDiGetClassDevs(
        ref Guid ClassGuid, string Enumerator, IntPtr hwndParent, uint Flags);

    [DllImport("setupapi.dll", SetLastError = true)]
    private static extern bool SetupDiEnumDeviceInterfaces(
        IntPtr DeviceInfoSet, IntPtr DeviceInfoData, ref Guid InterfaceClassGuid,
        uint MemberIndex, ref SP_DEVICE_INTERFACE_DATA DeviceInterfaceData);

    [DllImport("setupapi.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern bool SetupDiGetDeviceInterfaceDetail(
        IntPtr DeviceInfoSet, ref SP_DEVICE_INTERFACE_DATA DeviceInterfaceData,
        IntPtr DeviceInterfaceDetailData, uint DeviceInterfaceDetailDataSize,
        out uint RequiredSize, IntPtr DeviceInfoData);

    [DllImport("setupapi.dll", SetLastError = true)]
    private static extern bool SetupDiDestroyDeviceInfoList(IntPtr DeviceInfoSet);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr CreateFile(
        string lpFileName, uint dwDesiredAccess, uint dwShareMode,
        IntPtr lpSecurityAttributes, uint dwCreationDisposition,
        uint dwFlagsAndAttributes, IntPtr hTemplateFile);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool DeviceIoControl(
        IntPtr hDevice, uint dwIoControlCode,
        ref USB_CYCLE_PORT_PARAMS lpInBuffer, int nInBufferSize,
        ref USB_CYCLE_PORT_PARAMS lpOutBuffer, int nOutBufferSize,
        out uint lpBytesReturned, IntPtr lpOverlapped);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool CloseHandle(IntPtr hObject);

    public static string FindHubDevicePath(string hubInstanceId)
    {
        string needle = hubInstanceId.Replace('\\', '#').ToLowerInvariant();
        Guid guid = GUID_DEVINTERFACE_USB_HUB;
        IntPtr devInfo = SetupDiGetClassDevs(ref guid, null, IntPtr.Zero, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (devInfo == INVALID_HANDLE_VALUE)
            throw new Win32Exception(Marshal.GetLastWin32Error(), "SetupDiGetClassDevs failed");
        try
        {
            uint index = 0;
            while (true)
            {
                var ifData = new SP_DEVICE_INTERFACE_DATA();
                ifData.cbSize = Marshal.SizeOf(typeof(SP_DEVICE_INTERFACE_DATA));
                if (!SetupDiEnumDeviceInterfaces(devInfo, IntPtr.Zero, ref guid, index, ref ifData))
                    break;
                uint required = 0;
                SetupDiGetDeviceInterfaceDetail(devInfo, ref ifData, IntPtr.Zero, 0, out required, IntPtr.Zero);
                if (required > 0)
                {
                    IntPtr buf = Marshal.AllocHGlobal((int)required);
                    try
                    {
                        Marshal.WriteInt32(buf, IntPtr.Size == 8 ? 8 : 6);
                        uint outReq = 0;
                        if (SetupDiGetDeviceInterfaceDetail(devInfo, ref ifData, buf, required, out outReq, IntPtr.Zero))
                        {
                            string path = Marshal.PtrToStringUni(IntPtr.Add(buf, 4));
                            if (path != null && path.ToLowerInvariant().Contains(needle))
                                return path;
                        }
                    }
                    finally { Marshal.FreeHGlobal(buf); }
                }
                index++;
            }
        }
        finally { SetupDiDestroyDeviceInfoList(devInfo); }
        throw new InvalidOperationException("USB hub device interface not found for " + hubInstanceId);
    }

    public static uint CyclePort(string hubInstanceId, uint portNumber)
    {
        string path = FindHubDevicePath(hubInstanceId);
        IntPtr h = CreateFile(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
            IntPtr.Zero, OPEN_EXISTING, 0, IntPtr.Zero);
        if (h == INVALID_HANDLE_VALUE)
            throw new Win32Exception(Marshal.GetLastWin32Error(), "CreateFile failed for " + path);
        try
        {
            var p = new USB_CYCLE_PORT_PARAMS { ConnectionIndex = portNumber, StatusReturned = 0 };
            uint returned = 0;
            if (!DeviceIoControl(h, IOCTL_USB_HUB_CYCLE_PORT, ref p, Marshal.SizeOf(p),
                ref p, Marshal.SizeOf(p), out returned, IntPtr.Zero))
                throw new Win32Exception(Marshal.GetLastWin32Error(), "IOCTL_USB_HUB_CYCLE_PORT failed");
            return p.StatusReturned;
        }
        finally { CloseHandle(h); }
    }
}
'@ -Language CSharp
    }
    return [SonyUsbHubCycler]::CyclePort($HubInstanceId, [uint32]$PortNumber)
}

$scriptPath = $MyInvocation.MyCommand.Path

if ($InstallScheduledTask) {
    $taskCmd = "powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File `"$scriptPath`" -InstanceId `"$InstanceId`" -RootHubInstanceId `"$RootHubInstanceId`" -HubPort $HubPort"
    if ($DryRun) {
        Write-ResultJson @{ status = 'dry_run'; action = 'install_scheduled_task'; task_name = $TaskName; command = $taskCmd; instance_id = $InstanceId; hub_port = $HubPort }
        exit 0
    }
    if (-not (Test-IsAdministrator)) {
        throw 'Installing ResetSonyUsbPort scheduled task requires an elevated Administrator PowerShell.'
    }
    $action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument "-NoProfile -NonInteractive -ExecutionPolicy Bypass -File `"$scriptPath`" -InstanceId `"$InstanceId`" -RootHubInstanceId `"$RootHubInstanceId`" -HubPort $HubPort"
    $principal = New-ScheduledTaskPrincipal -UserId 'NT AUTHORITY\SYSTEM' -LogonType ServiceAccount -RunLevel Highest
    $settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Minutes 1) -MultipleInstances IgnoreNew
    Register-ScheduledTask -TaskName $TaskName -Action $action -Principal $principal -Settings $settings -Force | Out-Null

    # Grant non-elevated Authenticated Users (AU) and BUILTIN\Users (BU) Read+Execute
    # so `schtasks /query /tn $TaskName` and `schtasks /run /tn $TaskName` succeed without UAC.
    $sched = New-Object -ComObject 'Schedule.Service'
    $sched.Connect()
    $regTask = $sched.GetFolder('\').GetTask($TaskName)
    $sddl = $regTask.GetSecurityDescriptor(4)
    if ($sddl -notmatch '\(A;;GRGX;;;AU\)') {
        $sddl = "$sddl(A;;GRGX;;;AU)"
    }
    if ($sddl -notmatch '\(A;;GRGX;;;BU\)') {
        $sddl = "$sddl(A;;GRGX;;;BU)"
    }
    $regTask.SetSecurityDescriptor($sddl, 0)

    $taskFile = Join-Path $env:SystemRoot ("System32\Tasks\$TaskName")
    $icaclsRc = 0
    if (Test-Path $taskFile) {
        $null = & icacls $taskFile /grant '*S-1-5-11:(RX)' /grant '*S-1-5-32-545:(RX)' 2>&1
        $icaclsRc = $LASTEXITCODE
        if ($icaclsRc -ne 0) {
            throw "icacls failed for $taskFile (rc=$icaclsRc)"
        }
    }
    Write-ResultJson @{ status = 'installed'; task_name = $TaskName; script = $scriptPath; instance_id = $InstanceId; hub_port = $HubPort; sddl = $sddl; icacls_rc = $icaclsRc; invoke = "schtasks /run /tn $TaskName" }
    exit 0
}

if ($RunViaScheduledTask) {
    if ($DryRun) {
        Write-ResultJson @{ status = 'dry_run'; action = 'run_scheduled_task'; task_name = $TaskName; invoke = "schtasks /run /tn $TaskName" }
        exit 0
    }
    $out = & schtasks /run /tn $TaskName 2>&1
    $rc = $LASTEXITCODE
    Write-ResultJson @{ status = $(if ($rc -eq 0) { 'triggered' } else { 'failed' }); method = 'schtasks'; task_name = $TaskName; exit_code = $rc; output = ($out -join ' ') }
    exit $rc
}

if ($DryRun) {
    Write-ResultJson @{ status = 'dry_run'; action = 'reset_usb_port'; instance_id = $InstanceId; root_hub = $RootHubInstanceId; hub_port = $HubPort; force_hub_cycle = [bool]$ForceHubCycle }
    exit 0
}

if (-not $ForceHubCycle) {
    $pnpOut = & pnputil /restart-device "$InstanceId" 2>&1
    $pnpRc = $LASTEXITCODE
    if ($pnpRc -eq 0) {
        Write-ResultJson @{ status = 'ok'; method = 'pnputil_restart_device'; instance_id = $InstanceId; exit_code = 0; output = ($pnpOut -join ' ') }
        exit 0
    }
}

$cycleStatus = Invoke-UsbHubCyclePort -HubInstanceId $RootHubInstanceId -PortNumber $HubPort
Write-ResultJson @{ status = 'ok'; method = 'ioctl_usb_hub_cycle_port'; instance_id = $InstanceId; root_hub = $RootHubInstanceId; hub_port = $HubPort; cycle_status = $cycleStatus; exit_code = 0 }
exit 0
