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
implementation
end.
