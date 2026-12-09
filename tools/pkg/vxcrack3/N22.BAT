@echo off
rem N22.BAT: VXCRACK v3.6, N22 only: Direct3D 8's own answers for the vertex-shader rules the driver must match (lit at
rem power 0 and its clamp, the address register's rounding, def and declaration constants against SetVertexShaderConstant).
rem Read in the software section (Microsoft's engine), 16 and 32 bits; under a minute. Put VS10F.BIN beside it to also check
rem the host tests' random programs. Any driver build. Send N22.TXT.
start /w VXCRACK3 8 C ONLY=N22
copy /y VXCRACK21.TXT N22.TXT > nul
echo N22 done: send N22.TXT
