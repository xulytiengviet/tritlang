/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef TRIT_NATIVE_H
#define TRIT_NATIVE_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32) && defined(TRIT_BUILD_DLL)
#define TRIT_API __declspec(dllexport)
#elif defined(_WIN32) && defined(TRIT_USE_DLL)
#define TRIT_API __declspec(dllimport)
#else
#define TRIT_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* ABI v1. Return 0 success, 1 bad argument, 2 invalid trit, 3 execution error.
 * All buffers owned by caller. UTF-8; output includes NUL, needed includes NUL.
 * tl_run_utf8 executes once per call; do NOT retry a write-bearing program
 * after buffer-too-small. Use a sufficiently large buffer (1 MiB + 1).
 * root_utf8 == NULL or "" disables file access. Not an OS sandbox. */
TRIT_API uint32_t tl_abi_version(void);
#define TL_VERSION_STRING "1.0.0-rc.1"
#define TL_ABI_VERSION 1u
#define TL_BYTECODE_VERSION 1u
#define TL_RETAINED_VALUE_QUOTA (64u*1048576u)

TRIT_API int tl_dot_i8(const int8_t *w,const int32_t *x,size_t n,int64_t *out);
TRIT_API int tl_dense_i8(const int8_t *w,const int32_t *x,size_t rows,size_t cols,int64_t *out);
TRIT_API int tl_run_utf8(const char *source,const char *root_utf8,char *out,size_t capacity,size_t *needed);
/* Additive ABI v1 extensions. TLBC format version 1, little endian.
 * Compile with NULL/0 to obtain needed bytes (returns 1); compile is pure.
 * Run can have side effects; never retry a run solely to resize a buffer.
 * Diagnostic buffers are caller-owned, NUL terminated if capacity > 0. */
TRIT_API uint32_t tl_bytecode_version(void);
TRIT_API int tl_compile_utf8(const char *source,uint8_t *out,size_t capacity,size_t *needed,char *error,size_t error_cap);
TRIT_API int tl_verify_bytecode(const uint8_t *data,size_t n,char *error,size_t error_cap);
TRIT_API int tl_disasm_bytecode(const uint8_t *data,size_t n,char *out,size_t capacity,size_t *needed);
TRIT_API int tl_run_bytecode(const uint8_t *data,size_t n,const char *root,char *out,size_t capacity,size_t *needed);
TRIT_API int tl_run_reference_utf8(const char *source,const char *root,char *out,size_t capacity,size_t *needed);
/* 2-bit trit encoding: 00=-1, 01=0, 10=+1, 11=invalid; low bits first.
 * packed_len must equal ceil(n/4); unused high bits must be zero. */
TRIT_API int tl_pack_i8(const int8_t *w,size_t n,uint8_t *packed,size_t packed_len);
TRIT_API int tl_dot_packed(const uint8_t *packed,size_t packed_len,const int32_t *x,size_t n,int64_t *out);
/* v0.7/v0.8 scalar SSA AOT (target ir,c,cpp,asm,wasm). Pure size query.
 * AOT export tl_aot takes 0..4 int32 params, returns int64; INT64_MIN error.
 * ASM target x86-64 SysV ELF only. WASM binary exports tl_aot. */
TRIT_API int tl_codegen_bytecode(const uint8_t *data,size_t n,const char *target,uint8_t *out,size_t cap,size_t *needed,char *error,size_t error_cap);
/* Profile/trace uses no filesystem capability; breakpoint stops before line.
 * JSON result, trace_limit<=4096. No resume in this API. */
TRIT_API int tl_profile_bytecode(const uint8_t *data,size_t n,uint32_t trace_limit,uint32_t break_line,char *out,size_t cap,size_t *needed);
/* bit 0: SSE2 compiled on x86-64; scalar fallback elsewhere. */
TRIT_API uint32_t tl_kernel_features(void);
TRIT_API int tl_dot_simd(const int8_t *w,const int32_t *x,size_t n,int64_t *out);
/* TLM1 single-layer dense model; caller owns input and output, no overlap.
 * shape validates every packed trit; infer batch-major output (batch, rows). */
TRIT_API int tl_model_shape(const uint8_t *data,size_t n,uint32_t *rows,uint32_t *cols);
TRIT_API int tl_model_infer(const uint8_t *data,size_t n,const int32_t *x,size_t xn,size_t batch,int64_t *out,size_t on);
/* Opaque immutable verified module; ownership release with tl_module_free.
 * Runs use separate VM instance; never free while a run is active. */
typedef struct tl_module tl_module;
TRIT_API int tl_module_load(const uint8_t *data,size_t n,tl_module **out,char *error,size_t error_cap);
TRIT_API void tl_module_free(tl_module *module);
TRIT_API int tl_module_run(const tl_module *module,const char *root,char *out,size_t cap,size_t *needed);
#ifdef __cplusplus
}
#endif
#endif
