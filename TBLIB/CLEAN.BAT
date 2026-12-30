@echo off
rem Deletes the files that BUILD makes in DEMO, BIN stays as it is
if not exist demo\tbvesa.pgm goto wrong
for %%e in (t8h l8h c8h cfb clu btl rsc mak) do if exist demo\*.%%e del demo\*.%%e
echo Clean
goto end
:wrong
echo Start CLEAN in the TBLIB directory
:end
