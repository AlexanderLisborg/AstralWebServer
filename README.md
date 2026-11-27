# Astral Web Server
A simple web server implemented in C. Done mainly as practice for interfacing with the POSIX C primitives but also for exploration of optimization techniques for serving web content. 

# Dependencies
CMake version >= 3.31.6 required

Appropriate build program (e.g. make or ninja) required

C compiler with C23 support required.

# Build
Builds have not been extensively tested. Should work on linux. Works on antiX.
```
cmake -B build
cd build
make
./server
```