program Smoke;
{$IFDEF FPC}{$MODE DELPHI}{$ENDIF}
uses TritNative;
var W: array[0..2] of ShortInt; X: array[0..2] of LongInt; Y: Int64;
    Buffer: array[0..1023] of AnsiChar; Needed: NativeUInt; Source: UTF8String;
begin
  W[0]:=1; W[1]:=0; W[2]:=-1; X[0]:=5; X[1]:=3; X[2]:=2;
  if tl_abi_version<>1 then Halt(1);
  if tl_dot_i8(@W[0],@X[0],3,@Y)<>0 then Halt(2);
  if Y<>3 then Halt(3);
  Source:='print dot(vec(1,0,-1),vec(5,3,2));';
  if tl_run_utf8(PAnsiChar(Source),nil,@Buffer[0],SizeOf(Buffer),@Needed)<>0 then Halt(4);
  if (Needed<>3) or (Buffer[0]<>'3') or (Buffer[1]<>#10) then Halt(5);
  WriteLn('PASS Pascal C ABI');
end.
