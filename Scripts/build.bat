@echo off
echo Compiling DirScan...
cd ../src
g++ -std=c++11 -o "../bin/%1" dirscan.cpp -lstdc++ -static
echo Completed!
pause