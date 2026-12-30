; Standard per-user setup and standalone launcher. No service or privileged action.
Target amd64-unicode
RequestExecutionLevel user
ManifestDPIAware true
SetCompress off
AllowSkipFiles off
SetDatablockOptimize off
CRCCheck force
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"
!define MUI_ICON "assets/studio.ico"
!define MUI_UNICON "assets/studio.ico"
!define MUI_ABORTWARNING
!define PRODUCT "PenLab 2.0.0 Beta"
!define DEFAULTROOT "$LOCALAPPDATA\Programs\PenLab Beta"
!define DEFAULTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PenLab.Beta1"
; Existing per-user installations are updated in place. These identifiers are
; for upgrade compatibility only. New installations use neutral paths.
!define LEGACYROOT "$LOCALAPPDATA\Programs\DGtizers PenLab Beta"
!define LEGACYKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\DGtizers.PenLab.Beta1"
Name "${PRODUCT}"
BrandingText "PenLab   /   2.0.0 Beta"
OutFile "${OUTPUT}"
VIProductVersion "2.0.0.0"
VIFileVersion "2.0.0.0"
VIAddVersionKey /LANG=1033 "ProductName" "${PRODUCT}"
VIAddVersionKey /LANG=1033 "ProductVersion" "2.0.0 Beta"
VIAddVersionKey /LANG=1033 "FileVersion" "2.0.0.0"
VIAddVersionKey /LANG=1033 "LegalCopyright" "PenLab contributors"
!ifdef PORTABLE
    VIAddVersionKey /LANG=1033 "FileDescription" "PenLab portable launcher"
    Caption "PenLab 2.0.0 Beta"
    AutoCloseWindow true
    ShowInstDetails nevershow
    !define MUI_PAGE_HEADER_TEXT "Opening PenLab"
    !define MUI_PAGE_HEADER_SUBTEXT "Preparing temporary application files for this session."
    !insertmacro MUI_PAGE_INSTFILES
!else
    VIAddVersionKey /LANG=1033 "FileDescription" "PenLab setup for the current user"
    InstallDir "${DEFAULTROOT}\current"
    !define MUI_WELCOMEPAGE_TITLE "Install PenLab 2.0.0 Beta"
    !define MUI_WELCOMEPAGE_TEXT "Install or repair PenLab for this Windows account. Close PenLab before continuing.$\r$\n$\r$\nSetup uses the local Programs folder. It does not install drivers or start a background service.$\r$\n$\r$\nEarlier editions and their services remain in place. If Windows Security has reported a threat, stop and contact your IT team before continuing."
    !define MUI_WELCOMEPAGE_BUTTON "Install"
    !insertmacro MUI_PAGE_WELCOME
    !insertmacro MUI_PAGE_INSTFILES
    !define MUI_FINISHPAGE_RUN "$INSTDIR\PenLab.exe"
    !define MUI_FINISHPAGE_RUN_NOTCHECKED
    !define MUI_FINISHPAGE_RUN_TEXT "Open PenLab 2.0.0 Beta"
    !insertmacro MUI_PAGE_FINISH
    !insertmacro MUI_UNPAGE_CONFIRM
    !insertmacro MUI_UNPAGE_INSTFILES
!endif
!insertmacro MUI_LANGUAGE "English"

!ifndef PORTABLE
Var InstallRoot
Var RemovalKey
!macro SetupLock
    ; Share the installer lock with earlier versions to prevent concurrent updates.
    System::Call 'kernel32::CreateMutexW(p0, i0, w "Local\DGtizers.PenLab.Beta1.Setup") p.r0 ?e'
    Pop $1
    ${If} $0 == 0
    ${OrIf} $1 == 183
        MessageBox MB_OK|MB_ICONEXCLAMATION "Setup could not start. Check whether another PenLab installation is open." /SD IDOK
        Abort
    ${EndIf}
!macroend
!macro VerifyClosed
    ${If} ${FileExists} "$INSTDIR\PenLab.exe"
        ClearErrors
        FileOpen $0 "$INSTDIR\PenLab.exe" a
        ${If} ${Errors}
            MessageBox MB_OK|MB_ICONEXCLAMATION "Close PenLab and check write access to the installation folder, then try again." /SD IDOK
            Abort
        ${EndIf}
        FileClose $0
    ${EndIf}
!macroend
!macro DeleteKnown path
    StrCpy $9 "${path}"
    !include "${MANIFEST}"
    Delete "$9\Uninstall.exe"
    RMDir "$9"
!macroend
!endif

Function .onInit
    ${IfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONSTOP "PenLab requires Windows 10 or newer." /SD IDOK
        Abort
    ${EndIf}
    !ifndef PORTABLE
        SetShellVarContext current
        !insertmacro SetupLock
        StrCpy $InstallRoot "${DEFAULTROOT}"
        StrCpy $RemovalKey "${DEFAULTKEY}"
        ${IfNot} ${FileExists} "${DEFAULTROOT}\current\penlab-beta.marker"
        ${AndIf} ${FileExists} "${LEGACYROOT}\current\penlab-beta.marker"
            StrCpy $InstallRoot "${LEGACYROOT}"
            StrCpy $RemovalKey "${LEGACYKEY}"
        ${EndIf}
        StrCpy $INSTDIR "$InstallRoot\current"
    !endif
FunctionEnd

!ifdef PORTABLE
Section
    InitPluginsDir
    ClearErrors
    SetOutPath "$PLUGINSDIR\PenLab"
    IfErrors portableFailed
    File /r "${STAGE}/*"
    IfErrors portableFailed
    HideWindow
    ClearErrors
    ExecWait '"$PLUGINSDIR\PenLab\PenLab.exe"' $0
    ${If} ${Errors}
        MessageBox MB_OK|MB_ICONSTOP "Windows could not start PenLab. Check Windows Security and your IT policy." /SD IDOK
        StrCpy $0 1
    ${ElseIf} $0 != 0
        MessageBox MB_OK|MB_ICONSTOP "PenLab closed with code $0." /SD IDOK
    ${EndIf}
    SetErrorLevel $0
    SetOutPath "$TEMP"
    ; NSIS automatically cleans only its own unique plugins directory.
    Goto portableDone
    portableFailed:
        MessageBox MB_OK|MB_ICONSTOP "PenLab could not prepare its temporary files. Check free space and permissions." /SD IDOK
        SetErrorLevel 1
        Abort
    portableDone:
SectionEnd
!else
Var Pending
Var Previous
Section
    !insertmacro VerifyClosed
    ${If} ${FileExists} "$INSTDIR\*.*"
    ${AndIfNot} ${FileExists} "$INSTDIR\penlab-beta.marker"
        MessageBox MB_OK|MB_ICONSTOP "The destination contains files from another application. Setup has not changed them." /SD IDOK
        Abort
    ${EndIf}
    ClearErrors
    CreateDirectory "$InstallRoot"
    GetTempFileName $Pending "$InstallRoot"
    IfErrors prepareFailed
    Delete "$Pending"
    CreateDirectory "$Pending"
    IfErrors prepareFailed
    SetOutPath "$Pending"
    IfErrors prepareFailed
    File /r "${STAGE}/*"
    IfErrors prepareFailed
    WriteUninstaller "$Pending\Uninstall.exe"
    IfErrors prepareFailed
    SetOutPath "$InstallRoot"
    StrCpy $Previous ""
    ${If} ${FileExists} "$INSTDIR\penlab-beta.marker"
        GetTempFileName $Previous "$InstallRoot"
        IfErrors prepareFailed
        Delete "$Previous"
        Rename "$INSTDIR" "$Previous"
        IfErrors prepareFailed
    ${EndIf}
    ClearErrors
    Rename "$Pending" "$INSTDIR"
    ${If} ${Errors}
        ${If} $Previous != ""
            ClearErrors
            Rename "$Previous" "$INSTDIR"
            ${If} ${Errors}
                MessageBox MB_OK|MB_ICONSTOP "Setup stopped. Your previous installation is in $Previous." /SD IDOK
                Abort
            ${EndIf}
        ${EndIf}
        Goto prepareFailed
    ${EndIf}
    ${If} $Previous != ""
        !insertmacro DeleteKnown "$Previous"
    ${EndIf}
    SetOutPath "$INSTDIR"
    ClearErrors
    CreateShortcut "$SMPROGRAMS\PenLab Beta.lnk" "$INSTDIR\PenLab.exe"
    CreateShortcut "$DESKTOP\PenLab Beta.lnk" "$INSTDIR\PenLab.exe"
    WriteRegStr HKCU "$RemovalKey" "DisplayName" "${PRODUCT}"
    WriteRegStr HKCU "$RemovalKey" "DisplayVersion" "2.0.0"
    WriteRegStr HKCU "$RemovalKey" "DisplayIcon" "$INSTDIR\PenLab.exe"
    WriteRegStr HKCU "$RemovalKey" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "$RemovalKey" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegDWORD HKCU "$RemovalKey" "NoModify" 1
    WriteRegDWORD HKCU "$RemovalKey" "NoRepair" 1
    ${If} ${Errors}
        MessageBox MB_OK|MB_ICONEXCLAMATION "PenLab is installed in $INSTDIR. A shortcut or the uninstall entry could not be created." /SD IDOK
    ${EndIf}
    Goto finished
    prepareFailed:
        MessageBox MB_OK|MB_ICONSTOP "Setup could not prepare PenLab. Check free space and folder permissions." /SD IDOK
        Abort
    finished:
SectionEnd

Function un.onInit
    SetShellVarContext current
    !insertmacro SetupLock
    ; NSIS initializes $INSTDIR to the directory of the installed uninstaller.
    ${If} $INSTDIR == "${DEFAULTROOT}\current"
        StrCpy $InstallRoot "${DEFAULTROOT}"
        StrCpy $RemovalKey "${DEFAULTKEY}"
    ${ElseIf} $INSTDIR == "${LEGACYROOT}\current"
        StrCpy $InstallRoot "${LEGACYROOT}"
        StrCpy $RemovalKey "${LEGACYKEY}"
    ${Else}
        MessageBox MB_OK|MB_ICONSTOP "Unknown installation folder. No files were removed." /SD IDOK
        Abort
    ${EndIf}
    ${IfNot} ${FileExists} "$INSTDIR\penlab-beta.marker"
        MessageBox MB_OK|MB_ICONSTOP "This installation could not be identified. No files were removed." /SD IDOK
        Abort
    ${EndIf}
FunctionEnd

Section "Uninstall"
    !insertmacro VerifyClosed
    SetOutPath "$TEMP"
    !insertmacro DeleteKnown "$INSTDIR"
    RMDir "$InstallRoot"
    Delete "$SMPROGRAMS\PenLab Beta.lnk"
    Delete "$DESKTOP\PenLab Beta.lnk"
    DeleteRegKey HKCU "$RemovalKey"
SectionEnd
!endif
