const
  RuntimeFile = '{#RuntimeFile}';
  DriverFile = '{#BusFile}';
  RuntimePin = '724C844F104F7B06B2966E7FC5CF053C21D022565B0BB8DEFF5F6FD35C673A19';
  DriverPin = '89220A7865076B342892F98865F3499FB7C4CFD673159E89D352C360FD014C6A';
var
  ComponentsPage: TInputOptionWizardPage;
  RestartSuggested, RuntimeDone, DriverDone: Boolean;

function VersionSupported(MS, LS: Cardinal): Boolean;
begin
  { Major 4, minor 1, build 327. Match the check in the desktop app. }
  Result := (MS > 262145) or ((MS = 262145) and ((LS shr 16) >= 327));
end;

function RuntimePresent: Boolean;
var
  MS, LS: Cardinal;
begin
#ifdef SetupTest
  Result := RuntimeDone or (Pos('G', ExpandConstant('{param:READY|}')) > 0);
#else
  Result := GetVersionNumbers(ExpandConstant('{sys}\GameInputRedist.dll'), MS, LS) and
            VersionSupported(MS, LS);
#endif
end;

function DriverPresent: Boolean;
begin
#ifdef SetupTest
  Result := DriverDone or (Pos('V', ExpandConstant('{param:READY|}')) > 0);
#else
  Result := RegKeyExists(HKLM64, 'SYSTEM\CurrentControlSet\Services\ViGEmBus');
#endif
end;

function DeveloperEnabled: Boolean;
var
  Value: Cardinal;
begin
#ifdef SetupTest
  Result := Pos('D', ExpandConstant('{param:READY|}')) > 0;
#else
  Result := RegQueryDWordValue(HKLM64,
    'SOFTWARE\Microsoft\Windows\CurrentVersion\AppModelUnlock',
    'AllowDevelopmentWithoutDevLicense', Value) and (Value = 1);
#endif
end;

function OfferSettings: Boolean;
begin
  Result := not DeveloperEnabled;
end;

function CanOpenBridge: Boolean;
begin
  Result := not RestartSuggested;
end;

function OnOff(Flag: Boolean): String;
begin
  if Flag then Result := 'on' else Result := 'off';
end;

function ExtractChecked(const Name, Expected: String): String;
begin
  Result := ExpandConstant('{tmp}\') + Name;
  if not FileExists(Result) then ExtractTemporaryFile(Name);
  if CompareText(GetSHA256OfFile(Result), Expected) <> 0 then
    RaiseException('The integrity check failed for ' + Name + '. Get a fresh setup file.');
  Log('Verified SHA-256 of ' + Name + ' ' + Expected);
end;

function VerifyOnly: Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/VERIFYONLY') = 0 then Result := True;
end;

function InitializeSetup: Boolean;
begin
  Result := not VerifyOnly;
  if not Result then begin
    { A read-only packaging check always stops before the installation wizard. }
    Log('Read-only verification. No installation requested.');
    try
      ExtractChecked(RuntimeFile, RuntimePin);
      ExtractChecked(DriverFile, DriverPin);
      ExtractChecked('{#DesktopExe}', '{#DesktopHash}');
      Log('Detected GameInput=' + OnOff(RuntimePresent) + ' ViGEmBus=' +
          OnOff(DriverPresent) + ' DeveloperMode=' + OnOff(DeveloperEnabled));
      Log('RIFFMASTER_PACKAGE_VERIFIED');
    except
      Log('RIFFMASTER_PACKAGE_INVALID ' + GetExceptionMessage);
    end;
  end;
end;

procedure InitializeWizard;
var
  ReadyG, ReadyV: Boolean;
  DeveloperNote, Info: String;
begin
  ReadyG := RuntimePresent;
  ReadyV := DriverPresent;
  if DeveloperEnabled then
    DeveloperNote := 'Developer Mode is already enabled.'
  else
    DeveloperNote := 'Developer Mode is off. You can open Windows Settings after setup.';
  if ReadyG and ReadyV then
    Info := 'Both Windows components are already installed. Select Next to install just the bridge.'
  else if ReadyG then
    Info := 'Select ViGEmBus if you accept installing a retired driver for all users. Windows will ask for approval.'
  else if ReadyV then
    Info := 'Select GameInput to install the shared Microsoft runtime for all users. Windows will ask for approval.'
  else
    Info := 'For Clone Hero 1.0, select both components below. Each needs Windows approval. ' +
            'ViGEmBus is a retired driver. Leave both unchecked to install just the bridge.';
  Info := Info + #13#10#13#10 + DeveloperNote + ' Setup never changes this setting.';
  ComponentsPage := CreateInputOptionPage(wpSelectDir,
      'Windows components', 'The bridge needs both components and Developer Mode for background input.',
      Info, False, False);
  if ReadyG then ComponentsPage.Add('Microsoft GameInput is up to date. No change.')
  else ComponentsPage.Add('Install or update Microsoft GameInput to 4.1.327');
  if ReadyV then ComponentsPage.Add('ViGEmBus is already installed. No change.')
  else ComponentsPage.Add('Install ViGEmBus 1.22.0 for a virtual Xbox 360 controller');
  ComponentsPage.CheckListBox.ItemEnabled[0] := not ReadyG;
  ComponentsPage.CheckListBox.ItemEnabled[1] := not ReadyV;
  ComponentsPage.Values[0] := False;
  ComponentsPage.Values[1] := False;
#ifdef SetupTest
  ComponentsPage.Values[0] := Pos('G', ExpandConstant('{param:REQUEST|}')) > 0;
  ComponentsPage.Values[1] := Pos('V', ExpandConstant('{param:REQUEST|}')) > 0;
#endif
  Log('Components page. GameInput=' + OnOff(ReadyG) + ' ViGEmBus=' + OnOff(ReadyV) +
      ' DeveloperMode=' + OnOff(DeveloperEnabled));
end;

function WantsComponent(Index: Integer): Boolean;
begin
  Result := ComponentsPage.Values[Index] and ComponentsPage.CheckListBox.ItemEnabled[Index];
#ifndef SetupTest
  { Unattended use installs application files only. }
  if WizardSilent then Result := False;
#endif
end;

function UpdateReadyMemo(Space, NewLine, UserInfo, DirInfo, TypeInfo,
    ComponentInfo, GroupInfo, TaskInfo: String): String;
var
  Changes: String;
begin
  Changes := '';
  if WantsComponent(0) and not RuntimePresent then
    Changes := Changes + NewLine + Space + 'Microsoft GameInput 4.1.327';
  if WantsComponent(1) and not DriverPresent then
    Changes := Changes + NewLine + Space + 'ViGEmBus 1.22.0 (retired driver)';
  if Changes = '' then Changes := NewLine + Space + 'No shared components selected.';
  Result := DirInfo + NewLine + NewLine + 'Changes for all Windows users' + Changes +
    NewLine + NewLine + 'Uninstalling the bridge leaves shared components in place.' +
    NewLine + 'Developer Mode stays ' + OnOff(DeveloperEnabled) + '.';
  if TaskInfo <> '' then Result := Result + NewLine + NewLine + TaskInfo;
end;

function InvokeComponent(IsRuntime: Boolean; const Target: String; var Code: Integer): Boolean;
var
  Exe, Args: String;
begin
  if IsRuntime then begin
    Exe := ExpandConstant('{sys}\msiexec.exe');
    Args := '/i "' + Target + '" /passive /norestart';
  end else begin
    Exe := Target;
    Args := '/exenoui /qn /norestart';
  end;
#ifdef SetupTest
  { The simulation build contains no system installer calls. }
  if IsRuntime then begin
    Code := StrToIntDef(ExpandConstant('{param:RUNTIMERC|0}'), -1);
    Log('SIMULATED_GAMEINPUT ' + IntToStr(Code));
  end else begin
    Code := StrToIntDef(ExpandConstant('{param:DRIVERRC|0}'), -1);
    Log('SIMULATED_VIGEMBUS ' + IntToStr(Code));
  end;
  Result := Code <> 1223;
#else
  Result := ShellExec('runas', Exe, Args, ExpandConstant('{sys}'), SW_SHOWNORMAL,
                      ewWaitUntilTerminated, Code);
#endif
end;

function InstallOne(IsRuntime: Boolean): String;
var
  Code: Integer;
  Name, Path: String;
  Started, Found: Boolean;
begin
  Result := '';
  if IsRuntime then begin
    if RuntimePresent or RuntimeDone then exit;
    Name := 'Microsoft GameInput';
    Path := ExtractChecked(RuntimeFile, RuntimePin);
  end else begin
    if DriverPresent or DriverDone then exit;
    Name := 'ViGEmBus';
    Path := ExtractChecked(DriverFile, DriverPin);
  end;
  Log('Requesting Windows approval for ' + Name);
  WizardForm.PreparingLabel.Caption := 'Installing ' + Name + '. Check for a Windows prompt.';
  Code := 0;
  Started := InvokeComponent(IsRuntime, Path, Code);
  Log(Name + ' result ' + IntToStr(Code));
  if (Code = 1223) or (Code = 1602) then begin
    Result := Name + ' was cancelled. Retry or go back to install just the bridge.';
    exit;
  end;
  if (not Started) or ((Code <> 0) and (Code <> 3010) and (Code <> 1641)) then begin
    Result := Name + ' could not finish (Windows code ' + IntToStr(Code) +
              '). Close other installers and retry, or go back to skip this component.';
    exit;
  end;
  if (Code = 3010) or (Code = 1641) then RestartSuggested := True;
#ifdef SetupTest
  if ExpandConstant('{param:UNDETECTED|0}') = '0' then begin
    if IsRuntime then RuntimeDone := True else DriverDone := True;
  end;
#endif
  if IsRuntime then Found := RuntimePresent else Found := DriverPresent;
  if not Found and (Code = 0) then begin
    Result := Name + ' finished, but Windows has not reported it as installed. ' +
              'Restart Windows and run setup again, or go back to skip this component.';
    exit;
  end;
  if IsRuntime then RuntimeDone := True else DriverDone := True;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  try
    if WantsComponent(0) then Result := InstallOne(True);
    if (Result = '') and WantsComponent(1) then Result := InstallOne(False);
  except
    Result := GetExceptionMessage;
  end;
  if Result <> '' then Log('SETUP_STOP ' + Result)
  else Log('SHARED_COMPONENTS_COMPLETE reboot=' + OnOff(RestartSuggested));
end;

procedure CurPageChanged(CurPageID: Integer);
var
  Hint: String;
  NextTop, Offset: Integer;
begin
  if CurPageID = wpFinished then begin
    if RestartSuggested then
      Hint := 'Restart Windows when convenient before starting the bridge.'
    else if not RuntimePresent or not DriverPresent then
      Hint := 'A shared component is missing. Run setup again to add it before playing.'
    else if not DeveloperEnabled then
      Hint := 'Review Developer Mode in Windows Settings before starting the bridge.'
    else
      Hint := 'Plug in your Xbox receiver and press Start bridge. In Clone Hero 1.0, press Menu.';
    WizardForm.FinishedLabel.Caption := 'Open Riffmaster Bridge from the Start menu.' + #13#10#13#10 + Hint;
    WizardForm.FinishedLabel.AdjustHeight;
    NextTop := WizardForm.FinishedLabel.Top + WizardForm.FinishedLabel.Height + ScaleY(10);
    Offset := NextTop - WizardForm.RunList.Top;
    if Offset > 0 then begin
      WizardForm.RunList.Height := WizardForm.RunList.Height - Offset;
      WizardForm.RunList.Top := NextTop;
    end;
  end;
end;

#ifdef SetupTest
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssInstall then begin
    if VersionSupported(262145, 326 shl 16) or VersionSupported(262144, 65535) or
       not VersionSupported(262145, 327 shl 16) or not VersionSupported(262146, 0) or
       not VersionSupported(327680, 0) then RaiseException('Runtime version test failed.');
    Log('VERSION_CHECKS_PASSED');
  end;
end;
#endif
