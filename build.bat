@echo off
setlocal
cd /d "%~dp0"
if "%MYSQL_INC%"=="" set "MYSQL_INC=C:\Program Files\MySQL\MySQL Server 8.4\include"
if "%MYSQL_LIB%"=="" set "MYSQL_LIB=C:\Program Files\MySQL\MySQL Server 8.4\lib"
if not exist "%MYSQL_INC%\mysql.h" (
 echo mysql.h missing. Set MYSQL_INC to the folder containing mysql.h.
 exit /b 1
)
if not exist bin mkdir bin
set "DBSRC=src\db.c src\lots.c src\orders.c src\balance.c src\structures.c src\input.c"
gcc -std=c11 -Wall -Wextra -Iinclude -I"%MYSQL_INC%" src\main.c src\ui.c %DBSRC% -L"%MYSQL_LIB%" -lmysql -luser32 -lgdi32 -mwindows -o bin\S27_pantry.exe
if errorlevel 1 exit /b 1
for %%P in (lots orders balance) do (
 gcc -std=c11 -Wall -Wextra -Iinclude tests\test_%%P.c src\structures.c src\input.c -o bin\test_%%P.exe
 if errorlevel 1 exit /b 1
)
gcc -std=c11 -Wall -Wextra -Iinclude -I"%MYSQL_INC%" tests\test_integration.c %DBSRC% -L"%MYSQL_LIB%" -lmysql -o bin\test_integration.exe
if errorlevel 1 exit /b 1
gcc -std=c11 -Wall -Wextra -Iinclude -I"%MYSQL_INC%" tests\test_connection.c src\db.c -L"%MYSQL_LIB%" -lmysql -o bin\test_connection.exe
if errorlevel 1 exit /b 1
if exist "%MYSQL_LIB%\libmysql.dll" copy /Y "%MYSQL_LIB%\libmysql.dll" bin\libmysql.dll >nul
echo Build completed. Use bin\S27_pantry.exe.
