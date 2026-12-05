```text
                                                                                                                   
.---.                                                                                                              
|   |          _________   _...._            __.....__        _..._            .--.   _..._         __.....__      
|   |          \        |.'      '-.     .-''         '.    .'     '.   .--./) |__| .'     '.   .-''         '.    
|   |           \        .'```'.    '.  /     .-''"'-.  `. .   .-.   . /.''\\  .--..   .-.   . /     .-''"'-.  `.  
|   |    __      \      |       \     \/     /________\   \|  '   '  || |  | | |  ||  '   '  |/     /________\   \ 
|   | .:--.'.     |     |        |    ||                  ||  |   |  | \`-' /  |  ||  |   |  ||                  | 
|   |/ |   \ |    |      \      /    . \    .-------------'|  |   |  | /("'`   |  ||  |   |  |\    .-------------' 
|   |`" __ | |    |     |\`'-.-'   .'   \    '-.____...---.|  |   |  | \ '---. |  ||  |   |  | \    '-.____...---. 
|   | .'.''| |    |     | '-....-'`      `.             .' |  |   |  |  /'""'.\|__||  |   |  |  `.             .'  
'---'/ /   | |_  .'     '.                 `''-...... -'   |  |   |  | ||     ||   |  |   |  |    `''-...... -'    
     \ \._,\ '/'-----------'                               |  |   |  | \'. __//    |  |   |  |                     
      `--'  `"                                             '--'   '--'  `'---'     '--'   '--'                          
```
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus)](https://isocpp.org/)
[![License: MIT](https://img.shields.io/github/license/Lapryo/lapEngine)](LICENSE.md)
[![CMake 3.28+](https://img.shields.io/badge/CMake-3.28%2B-064F8C?logo=cmake)](https://cmake.org/)
![Serialization](https://img.shields.io/badge/serialization-JSON%20%7C%20YAML-167b8e)
![Architecture](https://img.shields.io/badge/architecture-ECS-3478b9)
![Status](https://img.shields.io/badge/status-in%20development-yellow)
[![Build and tests](https://github.com/Lapryo/lapEngine/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Lapryo/lapEngine/actions/workflows/ci.yml)
[![Stars](https://img.shields.io/github/stars/Lapryo/lapEngine)](https://github.com/Lapryo/lapEngine/stargazers)

# **OVERVIEW**
### *lapEngine* is a light-weight game engine written in C++, built with a focus on performance, simplicity, and cross-platform support.
Inspired by the game engine, *Roblox Studio*, it emphasizes rapid iteration and ease of use while remaining fully open-source and flexible for developers who want lower-level control without unnecessary complexity.

## **KEY FEATURES**
- C++ Core - High performance, native engine architecture
- Entity Component System (ENTT) - Powered by EnTT
- Easy To Use Rendering & Windowing - Via raylib
- Cross-Platform - Windows, Linux, macOS-friendly
- Simple, Clean API - Designed for fast prototyping
- Open & Extensible - No vendor lock-in
- JSON Projects - With support for YAML for easier readability!

## **DEPENDENCIES**
- C++20 or newer
- CMake (recommended)

# **GETTING STARTED**
## **BUILDING**
```
git clone https://github.com/Lapryo/lapEngine.git  
cd lapEngine
```
```
mkdir build
cd build
cmake ..
cmake --build .
```
## **TESTING**

```sh
cmake -S . -B build-tests -DLAP_BUILD_TESTS=ON -DLAP_BUILD_EXAMPLES=OFF
cmake --build build-tests --config Debug --parallel
ctest --test-dir build-tests -C Debug --output-on-failure
```

Run only dependency-free typed-value tests (no raylib, Box2D, or network):

```sh
cmake -S tests/standalone -B build-value-tests
cmake --build build-value-tests --config Debug
ctest --test-dir build-value-tests -C Debug --output-on-failure
```

See [test documentation](tests/README.md), [audit findings](AUDIT.md), and [stabilization notes](FIXES.md). The CI badge reflects the real workflow status; it is not a claim that all platforms or regressions pass.

## **REPRODUCIBLE DEPENDENCIES**

After configuring and testing a Debug build, capture the exact dependency commits:

```sh
cmake -DLAP_BUILD_DIR=build-tests -P cmake/LockDependencies.cmake
cmake -C lap-dependency-lock.cmake -S . -B build-locked -DLAP_BUILD_TESTS=ON
```

The generated lock contains only dependencies present in the local build. Enable all desired features before generating it, commit the lock after testing, and use it for release builds. The default branch-based revisions remain available for development until a tested lock is supplied.

## **PROJECT STRUCTURE**
```
/cmake         → build setup for CMake
/tests         → engine tests
/source        → core engine code
/include       → engine headers (EnTT, raylib, rapidyaml, etc)
/examples      → demo projects
```

# **GOALS & STATUS**
This project is currently *active in development*.<br>
APIs may change, and features are added iteratively.<br><br>
Through development the main goals are:
- Keep the engine **approachable**, not bloated
- Prioritize clarity
- Enable developers to understand *how* things work, and not just use them
- Stay fast, small, and hackable

## **LICENSE**
This project is licensed under the MIT License.<br>
See the LICENSE.md file for more details.

## **AI NOTICE**

AI was used in production of this engine, primarily to streamline development.<br>
Design choices were not made by AI, all code made by AI is reviewed before it is implemented.

Plans for the future is to completely revise any code written by AI.