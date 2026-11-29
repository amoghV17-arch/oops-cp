# PredictLib Progress

## Overall Status
- Branch: `web-dashboard`
- Compiler: GCC 15.2.0 (MSYS2 UCRT64), CMake 4.4.3, GNU Make 4.4.1

## Milestones Log

### M0: Repository Audit and Setup
- **Status:** Done
- **What was built:**
  - Audited existing repository: confirmed only `AGENTS.md`, `oop style.txt`, and `milestones.md` existed.
  - Formulated audit report in `AUDIT.md`.
  - Created `.gitignore` ignoring build artifacts, scratch scripts, and saved model files.
  - Checked out working branch `web-dashboard`.
  - Initialized `PROGRESS.md` with milestone logging and all deferred test specifications.
- **How it was checked:**
  - Git branch verified via `git status` and `git branch`.
  - Toolchain verified with `g++ --version`, `mingw32-make --version`, `node --version`, and `curl.exe --version`.
- **Not verified:** None.
- **Decisions:**
  - Used MSYS2 UCRT64 toolchain (`C:\msys64\ucrt64\bin`) for modern C++17 support, threading, and socket libraries.

---

## Deferred Tests (to be implemented and verified in M9)

### M1 Deferred Tests (`tests/test_matrix.cpp`, `tests/test_regressors.cpp`, `tests/test_metrics.cpp`)
- 2x2 and 3x3 inverse against hand-calculated values.
- Singular matrix throws `MatrixException`.
- Bad dimensions throw `MatrixException` on operations (+, -, *, inverse).
- Copy constructor really copies (modifying copy leaves original intact).
- `SimpleLinearRegressor`: y = 2x + 1 recovered exactly.
- `MultipleLinearRegressor`: 3-feature example with known weights recovered.
- Singular XtX throws `MatrixException`.
- Metrics (MAE, MSE, RMSE, R²) on a 4-point example worked out by hand.
- Zero-variance target gives NaN for R².
- Runtime polymorphism test: holding both regressors behind `Regressor*` and calling `fit` / `predict`.

### M2 Deferred Tests (`tests/test_dataset.cpp`)
- BOM handling.
- CRLF line endings.
- Semicolon-delimited file.
- Tab-delimited file.
- Quoted commas and escaped quotes (`""`).
- Ragged row throws `DataException` with line number.
- Duplicate header names get `_2` suffix and warning.
- Text column skipped with reason.
- Constant column rejected.
- Non-numeric target rejected.
- Missing target rows dropped.
- `drop` versus `mean` row counts verification.
- Filled value equals training mean (no leakage from test set).
- Same seed gives identical split; different seed gives different split.
- Fewer than 10 usable rows throws `DataException`.

### M3 Deferred Tests (`tests/test_session.cpp`, `tests/test_modelio.cpp`)
- Full flow through `Session` with sample files (`salary.csv`, `housing_small.csv`).
- Results match M1 baseline values.
- Predictions after save and load round-trip are identical.
- Loading a damaged file throws `ModelException`.
- Bad model name (e.g. `../x`, invalid characters) is rejected with `ModelException`.
- Predicting before training throws `ModelException`.

### M4 Deferred Tests (`tests/test_api.cpp`)
- Pure handlers called directly (no sockets needed): each endpoint success path.
- 409 status code before upload and before training.
- 400 for malformed JSON or missing required fields.
- 400 for unknown column.
- 422 for dataset with collinear/identical feature columns (`SINGULAR_MATRIX`).
- 400 for path traversal or invalid model name (`../evil`).
- Prediction with missing feature, text value, or NaN rejected.
- Save then load then predict round-trip returns identical answer.
