# Drogon Inventory API

![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)

A C++ REST API built with the Drogon framework for inventory management — tracking products and stock levels through REST endpoints.

## 🛠️ Tech Stack
- C++17
- Drogon framework
- CMake
- REST APIs

## 📦 Project Archive
The full source code is provided in `drogon-inventory-api.zip` in this repository. Download and unzip it to explore or run the project.

## 🚀 Getting Started

### Prerequisites
- C++17 compiler (GCC or Clang)
- CMake 3.5 or newer
- Drogon framework and its dependencies (Jsoncpp, OpenSSL, zlib) installed — see `CMakeLists.txt` in the archive for exact requirements

### 1. Unzip the project
```bash
unzip drogon-inventory-api.zip
cd drogon-inventory-api
```
If the extracted folder has a different name, `cd` into that folder (the one containing `CMakeLists.txt`).

### 2. Build
```bash
cmake -S . -B build
cmake --build build -j
```

### 3. Run tests (if included)
```bash
ctest --test-dir build
```

### 4. Run the application
```bash
./build/drogon-inventory-api
```
If the executable has a different name, run the binary produced in the `build` folder.

### 5. Port
The server listens on port **8080** by default:

```
http://localhost:8080
```
To use a different port, change the listener port in the application entry point (`main.cc`) or `config.json` if present, rebuild, and restart.

## 👤 Author
**Keshav Sharma** — Software Engineer
- GitHub: https://github.com/Keshav2136
- Portfolio: https://developer.fluxiondynamic.com
- LinkedIn: https://www.linkedin.com/in/keshav2136
