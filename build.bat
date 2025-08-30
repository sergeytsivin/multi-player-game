@echo off
REM Simple build script for Space Adventure game on Windows

REM Create build directory if it doesn't exist
if not exist build mkdir build
cd build

REM Run CMake
cmake -G "Visual Studio 16 2019" -A x64 ..

echo.
echo Build configuration complete!
echo.
echo To build the project:
echo 1. Open the generated SpaceAdventure.sln file in Visual Studio
echo 2. Build the solution (F7 or Build menu)
echo 3. Run the game (F5 or Debug menu)
echo.
echo Alternatively, you can build from command line with:
echo cmake --build . --config Release
echo.

REM Offer to build from command line
set /p choice=Do you want to build the project now? (Y/N): 
if /i "%choice%"=="Y" (
    cmake --build . --config Release
    
    if %ERRORLEVEL% EQU 0 (
        echo.
        echo Build successful! Run the game with: Release\SpaceAdventure.exe
    ) else (
        echo.
        echo Build failed. Please check the error messages above.
    )
)

cd ..