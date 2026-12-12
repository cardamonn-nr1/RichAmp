Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "Sections.nsh"
!include "WinMessages.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
Name "Winamp Music Presence"
OutFile "WinampMusicPresence-Setup-NSIS-v2.12.exe"
InstallDir "$PROGRAMFILES32\Winamp"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ShowInstDetails show
ShowUninstDetails show
BrandingText "Winamp Music Presence - UNOFFICIAL"
VIProductVersion "2.12.0.0"
VIAddVersionKey "ProductName" "Winamp Music Presence (Unofficial)"
VIAddVersionKey "FileDescription" "Winamp Music Presence Setup"
VIAddVersionKey "FileVersion" "2.12.0.0"
VIAddVersionKey "ProductVersion" "2.12"
VIAddVersionKey "LegalCopyright" "Unofficial community project"
!define APPKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\WinampMusicPresence"
!define MAINTDIR "$LOCALAPPDATA\WinampMusicPresenceSetup"
!define BUNDLED 212
Var Version
Var VersionArg
Var Optional
Var Result
Var RegisteredRoot
Var Probe
Var ModeText
!define MUI_ABORTWARNING
!define MUI_UNABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Winamp Music Presence Setup"
!define MUI_WELCOMEPAGE_TEXT "Install, update or remove the unofficial Discord music status plug-in for Winamp.$\r$\n$\r$\nClose Winamp before continuing."
!insertmacro MUI_PAGE_WELCOME
!define MUI_DIRECTORYPAGE_TEXT_TOP "Select the folder containing the 32-bit winamp.exe and its Plugins folder. Setup will check the installed plug-in version."
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE ValidateDirectory
!insertmacro MUI_PAGE_DIRECTORY
!define MUI_PAGE_CUSTOMFUNCTION_PRE SkipRemovalLicense
!insertmacro MUI_PAGE_LICENSE "privacy.txt"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW ComponentMode
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Setup finished"
!define MUI_FINISHPAGE_TEXT "Review the installation details for any warnings."
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_WELCOME
!define MUI_UNCONFIRMPAGE_TEXT_TOP "Remove only Winamp Music Presence and its local data. Winamp and its other plug-ins will remain installed."
!define MUI_UNCONFIRMPAGE_TEXT_LOCATION "Selected Winamp installation:"
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_COMPONENTS
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

!macro ExtractHelper
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File /oname=Maintenance.exe "Maintenance.exe"
!macroend

Function .onInit
  SetShellVarContext current
  SetRegView 32
  !insertmacro ExtractHelper
  ReadRegStr $RegisteredRoot HKCU "${APPKEY}" "WinampRoot"
  ${If} $RegisteredRoot != ""
    StrCpy $INSTDIR $RegisteredRoot
  ${Else}
    ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\winamp.exe" ""
    ${If} $0 == ""
      ReadRegStr $0 HKCU "Software\Microsoft\Windows\CurrentVersion\App Paths\winamp.exe" ""
    ${EndIf}
    ${If} $0 != ""
      ${GetParent} "$0" $INSTDIR
    ${Else}
      ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Winamp" "InstallLocation"
      ${If} $0 != ""
        StrCpy $INSTDIR $0
      ${ElseIfNot} ${FileExists} "$INSTDIR\winamp.exe"
        ${If} ${FileExists} "$LOCALAPPDATA\Programs\Winamp\winamp.exe"
          StrCpy $INSTDIR "$LOCALAPPDATA\Programs\Winamp"
        ${EndIf}
      ${EndIf}
    ${EndIf}
  ${EndIf}
FunctionEnd

!macro RunOperation UnPrefix
  SectionGetFlags 1 $0
  IntOp $Optional $0 & ${SF_SELECTED}
  ClearErrors
  ExecWait '"$PLUGINSDIR\Maintenance.exe" --reg-safe' $Result
  ${If} ${Errors}
  ${OrIf} $Result != 0
    MessageBox MB_ICONSTOP "The setup data folder is not safe to use. No changes were made."
    SetErrorLevel 1
    Abort
  ${EndIf}
  ${If} $Version == ${BUNDLED}
    ${If} $Optional == 1
      MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "Remove Winamp Music Presence and its local data, and also remove SongRec and its installation files? Winamp itself will remain installed." IDYES +3
      SetErrorLevel 1
      Abort
    ${Else}
      MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "Remove Winamp Music Presence and its local data? Winamp itself will remain installed." IDYES +3
      SetErrorLevel 1
      Abort
    ${EndIf}
    DetailPrint "Removing plug-in and its local data..."
    ${If} $Optional == 1
      DetailPrint "SongRec removal also selected. Its own uninstaller may open."
    ${EndIf}
    ClearErrors
    ExecWait '"$PLUGINSDIR\Maintenance.exe" --uninstall "$INSTDIR" "$VersionArg" "$Optional"' $Result
  ${Else}
    DetailPrint "Installing or updating the plug-in..."
    ${If} $Optional == 1
      DetailPrint "Checking SongRec; downloading and verifying the official installer if needed. This may take a few minutes."
    ${EndIf}
    ClearErrors
    ExecWait '"$PLUGINSDIR\Maintenance.exe" --install "$INSTDIR" "$VersionArg" "$Optional"' $Result
  ${EndIf}
  ${If} ${Errors}
  ${OrIf} $Result == 1
  ${OrIf} $Result == 2
  ${OrIf} $Result == 3
  ${OrIf} $Result == 4
  ${OrIf} $Result == 22
    DetailPrint "Operation incomplete (code $Result)."
    MessageBox MB_ICONSTOP "Setup could not complete the operation. Close Winamp, check folder permissions and try again. Some changes may already have been made."
    SetErrorLevel 1
    Abort
  ${ElseIf} $Result != 0
  ${AndIf} $Result != 20
  ${AndIf} $Result != 21
    MessageBox MB_ICONSTOP "Unexpected maintenance result ($Result)."
    SetErrorLevel 1
    Abort
  ${EndIf}
!macroend

!macro RemoveRegistration
  ReadRegStr $0 HKCU "${APPKEY}" "WinampRoot"
  ${If} $0 == $INSTDIR
    ClearErrors
    Delete "${MAINTDIR}\Uninstall.exe"
    ${If} ${FileExists} "${MAINTDIR}\Uninstall.exe"
      DetailPrint "Uninstaller file could not be removed."
      SetErrorLevel 1
      Abort
    ${EndIf}
    RMDir "${MAINTDIR}"
    ClearErrors
    DeleteRegKey HKCU "${APPKEY}"
    ${If} ${Errors}
      DetailPrint "Installed Apps entry could not be removed."
      SetErrorLevel 1
      Abort
    ${EndIf}
  ${EndIf}
!macroend

Section "Winamp Music Presence (required)" SEC_MAIN
  SectionIn RO
  !insertmacro RunOperation ""
  ${If} $Version == ${BUNDLED}
    !insertmacro RemoveRegistration
    ${If} $Result == 20
      MessageBox MB_ICONEXCLAMATION "The plug-in was removed, but SongRec removal was cancelled or could not be verified. Use Windows Installed Apps if needed."
      SetErrorLevel 1
    ${EndIf}
  ${Else}
    ${If} $Result == 21
      MessageBox MB_YESNO|MB_ICONQUESTION "SongRec could not be located automatically. Select its installed executable now?" IDNO no_browse
      nsDialogs::SelectFileDialog open "" "SongRec executable|songrec.exe|"
      Pop $0
      ${If} $0 != ""
      ${AndIf} $0 != "error"
        ClearErrors
        ExecWait '"$PLUGINSDIR\Maintenance.exe" --song-path "$INSTDIR" "$0"' $Result
        ${If} ${Errors}
          StrCpy $Result 20
        ${EndIf}
      ${EndIf}
      no_browse:
    ${EndIf}
    ${If} $Result != 0
      DetailPrint "SongRec was not configured. Set its path in Winamp preferences later."
      MessageBox MB_ICONEXCLAMATION "The plug-in was installed, but optional SongRec setup or configuration was incomplete."
    ${EndIf}
    ClearErrors
    CreateDirectory "${MAINTDIR}"
    WriteUninstaller "${MAINTDIR}\Uninstall.exe"
    ${If} ${Errors}
      MessageBox MB_ICONSTOP "Plug-in installed, but the uninstaller could not be saved."
      SetErrorLevel 1
      Abort
    ${EndIf}
    ClearErrors
    WriteRegStr HKCU "${APPKEY}" "DisplayName" "Winamp Music Presence (Unofficial)"
    WriteRegStr HKCU "${APPKEY}" "DisplayVersion" "2.12"
    WriteRegStr HKCU "${APPKEY}" "Publisher" "Unofficial community project"
    WriteRegStr HKCU "${APPKEY}" "WinampRoot" "$INSTDIR"
    WriteRegStr HKCU "${APPKEY}" "InstallLocation" "$INSTDIR\Plugins"
    WriteRegStr HKCU "${APPKEY}" "UninstallString" '$\"${MAINTDIR}\Uninstall.exe$\"'
    WriteRegDWORD HKCU "${APPKEY}" "NoModify" 1
    WriteRegDWORD HKCU "${APPKEY}" "NoRepair" 1
    WriteRegDWORD HKCU "${APPKEY}" "EstimatedSize" 350
    ${If} ${Errors}
      MessageBox MB_ICONSTOP "Plug-in installed, but Windows Installed Apps registration was incomplete."
      SetErrorLevel 1
      Abort
    ${EndIf}
  ${EndIf}
  DetailPrint "Winamp itself was not modified or uninstalled."
SectionEnd

Section /o "Install SongRec (optional)" SEC_SONG
SectionEnd

Function un.onInit
  SetShellVarContext current
  SetRegView 32
  !insertmacro ExtractHelper
  ReadRegStr $INSTDIR HKCU "${APPKEY}" "WinampRoot"
  ${If} $INSTDIR == ""
    MessageBox MB_ICONSTOP "No registered Winamp Music Presence installation was found."
    Abort
  ${EndIf}
  ClearErrors
  ExecWait '"$PLUGINSDIR\Maintenance.exe" --probe "$INSTDIR"' $Version
  ${If} ${Errors}
  ${OrIf} $Version != ${BUNDLED}
    MessageBox MB_ICONSTOP "This uninstaller is only for plug-in version 2.12. Use the matching Setup for other versions."
    Abort
  ${EndIf}
  IntFmt $VersionArg "%03d" $Version
FunctionEnd

Section "un.Winamp Music Presence (required)" UN_SEC_MAIN
  SectionIn RO
  !insertmacro RunOperation "UN_"
  !insertmacro RemoveRegistration
  ${If} $Result == 20
    MessageBox MB_ICONEXCLAMATION "The plug-in was removed, but SongRec removal was cancelled or could not be verified. Use Windows Installed Apps if needed."
    SetErrorLevel 1
  ${EndIf}
  DetailPrint "Winamp itself was not removed."
SectionEnd
Section /o "un.Also uninstall SongRec" UN_SEC_SONG
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_MAIN} "Unofficial Discord music status plug-in."
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SONG} "Identifies songs using audio fingerprinting. Optional separate installation or removal."
!insertmacro MUI_FUNCTION_DESCRIPTION_END
!insertmacro MUI_UNFUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${UN_SEC_MAIN} "Remove only the plug-in, settings, cache and logs."
  !insertmacro MUI_DESCRIPTION_TEXT ${UN_SEC_SONG} "Remove the separate SongRec application."
!insertmacro MUI_UNFUNCTION_DESCRIPTION_END

Function ValidateDirectory
  GetFullPathName $INSTDIR "$INSTDIR"
  ClearErrors
  ExecWait '"$PLUGINSDIR\Maintenance.exe" --probe "$INSTDIR"' $Version
  ${If} ${Errors}
  ${OrIf} $Version == 254
    MessageBox MB_ICONSTOP "Select a valid 32-bit Winamp installation."
    Abort
  ${ElseIf} $Version == 255
  ${OrIf} $Version > ${BUNDLED}
    MessageBox MB_ICONSTOP "An unknown, modified or newer plug-in is installed. Setup will not overwrite or remove it."
    Abort
  ${EndIf}
  ${If} $RegisteredRoot != ""
  ${AndIf} $RegisteredRoot != $INSTDIR
    ClearErrors
    ExecWait '"$PLUGINSDIR\Maintenance.exe" --probe "$RegisteredRoot"' $Probe
    ${If} ${Errors}
    ${OrIf} $Probe != 0
      MessageBox MB_ICONSTOP "A different Winamp installation is already registered for this user. Select that installation first."
      Abort
    ${EndIf}
  ${EndIf}
  IntFmt $VersionArg "%03d" $Version
  ${If} $Version == ${BUNDLED}
    SectionSetText ${SEC_MAIN} "Remove Winamp Music Presence and its data"
    SectionSetText ${SEC_SONG} "Also uninstall SongRec"
    StrCpy $ModeText "Uninstall"
  ${ElseIf} $Version == 0
    SectionSetText ${SEC_MAIN} "Winamp Music Presence (required)"
    SectionSetText ${SEC_SONG} "Install SongRec (optional)"
    StrCpy $ModeText "Install"
  ${Else}
    SectionSetText ${SEC_MAIN} "Update Winamp Music Presence (keep settings)"
    SectionSetText ${SEC_SONG} "Install SongRec (optional)"
    StrCpy $ModeText "Update"
  ${EndIf}
  !insertmacro UnselectSection ${SEC_SONG}
FunctionEnd

Function SkipRemovalLicense
  ${If} $Version == ${BUNDLED}
    Abort
  ${EndIf}
FunctionEnd

Function ComponentMode
  ${If} $Version == ${BUNDLED}
    !insertmacro MUI_HEADER_TEXT "Uninstall components" "Winamp itself will remain installed."
    SendMessage $HWNDPARENT ${WM_SETTEXT} 0 "STR:Winamp Music Presence Uninstall"
  ${ElseIf} $Version > 0
    !insertmacro MUI_HEADER_TEXT "Update components" "Your existing settings and cache will be kept."
    SendMessage $HWNDPARENT ${WM_SETTEXT} 0 "STR:Winamp Music Presence Update"
  ${Else}
    !insertmacro MUI_HEADER_TEXT "Select components" "Choose the components to install."
    SendMessage $HWNDPARENT ${WM_SETTEXT} 0 "STR:Winamp Music Presence Setup"
  ${EndIf}
  GetDlgItem $0 $HWNDPARENT 1
  SendMessage $0 ${WM_SETTEXT} 0 "STR:$ModeText"
FunctionEnd

