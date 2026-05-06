# app_skeleton_builder

A lightweight CLI tool that generates complete C++ project skeletons with modern tooling.  
Each generated project includes CMake, Conan, tests, documentation folders, and a clean source/include layout — ready for immediate development.

---

## 🚀 Features

- Generates a full modern C++ project structure
- Includes **CMake**, **Conan**, and **unit test** scaffolding
- Creates `src/`, `include/`, `tests/`, `docs/`, and `external/` directories
- Adds a starter `CMakeLists.txt` and `conanfile.txt`
- Automatically includes a `LICENSE` and base `README.md`
- Ensures consistent architecture across all new projects

---

## 📦 Installation

```bash
git clone https://github.com/Alexromeu/app_skeleton_builder.git
cd app_skeleton_builder
```

(Optional) Install globally:

```bash
chmod +x app_skeleton_builder
sudo mv app_skeleton_builder /usr/local/bin/app-skel
```

---

## 🛠 Usage

Generate a new C++ project:

```bash
./app_skeleton_builder MyProject
```

Or, if installed globally:

```bash
app-skel MyProject
```

This produces:

```
MyProject/
  CMakeLists.txt
  conanfile.txt
  LICENSE
  README.md
  src/
  include/
  tests/
  docs/
  external/
```

---

## 📁 Project Structure (Tool Itself)

```
app_skeleton_builder/
  templates/
  builder/
  main.sh   # or main.cpp / main.py depending on your implementation
```

---

## 🧩 Custom Templates

Add new templates inside:

```
templates/
  cpp_default/
  cpp_minimal/
  cpp_library/
  ...
```

Each folder becomes a selectable skeleton type.

---

## 📄 License

MIT License

---

## 📌 Status

**Work in Progress**
