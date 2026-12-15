{ SPDX-License-Identifier: GPL-3.0-only }
unit TritSession;
{$IFDEF FPC}{$MODE DELPHI}{$ENDIF}
interface
uses SysUtils, TritNative;
type
  TTritSession = class
  private
    FRoot: UTF8String;
  public
    constructor Create(const Root: UTF8String);
    function Execute(const Source: UTF8String): UTF8String;
    function Dot(const W: array of ShortInt; const X: array of LongInt): Int64;
  end;
implementation
constructor TTritSession.Create(const Root: UTF8String);
begin
  inherited Create;
  if Pos(#0, Root)<>0 then raise Exception.Create('NUL in root');
  FRoot:=Root;
  if tl_abi_version<>1 then raise Exception.Create('Unsupported Trit ABI');
end;
function TTritSession.Execute(const Source: UTF8String): UTF8String;
var Buffer: array of AnsiChar; N: NativeUInt; R: LongInt;
begin
  if Pos(#0,Source)<>0 then raise Exception.Create('NUL in source');
  SetLength(Buffer,1048577);
  N:=0;
  R:=tl_run_utf8(PAnsiChar(Source),PAnsiChar(FRoot),@Buffer[0],Length(Buffer),@N);
  if R<>0 then raise Exception.Create('TritLang execution failed: '+string(AnsiString(PAnsiChar(@Buffer[0]))));
  if (N=0) or (N>NativeUInt(Length(Buffer))) then raise Exception.Create('Invalid ABI response');
  SetString(Result,PAnsiChar(@Buffer[0]),N-1);
end;
function TTritSession.Dot(const W: array of ShortInt; const X: array of LongInt): Int64;
var WP: PTrit; XP: PInt32;
begin
  if Length(W)<>Length(X) then raise Exception.Create('Vector dimensions differ');
  WP:=nil;XP:=nil;Result:=0;
  if Length(W)>0 then begin WP:=@W[0];XP:=@X[0];end;
  if tl_dot_i8(WP,XP,Length(W),@Result)<>0 then raise Exception.Create('Native dot failed');
end;
end.
