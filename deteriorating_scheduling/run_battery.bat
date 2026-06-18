@echo off
REM Final battery: 100 instances per size, four methods (DP, Moore-Hodgson,
REM MH+LocalSearch hybrid, GA). Builds, dumps the exact test instances, then
REM runs the comparison and writes the results table to CSV.
setlocal
cd /d "%~dp0"

REM 1) Build (Release)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build --config Release || exit /b 1

set SIZES=10,50,100,500,1000,2000,5000
set REPS=100
set SEED=1

REM Locate the executable (path depends on the CMake generator)
set EXE=build\Release\scheduler.exe
if not exist "%EXE%" set EXE=build\scheduler.exe

REM 2) Save the exact test instances used (no solving)
"%EXE%" dump --sizes %SIZES% --reps %REPS% --seed %SEED% --out test_instances.txt

REM 3) Run the four-method battery and export the results table
"%EXE%" compare-all --sizes %SIZES% --reps %REPS% --seed %SEED% --csv results_100reps.csv

echo.
echo Done.
echo   Results table : results_100reps.csv
echo   Test data     : test_instances.txt
echo Note: n=5000 with 100 reps may take a couple of minutes.
endlocal
