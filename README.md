# SnoopForge

On-device native code: compile and hot-swap on a jailed iPhone, no computer.

This is **stage 0** — the smallest possible proof that your phone will run
machine code that was created at runtime. Everything else (an on-device C
compiler, live function hot-swap) builds on this working first.

## What it does right now

The app writes two hand-assembled ARM64 instructions into fresh memory,
marks that memory executable, and jumps into it to compute `a + b`.

- If the **Result** turns green and matches `a + b`, your JIT execution path
  works and the whole plan is viable.
- The **JIT path** line tells you *which* method succeeded. That tells us how
  to set up the real compiler stage, so note what it says on your 15 Pro Max
  under LiveContainer:
  - `MAP_JIT + write-protect toggle`
  - `RWX mmap`
  - `mmap RW → mprotect RX`
  - `failed` — JIT isn't active in this process

## Build

Pushing to `main` builds an **unsigned IPA** and publishes it to **Releases**
(Intel runner, device SDK, no simulator). Grab the IPA from Releases and run it
through LiveContainer with JIT enabled.

The Xcode project is generated at build time with
[XcodeGen](https://github.com/yonwoo9/XcodeGen) from `project.yml`, so there's
no `.xcodeproj` to keep in the repo. To open it locally:

```sh
brew install xcodegen
xcodegen generate
open SnoopForge.xcodeproj
```

## Roadmap

1. **Stage 0 (this):** run runtime-written ARM64. Prove JIT exec works.
2. **Stage 1:** drop in TinyCC (ARM64 backend). Type a C function in the app,
   compile it on-device to machine code, run it, show the result.
3. **Stage 2:** resolve symbols so compiled code can call the host app's own
   functions and frameworks.
4. **Stage 3:** hot-swap — patch a live function's prologue to jump to the
   freshly compiled version. Edit code, watch a running app change.

Stages 3's hooking is the same trick CatWalk and NetLogger already use; this
project is mostly about getting the compiler and symbol plumbing in front of it.

## Layout

```
project.yml                     XcodeGen project definition
Sources/
  SnoopForgeApp.swift           app entry
  ContentView.swift             the test UI
  jitexec.c / jitexec.h         the JIT exec paths (the interesting bit)
  SnoopForge-Bridging-Header.h  exposes jitexec to Swift
.github/workflows/build.yml     build + publish IPA to Releases
```
