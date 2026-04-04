rm ./build/* -force -recurse
cmake --preset mingw-debug
cmake --build --preset build-debug
.\build\polygonTriangulation.exe