program Smoke;
{$IFDEF FPC}{$MODE DELPHI}{$ENDIF}
uses TritNative, TritSession;
var W: array[0..2] of ShortInt; X: array[0..2] of LongInt; Y: Int64;
    ModHandle: Pointer; Code: array of Byte; CodeLen: NativeUInt; PackedW: array[0..0] of Byte;
    Session: TTritSession; Buffer: array[0..1023] of AnsiChar; Needed: NativeUInt; Source: UTF8String;
begin
  W[0]:=1; W[1]:=0; W[2]:=-1; X[0]:=5; X[1]:=3; X[2]:=2;
  if tl_abi_version<>1 then Halt(1);
  if tl_dot_i8(@W[0],@X[0],3,@Y)<>0 then Halt(2);
  if Y<>3 then Halt(3);
  Source:='print dot(vec(1,0,-1),vec(5,3,2));';
  if tl_run_utf8(PAnsiChar(Source),nil,@Buffer[0],SizeOf(Buffer),@Needed)<>0 then Halt(4);
  if (Needed<>3) or (Buffer[0]<>'3') or (Buffer[1]<>#10) then Halt(5);
  Session:=TTritSession.Create('');
  try
    if Session.Dot(W,X)<>3 then Halt(6);
    if Session.Execute('fn f(x){return x+1;} print f(41);')<>'42'+#10 then Halt(7);
  finally Session.Free;end;
  if tl_bytecode_version<>1 then Halt(8);
  Source:='haml f(x){traz x+1;} xadb f(41);';
  if tl_compile_utf8(PAnsiChar(Source),nil,0,@CodeLen,@Buffer[0],SizeOf(Buffer))<>1 then Halt(9);
  if CodeLen=0 then Halt(10);
  SetLength(Code,CodeLen);
  if tl_compile_utf8(PAnsiChar(Source),@Code[0],Length(Code),@CodeLen,@Buffer[0],SizeOf(Buffer))<>0 then Halt(11);
  if tl_verify_bytecode(@Code[0],CodeLen,@Buffer[0],SizeOf(Buffer))<>0 then Halt(12);
  if tl_run_bytecode(@Code[0],CodeLen,nil,@Buffer[0],SizeOf(Buffer),@Needed)<>0 then Halt(13);
  if (Needed<>4) or (Buffer[0]<>'4') or (Buffer[1]<>'2') or (Buffer[2]<>#10) then Halt(14);
  if tl_pack_i8(@W[0],3,@PackedW[0],1)<>0 then Halt(15);
  if tl_dot_packed(@PackedW[0],1,@X[0],3,@Y)<>0 then Halt(16);
  if Y<>3 then Halt(17);
  ModHandle:=nil;
  if tl_module_load(@Code[0],CodeLen,ModHandle,@Buffer[0],SizeOf(Buffer))<>0 then Halt(18);
  try
    if tl_module_run(ModHandle,nil,@Buffer[0],SizeOf(Buffer),@Needed)<>0 then Halt(19);
    if (Needed<>4) or (Buffer[0]<>'4') or (Buffer[1]<>'2') then Halt(20);
  finally tl_module_free(ModHandle); end;
  WriteLn('PASS Pascal C ABI, session, compiler, VM, packed kernel and reusable module');
end.
