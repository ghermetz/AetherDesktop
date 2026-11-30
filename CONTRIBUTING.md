# Guide de Contribution — Aether Desktop

## Règles de base
1. Lire `.agents/rules/AGENTS.md` et `ARCHITECTURE.md` avant toute modification.
2. Respecter les conventions de style :
   - **QML :** Formater avec `qmlformat-qt6` et valider avec `qmllint-qt6` (zéro avertissement).
   - **C++20 :** CMake + Ninja, pas de warnings bloquants, RAII strict.
   - **Rust :** `cargo fmt` et `cargo clippy -- -D warnings`.
3. Utiliser exclusivement les tokens de `libraries/design-system` dans les interfaces UI.
4. Ne jamais commiter de secrets, tokens ou fichiers binaires générés (`build/`, `target/`).
5. Toute nouvelle fonctionnalité doit inclure ses tests unitaires (`ctest` / `cargo test`).
