# app_skeleton_builder

A lightweight CLI tool for generating opinionated project skeletons with consistent structure and clean defaults. Designed to help you spin up new applications quickly while keeping architecture predictable and maintainable.

---

## 🚀 Features

- Generate ready‑to‑use project skeletons
- Consistent folder structure across all generated apps
- Minimal, dependency‑free core
- Fast setup for prototypes or production starters
- Extendable template system

---

## 📦 Installation

```bash
git clone https://github.com/Alexromeu/app_skeleton_builder.git
cd app_skeleton_builder
```

Optional: install globally

```bash
chmod +x app_skeleton_builder
sudo mv app_skeleton_builder /usr/local/bin/app-skel
```

---

## 🛠 Usage

Generate a new project:

```bash
./app_skeleton_builder my_app
```

If installed globally:

```bash
app-skel my_app
```

This creates:

```
my_app/
  src/
  tests/
  README.md
  .gitignore
```

*(Adjust this tree once your template structure is finalized.)*

---

## 📁 Project Structure (Tool Itself)

```
app_skeleton_builder/
  templates/
  builder/
  main.sh   # or main.rs / main.py depending on your implementation
```

---

## 🧩 Custom Templates

Add your own templates inside:

```
templates/
  default/
  react/
  c_project/
  ...
```

Each folder becomes a selectable skeleton.

---

## 📄 License

MIT License

---

## 📌 Status

**Work in Progress** — core generator functional, template system expanding.
