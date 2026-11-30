---
name: qt6-qml-development
description: >-
  Develop Qt 6, QML, and Qt Quick components for Aether Desktop on Fedora 45.
  Use when building UI components, C++/QML bindings, QML modules, or debugging
  Qt Quick rendering and type registration.
---

# Qt 6 & QML Development (`qt6-qml-development`)

## Scope
Covers Qt 6.11+, Qt Quick, QML, Qt Quick Controls, Qt Shader Tools, and CMake QML module integration (`qt_add_qml_module`) for Aether Desktop (`libraries/`, `shell/`, `apps/`).

## Version Compatibility
- **Target:** Qt `6.11.2` (Fedora 45 `qt6-qtbase-devel`, `qt6-qtdeclarative-devel`, `qt6-qtshadertools-devel`).
- **Avoid:** Legacy Qt 5 patterns (`Qt5Compat.GraphicalEffects` in new code when Qt 6 `MultiEffect` or compiled shaders suffice; `qmlRegisterType` macros in favor of `QML_ELEMENT` + `qt_add_qml_module`).

## Technical Knowledge
- **Declarative Type Registration:** Use `QML_ELEMENT`, `QML_SINGLETON`, and `qt_add_qml_module` in `CMakeLists.txt` with `URI Aether.<Module>`.
- **Property Bindings:** Prefer declarative bindings, `REQUIRED` properties (`required property`), and typed `property` declarations (`int`, `real`, `string`, `color`, `var` avoided where concrete types exist).
- **Performance:** Keep JS expressions out of hot frames; move heavy logic and data models (`QAbstractListModel`) to C++.

## Development Workflow
1. Define C++ backing types with `Q_OBJECT` / `QML_ELEMENT` in `libraries/` or module `src/`.
2. Declare QML module in `CMakeLists.txt` using `qt_add_qml_module`.
3. Write QML components using `Aether.DesignSystem` tokens (no hardcoded hex colors or magic pixel numbers).
4. Lint QML with `qmllint-qt6` and format with `qmlformat-qt6`.

## Recommended Commands
```bash
qmllint-qt6 path/to/Component.qml
qmlformat-qt6 -i path/to/Component.qml
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Best Practices
- Use `pragma ComponentBehavior: Bound` in QML files with delegates.
- Use `Loader` or `StackView` with `asynchronous: true` for heavy views.
- Expose C++ singletons via `QML_SINGLETON` rather than `setContextProperty`.

## Testing & Validation Procedures
- Run `qmllint-qt6` on all modified `.qml` files (must exit 0 with zero warnings).
- Run `ctest --test-dir build --output-on-failure` for Qt Test (`QTest` / `QuickTest`) suites.

## Common Errors & Troubleshooting
- **`module "Aether.DesignSystem" is not installed`:** Ensure `QML_IMPORT_PATH` includes `${CMAKE_BINARY_DIR}/qml` or install/link the QML plugin target properly.
- **`qmllint` unknown property on delegate:** Add `pragma ComponentBehavior: Bound` and `required property ... modelData`.

## Security Considerations
- Never pass untrusted user strings into `Qt.createQmlObject()` or `eval()`.
- Validate all file URLs and external inputs in C++ before exposing to QML.

## References
- Qt 6 Documentation: https://doc.qt.io/qt-6/
- Qt Quick & QML Modules: https://doc.qt.io/qt-6/qt-add-qml-module.html
- `qmllint` Reference: https://doc.qt.io/qt-6/qtqml-tooling-qmllint.html
