; R-TP0's installer (NSIS). Per user, no admin rights: the program goes to %LOCALAPPDATA%\Programs\R-TP0, the
; Start-menu entry and the "Installed apps" entry are the user's (HKCU). Settings, logs and models stay in the
; user's AppData too. The uninstaller removes all of it; the user's data only if they say so.
; Built by `cmake --build build --target installer`, which passes VERSION, STAGE (the installed files), ICON
; (the app icon, cmake/Icon.cmake) and OUT.
Unicode true
!include MUI2.nsh

!define APP "R-TP0"
!define EXE "r-tp0.exe"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP}"

Name "${APP} ${VERSION}"
OutFile "${OUT}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\${APP}"
SetCompressor /SOLID lzma
BrandingText "${APP} ${VERSION}"

; Version info (Properties > Details of the setup exe), as the app's in core/src/rty/app/version.rc.
VIProductVersion "${VERSION}.0"
VIFileVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${APP}"
VIAddVersionKey "FileDescription" "${APP} installer"
VIAddVersionKey "CompanyName" "cag0x"
VIAddVersionKey "LegalCopyright" "Copyright (c) 2026 cag0x. MIT License."
VIAddVersionKey "FileVersion" "${VERSION}.0"
VIAddVersionKey "ProductVersion" "${VERSION}.0"
VIAddVersionKey "OriginalFilename" "r-tp0-${VERSION}-setup.exe"

!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"

!insertmacro MUI_PAGE_LICENSE "${STAGE}\LICENSE"
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Start ${APP}"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; A running copy holds its files open: ask it to quit (it answers on its IPC port), then give it a moment.
!macro QUIT_RUNNING
    IfFileExists "$INSTDIR\${EXE}" 0 +3
        nsExec::Exec '"$INSTDIR\${EXE}" --send quit'
        Sleep 1000
!macroend

Section "Install"
    !insertmacro QUIT_RUNNING
    SetOutPath "$INSTDIR"
    File /r "${STAGE}\*"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    CreateShortcut "$SMPROGRAMS\${APP}.lnk" "$INSTDIR\${EXE}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${APP}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "cag0x"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${EXE}"
    WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
    WriteRegStr HKCU "${UNINST_KEY}" "URLInfoAbout" "https://github.com/cag0x/R-TP0"
    WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
    SectionGetSize 0 $0
    WriteRegDWORD HKCU "${UNINST_KEY}" "EstimatedSize" $0
SectionEnd

Section "Uninstall"
    !insertmacro QUIT_RUNNING
    Delete "$SMPROGRAMS\${APP}.lnk"
    DeleteRegKey HKCU "${UNINST_KEY}"
    ; The install folder is always ours (no folder choice), so all of it goes, models put next to the app included.
    ; Guard: only a folder named R-TP0 (an uninstall.exe copied elsewhere must not delete that folder).
    StrCpy $1 "$INSTDIR" "" -6
    StrCmp $1 "\${APP}" +3
        MessageBox MB_OK|MB_ICONSTOP "$INSTDIR isn't an ${APP} folder: nothing removed." /SD IDOK
        Abort
    RMDir /r "$INSTDIR"
    ; The user's data: settings (%APPDATA%), logs, crash dumps, models and extra plugins (%LOCALAPPDATA%).
    ; Kept on a silent uninstall (/S), so an update script never loses settings.
    MessageBox MB_YESNO|MB_ICONQUESTION "Also delete your ${APP} settings, logs and downloaded models?$\n$\n\
        $APPDATA\${APP}$\n$LOCALAPPDATA\${APP}" /SD IDNO IDNO keep
        RMDir /r "$APPDATA\${APP}"
        RMDir /r "$LOCALAPPDATA\${APP}"
    keep:
SectionEnd
