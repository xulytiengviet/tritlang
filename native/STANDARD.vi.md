# TritLang 1.0.0-rc.1 — Candidate specification
Long Ngo · GPL-3.0 · 2026

## 1. Status and compatibility
RC, not stable 1.0. C ABI major 1 (additive), TLBC/1 unchanged; TSSA/1 and TLM1 experimental. Keep CVNSS4.0 v5 audit-safe aliases and English compatibility, .trit0 transport, JS/WinForms reference VM, Stream six serializers. Native CLI uses C99/C++17. WinForms uses .NET 10 self-contained. TLBC runtime uses no Node or .NET. Explicit source and file limits remain. See COMPILER.vi.md, cvnss/README.vi.md, STREAM.vi.md for exact legacy syntax. No promises of compatibility for formerly undefined behavior or alias name collisions.

## 2. v0.7 typed SSA / optimizer / memory
TSSA/1 is a straight-line SSA subset derived from one function and empty entry. 0..4 parameters, typed i32 domain [-2147483647,2147483647]. Nodes const,param,neg,+,-,* and return; each node has a unique numeric ID, operands reference earlier nodes. Constant folding only when representable, no folding overflow; original checking remains observable. Full DSL is dynamic typed TLBC stack VM, not general SSA; no phi placement, dominance optimizer, register allocation, GC or escape analysis. VM has logical 64 MiB retained stack/scope value quota, peak accounting, RAII, 4096 values/frame and 32 depth. Includes estimated object and variable overhead, excludes temporary copies, container capacity, shared counter map allocation, module, trace, output; not hard RSS/heap quota. Counter and IO caps separate. No OS sandbox.

## 3. v0.8 AOT codegen
`tritnative codegen module.tlbc ir|c|cpp|asm|wasm output`
AOT takes one scalar function only, no I/O, loops, control-flow, strings or user calls. Inputs int32; intermediate checked in symmetric i32 range with int64 arithmetic; returns int64 or INT64_MIN on domain/overflow. Native DSL itself is symmetric i64: compare backends only when inputs/intermediates satisfy AOT contract. C/C++ emits portable source; external C/C++ compiler required to produce machine code. ASM emits GNU x86-64 SysV ELF, not Windows ABI/ARM assembly. WASM emits binary module with export tl_aot and no imports; independent Node WebAssembly test in CI. No JIT.

## 4. v0.9 kernel/tensor/model/profile
Packed trits unchanged 00=-1,01=0,10=1,11 invalid, low bits first. SSE2 compiled x86-64 (architectural baseline), scalar fallback x86/ARM64; no AVX2/NEON yet. SIMD accumulation sign-extends int32 into int64 before subtract; validates weights. Kernel flags bit0 SSE2. tl_dot_simd is separate from packed dot. TLM1 model format: 4 bytes ASCII TLM1, rows u32 LE, cols u32 LE, then rows * ceil(cols/4) packed bytes, each row tail padding 0. No bias/scales/activation/tokenizer/multi-layer, no ONNX/GGUF or trained model. Input batch-major int32 shape [batch,cols], output int64 [batch,rows]; limits rows 4096, total weights 1048576, batch 1024, each input/output <=1048576, batch*weights <=16777216. Model validated on each call; no persistent model object. Inference unpacks one row and uses SIMD/fallback. Example generate with python native/examples/make_model.py demo.tlm; tritnative model demo.tlm 5,3,2. Demo weights hand-authored.
Profile: tritnative profile file.tlbc → JSON counts, elapsed_ns, retained_peak_bytes. Trace: tritnative trace file.tlbc [line] → first 4096 events, source line, function index, pc, stack height. Stops before first matching instruction. No file capability in profile/trace; no resume, interactive inspection, debugger protocol, source-level step over/out. Execution errors return failure; not an interactive debugger.

## 5. SDK
See trit_native.h authoritative signatures and bounds; compile/codegen pure size queries, module handle immutable reusable after verification, release once with tl_module_free. No overlapping caller buffers; no freeing module during run. Run calls can have side effects; do not retry for resize. Error buffers NUL terminated on normal caught exception if capacity>0; do not assume content on invalid args. No thread-safety guarantee beyond independent sessions (shared roots can race).
Build/install:
    cmake -S native -B build-native -DCMAKE_BUILD_TYPE=Release
    cmake --build build-native --config Release
    ctest --test-dir build-native -C Release --output-on-failure
    cmake --install build-native --config Release --prefix sdk
External CMake: find_package(TritLang 1 CONFIG REQUIRED); target_link_libraries(app PRIVATE TritLang::tritnative). Pascal declarations in native/pascal, Linux FPC smoke; Delphi compiler not verified. No absolute claim about Windows support/AV reputation; releases unsigned.

## 6. Test gates and stable blockers
Native CTest (regression, malformed TLBC, CVNSS, six exporters, large records, SSA, AOT, memory quota, model, SIMD parity, reusable module, trace), Linux C/C++/ASM link/run, Node WASM execute, external SDK consumer, FPC, Windows x86/x64/ARM64 installer audits. Microbenchmark trit_bench emits measured scalar/simd/packed ms and checksum; no speed threshold, no speedup claim, not real model or workload. Stream benchmark separate. RC release marked prerelease and gated by Linux + Windows build/install. Stable blockers: full typed CFG SSA and phi, native codegen across full DSL/ABI targets, memory hard quota/sandbox, interactive debugger, tensor graph/multi-layer loaders, ARM SIMD, cross-platform performance baseline, broader malformed input fuzzing and sanitizers, compatibility freeze and independent Delphi audit. Do not label stable until these goals are scoped and independently tested.
