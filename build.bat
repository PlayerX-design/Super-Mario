@echo off
rem Build MARIO.COM (bin is the default NASM format)
nasm mario.asm -o MARIO.COM
if errorlevel 1 goto failed
echo Build OK: MARIO.COM
goto end
:failed
echo Build FAILED
:end
