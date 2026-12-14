@echo off
cd /d "%~dp0"
gcc -std=c11 -Wall -Wextra -Wpedantic main.c donnees.c graphe.c fichier.c interface.c -o gps.exe
if errorlevel 1 exit /b %errorlevel%
gps.exe
