#!/bin/sh
# Run inside the MSYS2 UCRT64 terminal
gcc src/*.c -o hms.exe -I/ucrt64/include/mariadb -lmariadb -lcomctl32 -lgdi32 -lshlwapi -lshell32 -mwindows
