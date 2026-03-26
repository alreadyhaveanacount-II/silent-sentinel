# Silent Sentinel

**Silent Sentinel** is a low-level Windows internals research project exploring how software can operate with minimal runtime dependencies and reduced visibility at the binary level.

The goal of this project is educational: to study how modern software interacts with undocumented OS structures, and to better understand both **offensive techniques** and how they can be **detected and mitigated**.

---

## ⚠️ Important Notice

This project demonstrates techniques that are commonly associated with malware (e.g., dynamic API resolution, input monitoring, anti-analysis checks).

It is provided strictly for:

* Educational purposes
* Reverse engineering practice
* Defensive security research

**Do not use this software on systems you do not own or have explicit permission to test.**

---

## 🧠 What This Project Demonstrates

Silent Sentinel focuses on how a program can function **without relying on the standard Windows import mechanism**, and how that affects analysis and detection.

Key areas explored:

* Operating without a traditional Import Address Table (IAT)
* Manual interaction with Windows internal structures (PEB)
* Dynamic resolution of system APIs at runtime
* Behavior-based vs signature-based detection surfaces

---

## 🔬 Technical Highlights

### • Manual PEB Traversal

Instead of using `LoadLibrary` / `GetProcAddress`, the project walks the **Process Environment Block (PEB)** to locate loaded modules and resolve exports manually.

### • Dynamic API Resolution

APIs are resolved at runtime using hashing (e.g., ROR13-style), avoiding plaintext strings and reducing static indicators.

### • Minimal Runtime Footprint

The binary is compiled without the standard C runtime:

* No libc
* No default startup code
* Custom entry point

This results in a significantly reduced and less descriptive binary structure.

### • Custom Calling Conventions (x64)

Critical routines use inline assembly to:

* Respect Windows x64 ABI
* Control stack alignment manually
* Avoid compiler-generated patterns

### • Buffered Data Handling

Data is accumulated in memory before being written, reducing the frequency of system calls and observable behavior.

### • Basic Anti-Debug Checks

Simple checks against fields like `NtGlobalFlag` are used to detect debugging environments.

---

## 🛠 Build Instructions

Compiled using **Clang/LLVM** with flags that minimize generated metadata and runtime dependencies:

```bash
clang -nostdlib -fno-stack-protector -fno-builtin main.c \
-fomit-frame-pointer -o payload.exe \
-Wl,/entry:main -Wl,/subsystem:windows \
-lkernel32 -luser32
```

---

## 🧩 Project Structure

* `peb_walker.h`
  Functions for navigating internal Windows structures (PEB, loader lists)

* `asm_io.h`
  Functions for I/O with NtCreateFile and NtWriteFile

* `main.c`
  Input polling and processing logic (used here as a case study for low-level input handling)

---

## 🚀 Research Value

This project can help you understand:

* Why “no imports” binaries are harder to analyze
* How AV/EDR solutions detect behavior instead of just signatures
* The gap between **user-mode evasion tricks** and **modern EDR visibility**

It also highlights an important reality:

> Techniques that bypass basic antivirus solutions are often ineffective against modern EDR platforms.

---

## 📚 Intended Audience

* Reverse engineers
* Malware analysts (defensive)
* Systems programmers
* Students learning Windows internals

---

## ⚖️ License

BSD 3-Clause License

---

## 🧭 Final Note

This project is not meant to be “undetectable” or production-ready.
It is a learning tool to better understand how low-level techniques work — and why modern defenses are designed the way they are.
