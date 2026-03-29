# System Uptime Mismatch - Sandbox Evasion

This repository contains a C implementation of a sandbox evasion technique that detects virtualized analysis environments (like those used by VirusTotal) by identifying discrepancies in system uptime measurements.

## Overview

Automated malware analysis sandboxes often use virtual machine snapshots to quickly analyze suspicious files in a clean environment. A typical workflow involves:
1. Starting a clean VM.
2. Taking a snapshot of the VM's state.
3. Running the malicious sample inside the VM.
4. Reverting the VM to the clean snapshot to prepare for the next analysis.

This process of restoring from a snapshot can create inconsistencies in various system metrics. This code exploits one such inconsistency by comparing two different methods of calculating system uptime. A significant difference between the two values strongly implies that the system has been restored from a snapshot, indicating the presence of a sandbox.

## How It Works

The technique relies on comparing uptime calculated from two sources: a high-resolution tick count and the creation time of the system's kernel process.

### Method 1: API-based Uptime (`NtGetTickCount64`)

This method calculates uptime using a high-performance timer managed by the Windows kernel.
- The code reads the `TickCountQuad` and `TickCountMultiplier` values directly from the `USER_SHARED_DATA` structure. This is a memory region shared between the kernel and all user-mode processes, providing fast access to certain system data.
- The `NtGetTickCount64` function performs a calculation to convert these raw tick counts into milliseconds.

**The Weakness:** While fast and efficient, this tick count can be reset or become inconsistent when a virtual machine is restored from a snapshot. The hypervisor may restore the memory containing the old tick count, while other time-keeping mechanisms of the host continue, leading to a mismatch.

### Method 2: Process Creation Time-based Uptime (PID 4)

This method provides a more stable and reliable measure of the true system boot time.
- **PID 4** is the `System` process. It is one of the very first processes to be created when the Windows operating system boots. Its creation timestamp is therefore an excellent proxy for the actual system boot time.
- The code uses `NtQuerySystemInformation` with the `SystemProcessInformation` class to enumerate all running processes.
- It iterates through the process list until it finds the process with `UniqueProcessId == 4`.
- It records this process's `CreateTime`.
- The "real" uptime is then calculated by subtracting the `System` process's creation time from the current system time (`GetSystemTimeAsFileTime`).

**The Strength:** The creation time of a core process like `System` is a static property tied to the OS session's start. This value is not typically altered or "rewound" when a VM snapshot is restored. It remains anchored to the initial boot time of the virtual machine.

### The Comparison

The core of the evasion lies in the following logic:
1. Get the uptime from the `NtGetTickCount64` method (`ntapiUptime`).
2. Calculate the uptime based on the `System` process's creation time (`realUptime`).
3. Find the absolute difference between these two values: `diff = abs(ntapiUptime - realUptime)`.

On a normal, continuously running system, these two values should be very close (differing by only a few seconds at most). However, in a sandbox that has been restored from a snapshot, `ntapiUptime` might be a very small number (e.g., a few minutes since the snapshot was loaded), while `realUptime` could be much larger (e.g., several hours since the VM was originally booted).

If this `diff` exceeds a certain threshold (e.g., 30,000 milliseconds), the program concludes it is running inside a sandbox and can terminate or alter its behavior.

## Code Breakdown

- **`NtGetTickCount64()`**: A custom implementation that reads directly from `KUSER_SHARED_DATA` to get a high-resolution uptime value.
- **`NTInit()`**: (Not included in the snippet) This function is responsible for setting up indirect syscalls. This is a common technique to bypass EDR/AV hooks on NTAPI functions like `NtQuerySystemInformation`, making the detection more stealthy.
- **`main()`**:
    - Calls `NtGetTickCount64()` to get the first uptime value.
    - Calls `NtQuerySystemInformation()` to retrieve the list of all system processes into a buffer.
    - Loops through the `SYSTEM_PROCESS_INFORMATION` structures to find the process with PID 4 and stores its `CreateTime`.
    - Calls `GetSystemTimeAsFileTime()` to get the current time.
    - Calculates `realUptime` by subtracting the PID 4 creation time from the current time.
    - Compares the two uptime values and prints whether the system appears to be a sandbox or clean.

## Prerequisites

This code is a demonstration snippet and not a complete, standalone program. To compile and run it, you will need:
1.  A Windows development environment (e.g., Visual Studio).
2.  The full header files:
    - `handBag.h`: Likely contains definitions for indirect syscalls.
    - `kuser_shared_data.h`: Contains the definition for the `KUSER_SHARED_DATA` structure.
    - `syscallstub.asm` - nasm win64 syscalls
3.  An implementation for the `NTInit()` function, which prepares the necessary syscall stubs.

## Disclaimer

This code is provided for educational and research purposes only. It demonstrates a technique used by malware to evade analysis. Do not use this code for malicious activities. The user is responsible for any and all actions taken with this code.