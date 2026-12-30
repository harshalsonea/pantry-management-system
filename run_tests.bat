@echo off
setlocal
cd /d "%~dp0"
for %%P in (lots orders balance) do (
 bin\test_%%P.exe
 if errorlevel 1 exit /b 1
)
echo Core tests completed.
echo To run integration tests, first load sql\test_setup.sql and GRANT privileges to s27_pantry_test.
echo Then set PANTRY_DB=s27_pantry_test and run bin\test_integration.exe.
