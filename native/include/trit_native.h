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
#ifdef __cplusplus
}
#endif
#endif
