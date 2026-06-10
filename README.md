# Jisuanji Qt Project

A small desktop calculator built with Qt Quick and QML.

## Features

- Basic arithmetic operations: addition, subtraction, multiplication, and division
- Clear and backspace controls
- Simple Qt Quick Controls based interface
- Application icon resources included

## Project Structure

```text
.
+-- jisuanji/
|   +-- assets/
|   |   +-- app_icon.ico
|   |   +-- app_icon.png
|   +-- app.rc
|   +-- CMakeLists.txt
|   +-- main.cpp
|   +-- Main.qml
+-- .gitignore
```

Local IDE settings, build output, and distribution artifacts are ignored by Git.

## Requirements

- Qt 6.10 or newer
- CMake 3.16 or newer
- A C++ compiler supported by Qt

## Build

From the project directory:

```powershell
cd jisuanji
cmake -S . -B build
cmake --build build
```

The generated build files are kept out of version control.

## Repository

Public repository:

```text
https://github.com/xiaoyu-1219/qt_projet
```
