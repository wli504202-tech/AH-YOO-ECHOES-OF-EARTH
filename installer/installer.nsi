; AH YOO~ : ECHOES OF EARTH - NSIS installer
; Install location: user picks a folder/drive, installer always appends
; "AH YOO~ - ECHOES OF EARTH" (Windows folder names cannot contain ':').
Unicode True
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "StrFunc.nsh"
${StrStr}

!define APPNAME "AH YOO~ : ECHOES OF EARTH"
!define FOLDERNAME "AH YOO~ - ECHOES OF EARTH"
!define VERSION "0.3.0"
!define PUBLISHER "阿柚 AHYOO GAMER"
!define STAGE "..\dist\stage"

Name "${APPNAME}"
OutFile "..\dist\AH-YOO-ECHOES-OF-EARTH-Setup-${VERSION}.exe"
InstallDir "$PROGRAMFILES64\${FOLDERNAME}"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "${APPNAME}"
!define MUI_WELCOMEPAGE_TEXT "歡迎安裝《阿柚：地球的回聲》。$\r$\n$\r$\n安裝位置可自由選擇，不論選哪個資料夾，後面都會自動加上「${FOLDERNAME}」資料夾。"
!define MUI_DIRECTORYPAGE_TEXT_TOP "選擇安裝位置（後面會自動加上「${FOLDERNAME}」資料夾）："
!define MUI_FINISHPAGE_RUN "$INSTDIR\EchoesOfEarth.exe"
!define MUI_FINISHPAGE_RUN_TEXT "立即啟動遊戲"

!insertmacro MUI_PAGE_WELCOME
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE DirLeaveAppendFolder
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "TradChinese"
!insertmacro MUI_LANGUAGE "English"

; Append the game folder to whatever the user picked (unless already there).
Function DirLeaveAppendFolder
  ${StrStr} $0 "$INSTDIR" "${FOLDERNAME}"
  ${If} $0 == ""
    StrCpy $1 "$INSTDIR" "" -1          ; last character
    ${If} $1 == "\"
      StrCpy $INSTDIR "$INSTDIR${FOLDERNAME}"
    ${Else}
      StrCpy $INSTDIR "$INSTDIR\${FOLDERNAME}"
    ${EndIf}
  ${EndIf}
FunctionEnd

Section "Install"
  SetOutPath "$INSTDIR"
  File "${STAGE}\EchoesOfEarth.exe"
  File "${STAGE}\MODDING.md"
  File /r "${STAGE}\assets"
  File /r "${STAGE}\mods"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\EchoesOfEarth.exe" "" "$INSTDIR\EchoesOfEarth.exe"
  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\EchoesOfEarth.exe"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\解除安裝.lnk" "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\AhYooEchoesOfEarth" \
    "DisplayName" "${APPNAME}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\AhYooEchoesOfEarth" \
    "UninstallString" "$\"$INSTDIR\Uninstall.exe$\""
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\AhYooEchoesOfEarth" \
    "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\AhYooEchoesOfEarth" \
    "Publisher" "${PUBLISHER}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\AhYooEchoesOfEarth" \
    "InstallLocation" "$INSTDIR"
SectionEnd

Section "Uninstall"
  ; Save data + user mods live in %APPDATA%\AHYOO\EchoesOfEarth and are kept.
  Delete "$DESKTOP\${APPNAME}.lnk"
  RMDir /r "$SMPROGRAMS\${APPNAME}"
  RMDir /r "$INSTDIR\assets"
  RMDir /r "$INSTDIR\mods"
  Delete "$INSTDIR\MODDING.md"
  Delete "$INSTDIR\EchoesOfEarth.exe"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\AhYooEchoesOfEarth"
SectionEnd
