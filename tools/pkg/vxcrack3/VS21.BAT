@echo off
rem VS21.BAT: VXCRACK v3.5, N21 only: Direct3D 8 vertex shaders (driver .829 or later). VSON turns the driver's vertex shaders on
rem for the run and puts the setting back. Software sections check the test itself, hardware sections the driver; 16 and 32 bits.
rem About 5 minutes. Send VS21.TXT and any VXC_*.BMP.
start /w VXCRACK3 8 C VSON ONLY=N21
copy /y VXCRACK21.TXT VS21.TXT > nul
echo VS21 done: send VS21.TXT and the VXC_*.BMP files
