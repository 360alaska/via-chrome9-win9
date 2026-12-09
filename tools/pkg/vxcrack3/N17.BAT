@echo off
rem N17.BAT: VXCRACK v3.5, GTA3 seams in 3D (N17, N17S, N17U, N17P): a moving camera over a large ground far from the origin.
rem Direct3D 8, hardware and software vertex processing, 16 and 32 bits. Run on the VX900 and the VX855. Send N17.TXT and any VXC_*.BMP.
start /w VXCRACK3 8 C ONLY=N17,N17S,N17U,N17P
copy /y VXCRACK21.TXT N17.TXT > nul
echo N17 done: send N17.TXT and the VXC_*.BMP files
