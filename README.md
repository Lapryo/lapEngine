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