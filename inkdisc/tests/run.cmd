@echo off
setlocal
if "%SDK_ROOT%"=="" exit /b 2
if not exist "%SDK_ROOT%\third_party\freetype\include\freetype2\ft2build.h" exit /b 2
cd /d "%~dp0"
set "INK_VER=dev"
if exist ..\..\VERSION set /p INK_VER=<..\..\VERSION
(echo LIBRARY freetype.dll
echo EXPORTS
echo FT_Init_FreeType
echo FT_New_Face
echo FT_Set_Pixel_Sizes
echo FT_Load_Char
echo FT_Done_Face
echo FT_Done_FreeType
)> ft.def
lib /nologo /def:ft.def /machine:x64 /out:ft.lib
cl /utf-8 /nologo /std:c11 /O2 /W3 /DINK_TEST /D_CRT_SECURE_NO_WARNINGS /DINK_GAUGE=\"test-gauge\" /DINK_VERSION=\"%INK_VER%\" /I"%SDK_ROOT%\third_party\freetype\include\freetype2" /I.. check.c music_test.c jump_test.c motion_test.c browser_test.c ..\browser.c ..\button.c ..\animation.c ..\reader.c ..\page_jump.c ..\text.c ..\paint.c ..\storage.c ..\settings.c ..\battery.c ..\screen.c ..\music.c ..\player_ui.c ..\audio.c ..\engine.c ..\track_info.c ft.lib /Fe:check.exe || exit /b 1
check.exe || exit /b 1
cl /nologo /O2 /std:c11 /utf-8 /DINK_TEST /DINK_QUEUE_TEST /I.. queue_test.c ..\engine.c || exit /b 1
queue_test.exe || exit /b 1
cl /nologo /O2 /std:c11 /utf-8 /DINK_TEST /D_CRT_SECURE_NO_WARNINGS /I.. gain_check_test.c ..\gain_check.c ..\storage.c || exit /b 1
gain_check_test.exe || exit /b 1
