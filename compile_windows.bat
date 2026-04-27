@echo off
echo ========================================
echo   WheelsOnHire - Windows Compile Script
echo ========================================
echo.
echo Compiling backend...
g++ -std=c++14 -O2 -o wheelsonhire.exe main.cpp server.cpp algorithms.cpp auth.cpp cars.cpp bookings.cpp reviews.cpp admin.cpp -lm -lws2_32
if %ERRORLEVEL% == 0 (
    echo.
    echo [SUCCESS] Compiled successfully!
    echo.
    echo ========================================
    echo  Open http://localhost:8080 in browser
    echo  Press Ctrl+C to stop the server
    echo ========================================
    echo.
    wheelsonhire.exe
) else (
    echo.
    echo [ERROR] Compilation failed.
    echo Make sure MinGW is installed and g++ is in PATH.
    echo Test with: g++ --version
    pause
)
