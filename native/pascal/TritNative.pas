{ SPDX-License-Identifier: GPL-3.0-only }
unit TritNative;
{$IFDEF FPC}{$MODE DELPHI}{$ENDIF}
interface
type
  PTrit = ^ShortInt;
  PInt32 = ^LongInt;
  PInt64 = ^Int64;
  PSize = ^NativeUInt;
const
{$IFDEF MSWINDOWS}
  TritLib = 'tritnative.dll';
{$ELSE}
  {$IFDEF DARWIN}
  TritLib = 'libtritnative.dylib';
  {$ELSE}
  TritLib = 'libtritnative.so';
  {$ENDIF}
{$ENDIF}
function tl_abi_version: LongWord; cdecl; external TritLib;
function tl_dot_i8(W: PTrit; X: PInt32; N: NativeUInt; Output: PInt64): LongInt; cdecl; external TritLib;
function tl_dense_i8(W: PTrit; X: PInt32; Rows, Cols: NativeUInt; Output: PInt64): LongInt; cdecl; external TritLib;
function tl_run_utf8(Source, Root, Output: PAnsiChar; Capacity: NativeUInt; Needed: PSize): LongInt; cdecl; external TritLib;
function tl_bytecode_version: LongWord; cdecl; external TritLib;
function tl_compile_utf8(Source: PAnsiChar; Output: PByte; Capacity: NativeUInt; Needed: PSize; Error: PAnsiChar; ErrorCapacity: NativeUInt): LongInt; cdecl; external TritLib;
function tl_verify_bytecode(Data: PByte; N: NativeUInt; Error: PAnsiChar; ErrorCapacity: NativeUInt): LongInt; cdecl; external TritLib;
function tl_run_bytecode(Data: PByte; N: NativeUInt; Root, Output: PAnsiChar; Capacity: NativeUInt; Needed: PSize): LongInt; cdecl; external TritLib;
function tl_pack_i8(W: PTrit; N: NativeUInt; PackedData: PByte; PackedLength: NativeUInt): LongInt; cdecl; external TritLib;
function tl_dot_packed(PackedData: PByte; PackedLength: NativeUInt; X: PInt32; N: NativeUInt; Output: PInt64): LongInt; cdecl; external TritLib;
function tl_codegen_bytecode(Data: PByte; N: NativeUInt; Target: PAnsiChar; Output: PByte; Cap: NativeUInt; Needed: PSize; Error: PAnsiChar; ErrorCap: NativeUInt): LongInt; cdecl; external TritLib;
function tl_profile_bytecode(Data: PByte; N: NativeUInt; TraceLimit, BreakLine: LongWord; Output: PAnsiChar; Cap: NativeUInt; Needed: PSize): LongInt; cdecl; external TritLib;
function tl_kernel_features: LongWord; cdecl; external TritLib;
function tl_dot_simd(W: PTrit; X: PInt32; N: NativeUInt; Output: PInt64): LongInt; cdecl; external TritLib;
function tl_model_shape(Data: PByte; N: NativeUInt; Rows, Cols: PLongWord): LongInt; cdecl; external TritLib;
function tl_model_infer(Data: PByte; N: NativeUInt; X: PInt32; XN, Batch: NativeUInt; Output: PInt64; ONCount: NativeUInt): LongInt; cdecl; external TritLib;
function tl_module_load(Data: PByte; N: NativeUInt; var Module: Pointer; Error: PAnsiChar; ErrorCap: NativeUInt): LongInt; cdecl; external TritLib;
procedure tl_module_free(Module: Pointer); cdecl; external TritLib;
function tl_module_run(Module: Pointer; Root, Output: PAnsiChar; Cap: NativeUInt; Needed: PSize): LongInt; cdecl; external TritLib;
implementation
end.
