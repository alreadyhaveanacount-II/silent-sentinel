# Silent-Sentinel

A research-oriented Windows telemetry agent focused on **stealthy data acquisition** and **heuristic bypass**. This project explores low-level Windows internals, demonstrating how to achieve full functionality with a **Zero-IAT (Import Address Table)** profile.

## 🛠 Build & Compilation

To maintain a minimal footprint and maximize obfuscation, the project is compiled using **Clang** with **LLVM-Passes** for control flow transformation.

```clang -nostdlib -fno-stack-protector -fno-builtin main.c -fomit-frame-pointer -o payload.exe -Wl,/entry:main -Wl,/subsystem:windows -lkernel32 -luser32```

## 🔬 Technical Overview

Silent-Sentinel is a demonstration of advanced evasion techniques used in modern systems programming. Unlike standard applications, it does not rely on the Windows Loader to resolve dependencies. Instead, it maps its own environment at runtime to evade static analysis and signature-based detection.

### Core Features

*   **Manual PEB/EAT Traversal**: Dynamically locates `kernel32.dll` and `user32.dll` by walking the `InLoadOrderModuleList` within the Process Environment Block (PEB).
*   **API Hashing (ROR13)**: Resolves function addresses (e.g., `GetAsyncKeyState`, `ToUnicode`) using ROR13 hashes instead of plaintext strings, frustrating simple string-based forensics.
*   **Position-Independent Logic**: Core routines are written with custom calling conventions and stack alignment (x64) to ensure stability in injected environments.
*   **Stealth Storage**: Implements an asynchronous logging engine with XOR-obfuscated buffers to minimize I/O noise and prevent easy identification of captured data.
*   **Anti-Analysis**: Includes active checks for `NtGlobalFlag` to detect debugger attachment and terminate execution.

## 🛠 Architecture

The project is structured into modular "Scavengers":
*   `peb_walker.h`: Implements the logic for navigating the NT structures.
*   `r13_resolver.c`: Handles the hashing and identification of exported symbols.
*   `input_telemetry.c`: The core logic for hardware-level input monitoring via polling.

## 🚀 Performance & Evasion

By avoiding the standard Import Address Table, the resulting binary presents a "clean" profile to many traditional AV engines. This project serves as a Proof of Concept (PoC) for:
1. **Static Analysis Evasion**: No visible API imports or sensitive strings.
2. **Heuristic Bypass**: Minimizing the behavioral footprint through buffered I/O.

## ⚖️ License

Distributed under the **BSD 3-Clause License**. See `LICENSE` for more information.

## ⚠️ Legal Disclaimer

**FOR EDUCATIONAL AND RESEARCH PURPOSES ONLY.**
The author is not responsible for any misuse or damage caused by this software. This repository was created to study Windows Internals and defensive/offensive security mechanics. Use it only on systems you own or have explicit, written permission to test.