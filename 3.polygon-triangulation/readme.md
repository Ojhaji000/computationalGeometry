```
---------------------------
cmake -S . -B build -G "MinGW Makefiles" -D CMAKE_BUILD_TYPE=Release
---------------------------
cmake --build build
---------------------------
.\build\polygonTriangulation.exe
---------------------------
```

Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\build.ps1