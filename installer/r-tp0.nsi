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
; The images (cmake/Package.cmake, from assets/logo/) are drawn at twice their size and scaled to the DPI.
ManifestDPIAware true
!define MUI_WELCOMEFINISHPAGE_BITMAP "${WELCOME_BMP}"
!define MUI_WELCOMEFINISHPAGE_BITMAP_STRETCH AspectFitHeight
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "${WELCOME_BMP}"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP_STRETCH AspectFitHeight
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "${HEADER_BMP}"
!define MUI_HEADERIMAGE_BITMAP_STRETCH AspectFitHeight
!define MUI_HEADERIMAGE_UNBITMAP "${HEADER_BMP}"
!define MUI_HEADERIMAGE_UNBITMAP_STRETCH AspectFitHeight
!define MUI_ABORTWARNING
Caption "Install ${APP}"
UninstallCaption "Uninstall ${APP}"
SpaceTexts none  ; the uninstall page's own label would say "Space required"; its description box says what's freed
ShowInstDetails hide
ShowUninstDetails hide

!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
Var AppSize      ; the install folder, e.g. "38 MB"
Var DataSize     ; settings and models, e.g. "1.4 GB"
Var ModelsSize   ; the models alone
Var BothSize     ; the app and the data together
Var DataInfo     ; the uninstall page's description of the data, with the sizes
Var FinishText   ; the uninstall finish page: what was kept, or that everything went

; The pages and their words: the #54 design (installer.html). The texts describe the app as it is today.
!define MUI_WELCOMEPAGE_TITLE "Welcome to ${APP}"
!define MUI_WELCOMEPAGE_TEXT "${APP} shows live subtitles for what you hear on your PC (games, videos, calls) and can \
translate them to English.$\r$\n$\r$\nEverything happens on your PC: what you hear and the subtitles never leave it. \
Only the speech model is downloaded, once, when you first start ${APP}.$\r$\n$\r$\nInstalling takes less than a \
minute and doesn't need an administrator.$\r$\n$\r$\nClick Next to continue."
!insertmacro MUI_PAGE_WELCOME

; MIT asks for no agreement: the summary on top, the full text below, and a Next button.
!define MUI_PAGE_HEADER_TEXT "${APP} is free"
!define MUI_PAGE_HEADER_SUBTEXT "Free to use, share and change, for anything."
!define MUI_LICENSEPAGE_TEXT_TOP "In short: you can use ${APP} for free, for anything, give it to others and change \
it. It comes as it is, with no guarantee. Below is the full license (MIT); the parts ${APP} is built from are listed \
in THIRD_PARTY_NOTICES.txt in its folder."
!define MUI_LICENSEPAGE_TEXT_BOTTOM " "
!define MUI_LICENSEPAGE_BUTTON "$(^NextBtn)"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW LicenseShow
!insertmacro MUI_PAGE_LICENSE "${STAGE}\LICENSE"

!define MUI_PAGE_HEADER_TEXT "Installing"
!define MUI_PAGE_HEADER_SUBTEXT "Please wait while ${APP} is installed."
!define MUI_PAGE_CUSTOMFUNCTION_PRE CloseRunningForInstall
!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TITLE "${APP} is installed"
!define MUI_FINISHPAGE_TEXT_LARGE
!define MUI_FINISHPAGE_TEXT "Start ${APP} and it helps you set up: the sound, the languages and the speech model \
(one download, about 2 minutes).$\r$\n$\r$\nLater, find it at its icon next to the clock, or press Ctrl+Alt+U."
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Start ${APP} now"
; The second box is "start with Windows" (off), on MUI's "show readme" box.
!define MUI_FINISHPAGE_SHOWREADME
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Start ${APP} when Windows starts"
!define MUI_FINISHPAGE_SHOWREADME_NOTCHECKED
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION StartWithWindows
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!insertmacro MUI_PAGE_FINISH

; Uninstall: what to remove (the app always, the user's data only if ticked, with its size), then what was kept.
!define MUI_PAGE_HEADER_TEXT "Uninstall ${APP}"
!define MUI_PAGE_HEADER_SUBTEXT "Choose what to remove from your PC."
!define MUI_COMPONENTSPAGE_TEXT_TOP "${APP} itself is always removed. Your settings and speech models are kept \
unless you tick them: keep them if you might install ${APP} again, so you won't have to download the model again."
!define MUI_COMPONENTSPAGE_TEXT_COMPLIST " "
!define MUI_COMPONENTSPAGE_TEXT_DESCRIPTION_INFO "$DataInfo"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW un.ComponentsShow
!insertmacro MUI_UNPAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_PRE un.CloseRunningForUninstall
!insertmacro MUI_UNPAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "${APP} is removed"
!define MUI_FINISHPAGE_TEXT "$FinishText"
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

!include FileFunc.nsh
!include LogicLib.nsh


; A running copy holds its files open: ask it to quit (it answers on its IPC port), then give it a moment. While its
; exe can't be opened for writing it still runs: ask the user to close it (Retry), or stop (Cancel).
!macro CLOSE_RUNNING what
    IfFileExists "$INSTDIR\${EXE}" 0 closed_${what}
    nsExec::Exec '"$INSTDIR\${EXE}" --send quit'
    Sleep 1000
    check_${what}:
        ClearErrors
        FileOpen $0 "$INSTDIR\${EXE}" a
        IfErrors 0 free_${what}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "${APP} is still running, so it can't be ${what}. \
Right-click its icon next to the clock and choose Quit ${APP}, then click Retry." /SD IDCANCEL IDRETRY check_${what}
        Quit
    free_${what}:
        FileClose $0
    closed_${what}:
!macroend

Function CloseRunningForInstall
    !insertmacro CLOSE_RUNNING updated
FunctionEnd

Function un.CloseRunningForUninstall
    !insertmacro CLOSE_RUNNING removed
FunctionEnd

; The license page's top text is the summary, a line longer than MUI's two: it grows by a line, and the license
; box moves down into the room of the bottom text, which is empty.
Function LicenseShow
    System::Call "*(i,i,i,i)p.r9"
    System::Call "user32::GetWindowRect(p $mui.LicensePage.TopText, p r9)"
    System::Call "user32::MapWindowPoints(p 0, p $mui.LicensePage, p r9, i 2)"
    System::Call "*$9(i.r1,i.r2,i.r3,i.r4)"
    System::Call "user32::GetWindowRect(p $mui.LicensePage.LicenseText, p r9)"
    System::Call "user32::MapWindowPoints(p 0, p $mui.LicensePage, p r9, i 2)"
    System::Call "*$9(i.r5,i.r6,i.r7,i.r8)"
    System::Free $9
    IntOp $3 $3 - $1  ; the top text's width
    IntOp $4 $4 - $2  ; and height: two lines
    IntOp $0 $4 * 2   ; one line and a little room
    IntOp $0 $0 / 3
    IntOp $4 $4 + $0
    System::Call "user32::SetWindowPos(p $mui.LicensePage.TopText, p 0, i 0, i 0, i r3, i r4, i 0x16)"
    IntOp $7 $7 - $5  ; the license box's width
    IntOp $8 $8 - $6  ; and height, kept
    IntOp $6 $6 + $0
    ShowWindow $mui.LicensePage.Text ${SW_HIDE}
    System::Call "user32::SetWindowPos(p $mui.LicensePage.LicenseText, p 0, i r5, i r6, i r7, i r8, i 0x14)"
FunctionEnd

; The finish page's second box: start with Windows, for this user (removed by the uninstaller).
Function StartWithWindows
    WriteRegStr HKCU "${RUN_KEY}" "${APP}" '"$INSTDIR\${EXE}"'
FunctionEnd

; A silent install (/S) shows no pages, so the instfiles page's close step doesn't run: close it here (#213).
Function .onInit
    IfSilent 0 +2
        Call CloseRunningForInstall
FunctionEnd

Section "Install"
    SetOutPath "$INSTDIR"
    DetailPrint "Copying the files…"
    SetDetailsPrint listonly
    File /r "${STAGE}\*"
    SetDetailsPrint both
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

; $0 in KB -> $0 as "38 MB", "1.4 GB" or "under 1 MB".
Function un.FormatKB
    ${If} $0 >= 1048576
        IntOp $1 $0 * 10
        IntOp $1 $1 / 1048576
        IntOp $2 $1 / 10
        IntOp $1 $1 % 10
        StrCpy $0 "$2.$1 GB"
    ${ElseIf} $0 < 1024
        StrCpy $0 "under 1 MB"
    ${Else}
        IntOp $0 $0 / 1024
        StrCpy $0 "$0 MB"
    ${EndIf}
FunctionEnd

Section "un.${APP} (the app)" SecApp
    SectionIn RO
    ; un.onInit made sure $INSTDIR is the installed R-TP0 (#212). The install folder is always ours (no folder
    ; choice), so all of it goes, models put next to the app included.
    Delete "$SMPROGRAMS\${APP}.lnk"
    DeleteRegKey HKCU "${UNINST_KEY}"
    DeleteRegValue HKCU "${RUN_KEY}" "${APP}"
    RMDir /r "$INSTDIR"
SectionEnd

; The user's data: settings (%APPDATA%), logs, crash dumps, models and extra plugins (%LOCALAPPDATA%). Unticked,
; and kept on a silent uninstall (/S), so an update script never loses settings.
Section /o "un.Settings and speech models" SecData
    RMDir /r "$APPDATA\${APP}"
    RMDir /r "$LOCALAPPDATA\${APP}"
    StrCpy $FinishText "${APP} has been removed, with your settings and speech models. Transcripts you saved in \
Documents are still there.$\r$\n$\r$\nThanks for trying ${APP}."
SectionEnd

Function un.onInit
    ; Guard, before anything is touched (#212): only a folder named R-TP0, and the one Installed apps knows if it
    ; knows one. An uninstall.exe copied elsewhere must remove nothing: not that folder, nor the real install's
    ; shortcut, entry and autostart.
    StrCpy $1 "$INSTDIR" "" -6
    ReadRegStr $2 HKCU "${UNINST_KEY}" "InstallLocation"
    StrCpy $3 "ours"
    ${If} $1 != "\${APP}"
        StrCpy $3 ""
    ${ElseIf} $2 != ""  ; != ignores case, as Windows' paths do
    ${AndIf} $2 != $INSTDIR
        StrCpy $3 ""
    ${EndIf}
    ${If} $3 == ""
        MessageBox MB_OK|MB_ICONSTOP "$INSTDIR isn't the installed ${APP}: nothing removed." /SD IDOK
        Abort
    ${EndIf}
    ; A silent uninstall (/S) shows no pages, so the instfiles page's close step doesn't run: close it here (#213).
    IfSilent 0 +2
        Call un.CloseRunningForUninstall
    ${GetSize} "$INSTDIR" "/S=0K" $3 $4 $5
    ${GetSize} "$APPDATA\${APP}" "/S=0K" $6 $4 $5
    ${GetSize} "$LOCALAPPDATA\${APP}" "/S=0K" $7 $4 $5
    ${GetSize} "$LOCALAPPDATA\${APP}\models" "/S=0K" $8 $4 $5
    IntOp $6 $6 + $7
    IntOp $7 $3 + $6
    StrCpy $0 $3
    Call un.FormatKB
    StrCpy $AppSize $0
    StrCpy $0 $6
    Call un.FormatKB
    StrCpy $DataSize $0
    StrCpy $0 $7
    Call un.FormatKB
    StrCpy $BothSize $0
    StrCpy $0 $8
    Call un.FormatKB
    StrCpy $ModelsSize $0
    SectionSetText ${SecApp} "${APP} (the app, $AppSize)"
    SectionSetText ${SecData} "Settings and speech models ($DataSize)"
    ; The speech models only if there are any; the total only if the data adds a megabyte or more (sizes in KB).
    ${If} $8 > 0
        StrCpy $DataInfo "Settings, downloaded speech models ($ModelsSize), plugins you added, logs."
    ${Else}
        StrCpy $DataInfo "Settings, plugins you added, logs."
    ${EndIf}
    ${If} $6 < 1024
        StrCpy $1 "Space freed: $AppSize."
    ${Else}
        StrCpy $1 "Space freed: $AppSize, or $BothSize with your settings and models."
    ${EndIf}
    StrCpy $DataInfo "$DataInfo Transcripts in Documents always stay.$\r$\n$\r$\n$1"
    StrCpy $FinishText "Your settings and speech models are kept, so a new install starts where you left off. To \
remove them later, delete these folders:$\r$\n$\r$\n%APPDATA%\${APP}$\r$\n%LOCALAPPDATA%\${APP}$\r$\n$\r$\n\
Thanks for trying ${APP}."
FunctionEnd

Function un.ComponentsShow
    ; No install types here: the list starts at the page's left edge, so the choices' names fit.
    GetDlgItem $0 $mui.ComponentsPage 1006
    GetDlgItem $1 $mui.ComponentsPage 1032
    System::Call "*(i,i,i,i)p.r9"
    System::Call "user32::GetWindowRect(p r0, p r9)"
    System::Call "user32::MapWindowPoints(p 0, p $mui.ComponentsPage, p r9, i 2)"
    System::Call "*$9(i.r2,i,i,i)"
    System::Call "user32::GetWindowRect(p r1, p r9)"
    System::Call "user32::MapWindowPoints(p 0, p $mui.ComponentsPage, p r9, i 2)"
    System::Call "*$9(i.r3,i.r4,i.r5,i.r6)"
    IntOp $5 $5 - $2
    IntOp $6 $6 - $4
    IntOp $7 $5 / 5  ; the description box takes a fifth of the list's width, for its title
    IntOp $5 $5 - $7
    System::Call "user32::SetWindowPos(p r1, p 0, i r2, i r4, i r5, i r6, i 0x14)"
    ; the description's frame (1042) and text (1043): their left edge moves left by as much
    StrCpy $8 1042
    ${Do}
        GetDlgItem $0 $mui.ComponentsPage $8
        System::Call "user32::GetWindowRect(p r0, p r9)"
        System::Call "user32::MapWindowPoints(p 0, p $mui.ComponentsPage, p r9, i 2)"
        System::Call "*$9(i.r2,i.r3,i.r4,i.r5)"
        IntOp $4 $4 - $2
        IntOp $5 $5 - $3
        IntOp $2 $2 - $7
        IntOp $4 $4 + $7
        System::Call "user32::SetWindowPos(p r0, p 0, i r2, i r3, i r4, i r5, i 0x14)"
        IntOp $8 $8 + 1
    ${LoopUntil} $8 > 1043
    System::Free $9
    ; The description box shows the data's description from the start, not only while the mouse is over it.
    SendMessage $mui.ComponentsPage.DescriptionTitle ${WM_SETTEXT} 0 "STR:Settings and speech models"
    EnableWindow $mui.ComponentsPage.DescriptionTitle 1
    EnableWindow $mui.ComponentsPage.DescriptionText 1
FunctionEnd

!insertmacro MUI_UNFUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} "The program and its plugins, in $INSTDIR."
    !insertmacro MUI_DESCRIPTION_TEXT ${SecData} "$DataInfo"
!insertmacro MUI_UNFUNCTION_DESCRIPTION_END
