@echo off
rem N16.BAT: VXCRACK v3.5, texture runs only (N16).
rem Direct3D 8, hardware and software vertex processing, 16 and 32 bits. Send N16.TXT and any VXC_*.BMP it saves.
start /w VXCRACK3 8 C ONLY=N16
copy /y VXCRACK21.TXT N16.TXT > nul
echo N16 done: send N16.TXT and the VXC_*.BMP files
