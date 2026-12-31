@echo off
rem Demiurgo: doble clic y la mente se pone en marcha en este ordenador.
rem Sin tildes a proposito: esta ventana no siempre las entiende.
setlocal
title Demiurgo
cd /d "%~dp0cerebro" 2>nul || goto suelto

where node >nul 2>nul || goto sinnode
node -e "const [a,b]=process.versions.node.split('.').map(Number);process.exit(a>20||(a===20&&b>=12)?0:1)" || goto viejo

if exist "node_modules\serialport" goto listo
echo   Preparando el cable USB. Solo pasa la primera vez.
call npm install --omit=dev --no-fund --no-audit --loglevel=error
if errorlevel 1 echo   No he podido preparar el cable. La placa puede ir por WiFi.

:listo
set "ABRE=1"
echo   Deja esta ventana abierta mientras quieras que piense.
echo.
node cerebro.mjs cable
echo.
echo   Se ha parado. Lo de arriba dice por que.
pause
exit /b 0

:sinnode
echo   Falta Node. Te abro su web: descarga el instalador de Windows, dale a Next en todo
echo   y vuelve a abrir este archivo.
start "" "https://nodejs.org/es/download"
pause
exit /b 1

:viejo
echo   Tu Node es antiguo. Te abro su web: instala el nuevo encima y vuelve a abrir este archivo.
start "" "https://nodejs.org/es/download"
pause
exit /b 1

:suelto
echo   Este archivo tiene que estar en la carpeta del proyecto. Si lo has abierto dentro del zip,
echo   extrae antes todo: clic derecho en el zip, Extraer todo.
pause
exit /b 1
