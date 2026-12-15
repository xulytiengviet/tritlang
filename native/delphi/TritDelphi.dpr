{ SPDX-License-Identifier: GPL-3.0-only }
program TritDelphi;
uses
  System.SysUtils, System.Classes, Vcl.Forms, Vcl.Controls, Vcl.StdCtrls,
  Vcl.ExtCtrls, Vcl.Graphics, Vcl.Dialogs, TritNative, TritSession;
type
  TStudio = class(TForm)
  private
    Source, Output: TMemo;
    RunButton, OpenButton: TButton;
    Root: string;
    procedure RunCode(Sender: TObject);
    procedure OpenCode(Sender: TObject);
  public
    constructor Create(AOwner: TComponent); override;
  end;
constructor TStudio.Create(AOwner: TComponent);
var Bar: TPanel; Split: TSplitter;
begin
  inherited CreateNew(AOwner);
  Caption:='-0+ TritLang Native'; Width:=1000; Height:=700; Position:=poScreenCenter;
  Color:=$00271305;
  Bar:=TPanel.Create(Self);Bar.Parent:=Self;Bar.Align:=alTop;Bar.Height:=44;
  RunButton:=TButton.Create(Self);RunButton.Parent:=Bar;RunButton.Caption:='Run';RunButton.Left:=8;RunButton.Top:=7;RunButton.OnClick:=RunCode;
  OpenButton:=TButton.Create(Self);OpenButton.Parent:=Bar;OpenButton.Caption:='Open';OpenButton.Left:=100;OpenButton.Top:=7;OpenButton.OnClick:=OpenCode;
  Output:=TMemo.Create(Self);Output.Parent:=Self;Output.Align:=alBottom;Output.Height:=220;Output.ReadOnly:=True;Output.ScrollBars:=ssBoth;Output.WordWrap:=False;
  Split:=TSplitter.Create(Self);Split.Parent:=Self;Split.Align:=alBottom;
  Source:=TMemo.Create(Self);Source.Parent:=Self;Source.Align:=alClient;Source.ScrollBars:=ssBoth;Source.WordWrap:=False;
  Source.Color:=$00271305;Source.Font.Color:=$00EEEFDF;Source.Font.Name:='Consolas';Source.Font.Size:=12;
  Output.Color:=$00271305;Output.Font.Color:=$00BCF06C;Output.Font.Name:='Consolas';Output.Font.Size:=12;
  Source.Text:='fn f(x) { return x*2; }'+sLineBreak+'print f(21);'+sLineBreak+'print dot(vec(1,0,-1),vec(5,3,2));';
end;
procedure TStudio.RunCode(Sender: TObject);
var Session: TTritSession;
begin
  try
    Session:=TTritSession.Create(UTF8String(Root));
    try Output.Text:=string(Session.Execute(UTF8String(Source.Text))); finally Session.Free; end;
  except on E: Exception do Output.Text:='ERROR: '+E.Message; end;
end;
procedure TStudio.OpenCode(Sender: TObject);
var D: TOpenDialog;
begin
  D:=TOpenDialog.Create(Self);
  try
    D.Filter:='TritLang (*.trit)|*.trit|All files|*.*';
    if D.Execute then begin
      try Source.Lines.LoadFromFile(D.FileName,TEncoding.UTF8);
        Root:='';
        if MessageDlg('Allow this script to read and WRITE files in its folder?',mtWarning,[mbYes,mbNo],0)=mrYes then Root:=ExtractFileDir(D.FileName);
      except on E: Exception do Output.Text:='ERROR: '+E.Message;end;
    end;
  finally D.Free;end;
end;
var Main: TStudio;
begin
  Application.Initialize;
  Application.MainFormOnTaskbar:=True;
  Application.CreateForm(TStudio,Main);
  Application.Run;
end.
