; the Windows installer: installs for the current user only, so it needs no admin password
Unicode true
Name "Tower Defense"
OutFile "..\dist\Tower-Defense-Windows-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Tower Defense"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!define MUI_ICON "icon.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\TowerDefense.exe"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!define UNINST "Software\Microsoft\Windows\CurrentVersion\Uninstall\TowerDefense"

Section
  SetOutPath "$INSTDIR"
  File /r "..\dist\Tower Defense\*"
  CreateShortcut "$SMPROGRAMS\Tower Defense.lnk" "$INSTDIR\TowerDefense.exe"
  CreateShortcut "$DESKTOP\Tower Defense.lnk" "$INSTDIR\TowerDefense.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "${UNINST}" "DisplayName" "Tower Defense"
  WriteRegStr HKCU "${UNINST}" "DisplayIcon" "$INSTDIR\TowerDefense.exe"
  WriteRegStr HKCU "${UNINST}" "DisplayVersion" "1.0.0"
  WriteRegStr HKCU "${UNINST}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\Tower Defense.lnk"
  Delete "$DESKTOP\Tower Defense.lnk"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKCU "${UNINST}"
SectionEnd
