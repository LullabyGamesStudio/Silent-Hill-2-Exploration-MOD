@echo off
setlocal
pushd "%~dp0" || exit /b 1
i686-w64-mingw32-windres credits.rc -o credits.o || exit /b 1
i686-w64-mingw32-clang++ -std=c++17 -O2 -Wall -Wextra -static -shared Exploration.cpp credits.o -lbcrypt -luser32 -lgdi32 -lgdiplus -lshlwapi -ladvapi32 -Wl,--no-insert-timestamp -o Exploration.asi
set "buildResult=%errorlevel%"
popd
exit /b %buildResult%
