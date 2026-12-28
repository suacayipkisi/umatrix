# UMATRIX

A matrix calculation library -under construction-

- Aim is creating an alternative matrix calculation library for a FEM(finite 
element method) engine ANAFINEN which is also my another project. The aim is 
creating a general matrix library, not only for ANAFINEN but the idea came 
from there.

- Also this is my own education project for C language and linear algebra for 
mastering myself. Most of the structure is written by me. Almost no AI usage 
because reason of this project's existence is educational purposes.

- Contributions are not accepted probably because as I said, this project 
exists for mastering myself.

- Why not Rust but C?: Nah, I want to experience the danger zone.

## License

This project is licensed under the MIT License — see [LICENSE](LICENSE) for 
details.

Ufuk Deniz Konuk (nickname: suacayipkisi, government name: Abdurrahman Konuk)

# Build

GCC in linux, MSVC windows (not tried to build on windows yet)

Needs CMake 3.21 or newer.

```
cmake -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
```

For Visual Studio (MSVC):

```
cmake -B build/msvc
cmake --build build/msvc --config Release
```

- `-DCMAKE_BUILD_TYPE=Debug`: debug build, default (ASan + UBSan if supported)
- `-DUM_NATIVE=ON`: tune for the CPU of this machine, do not distribute it
- `-DUM_MARCH=x86-64-v3`: target a CPU architecture (`AVX2` for MSVC)
- `-DUM_BUILD_EXAMPLES=OFF`: build only the library

To use it in another CMake project:

```cmake
add_subdirectory(umatrix)
target_link_libraries(my_app PRIVATE umatrix::umatrix)
```
