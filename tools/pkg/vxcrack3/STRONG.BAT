@echo off
rem STRONG.BAT: VXCRACK v3.5, the new checks only: N18 (the sizes the driver splits at), N19 (waits), N20 (state fuzz).
rem Direct3D 8, hardware and software vertex processing, 16 and 32 bits; about 10-15 minutes. Send STRONG.TXT and any VXC_*.BMP.
start /w VXCRACK3 8 C ONLY=N18,N19,N20
copy /y VXCRACK21.TXT STRONG.TXT > nul
echo STRONG done: send STRONG.TXT and the VXC_*.BMP files
