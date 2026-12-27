@echo off
rem starts the local server and opens the game in the default browser
cd /d "%~dp0"
where node >nul 2>nul || (echo Node.js is required: https://nodejs.org & pause & exit /b 1)
rem already running: just open the page
curl -s -o nul -m 2 http://localhost:5190/ && (start "" http://localhost:5190/ & exit /b 0)
if not exist dist\index.html (if not exist node_modules call npm install)
if not exist dist\index.html call npx vite build
echo.
echo   Emberfall Abbey  -  http://localhost:5190/
echo   Close this window to stop the game server.
echo.
node tools\serve.mjs 5190 dist --open
pause
