@echo off
chcp 1251 > nul
..\TerminalEmulator.exe --vfs-path test.vfs.zip --script "test_new_commands.txt"
pause