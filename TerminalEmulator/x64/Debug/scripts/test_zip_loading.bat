@echo off
chcp 1251 > nul
..\TerminalEmulator.exe --vfs-path test.vfs.zip --script "test_zip_loading.txt"
pause