@echo off
rem VX800E.BAT: VXCRACK v3.3, the VX800 empty-draw case (Direct3D 8, 16 bits: N1 fails, N6 passes on .826). Run VXD3DMON first if its counters are wanted.
start /w VXCRACK3 8 16 C ONLY=N1,N6
copy /y VXCRACK21.TXT VX800E.TXT > nul
echo VX800E done: send VX800E.TXT and the VXC_*.BMP files
