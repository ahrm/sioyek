setlocal
cd /d "%~dp0" || exit /b 1
REM Override MuPDF's VS 2019 default with the VS 2022 toolset used by Qt.
for %%C in (Debug Release) do (
    msbuild mupdf\platform\win32\mupdf.sln /t:libmupdf /m /p:Platform=x64 /p:PlatformToolset=v143 /p:Configuration=%%C /p:MultiProcessorCompilation=true || exit /b 1
)

qmake -tp vc "DEFINES+=NON_PORTABLE" "CONFIG+=release" pdf_viewer_build_config.pro || exit /b 1

msbuild sioyek.vcxproj /m /p:Platform=x64 /p:Configuration=Release || exit /b 1
if exist sioyek-release-windows rmdir /s /q sioyek-release-windows
mkdir sioyek-release-windows || exit /b 1
copy /Y release\sioyek.exe sioyek-release-windows\ || exit /b 1
copy /Y pdf_viewer\keys.config sioyek-release-windows\ || exit /b 1
copy /Y pdf_viewer\prefs.config sioyek-release-windows\ || exit /b 1
xcopy /E /I /Y pdf_viewer\shaders sioyek-release-windows\shaders || exit /b 1
copy /Y tutorial.pdf sioyek-release-windows\ || exit /b 1
windeployqt --qmldir ./pdf_viewer/touchui --release sioyek-release-windows\sioyek.exe
if errorlevel 1 exit /b 1
REM Qt Network uses the native Windows TLS backend.
if not exist sioyek-release-windows\tls\qschannelbackend.dll exit /b 1
REM Ship the matching MSVC runtime for portable installs.
for /d %%D in ("%VCToolsRedistDir%\x64\Microsoft.VC*.CRT") do (
    copy /Y "%%D\*.dll" sioyek-release-windows\ > nul
)
if not exist sioyek-release-windows\vcruntime140_1.dll exit /b 1

set "archive=sioyek-release-windows.zip"
if /I "%~1" == "portable" (
    copy /Y pdf_viewer\keys_user.config sioyek-release-windows\ || exit /b 1
    copy /Y pdf_viewer\prefs_user.config sioyek-release-windows\ || exit /b 1
    set "archive=sioyek-release-windows-portable.zip"
)
REM Create a fresh ZIP so repeat builds cannot retain removed DLLs.
tar.exe -a -cf "%archive%" sioyek-release-windows || exit /b 1
