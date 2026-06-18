@echo off
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o crypto_exchange.exe
if errorlevel 1 (
  echo Build failed.
  exit /b 1
)
echo Build OK: crypto_exchange.exe
