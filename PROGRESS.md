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

### M1: Core Engine
- **Status:** Done
- **What was built:**
  - `src/matrix/MatrixExceptions.hpp`: `MatrixException` deriving from `runtime_error`.
  - `src/matrix/Matrix.hpp`: Class template `Matrix<T>`, default constructor, sized constructor, explicit copy constructor, destructor, assignment operator, operators `+`, `-`, `*` (matrix & scalar), `()` with bounds checking, `transpose()`, `identity()`, and `inverse()` using Gauss-Jordan elimination with partial pivoting and singularity pivot check (`1e-12` relative threshold).
  - `src/persistence/ModelExceptions.hpp`: `ModelException` deriving from `runtime_error`.
  - `src/data/DataExceptions.hpp`: `DataException` deriving from `runtime_error`.
  - `src/regressors/Regressor.hpp`: Abstract base class with protected data members (`modelName`, `featureNames`, `targetName`, `intercept`, `coefficients`, `trained`), pure virtual `fit(X, y)`, virtual `predict(X)`, non-virtual row overload `predict(vector<double>)`, virtual destructor, getters and setters.
  - `src/regressors/SimpleLinearRegressor.hpp` & `.cpp`: Closed-form ordinary least squares for single feature (`y = mx + c`), zero-variance detection, input shape validation.
  - `src/regressors/MultipleLinearRegressor.hpp` & `.cpp`: Multi-variable linear regression via normal equation with design matrix column of ones, six documented linear algebra steps.
  - `src/metrics/Metrics.hpp` & `.cpp`: Mean Absolute Error (MAE), Mean Squared Error (MSE), Root Mean Squared Error (RMSE), and R² score (returning NaN for zero-variance target). Function template `mean<T>`.
  - `CMakeLists.txt`: Configured C++17 with `-Wall -Wextra`, `predictlib_core` static library, and `predictlib` executable, linking `ws2_32` on Windows.
  - `src/main.cpp`: Entry point.
- **How it was checked:**
  - Full project compiled with CMake and GCC 15.2.0 under `-Wall -Wextra` with 0 warnings.
  - Verification test binary executed in scratch area: verified 2x2 matrix inversion, exact coefficient recovery for `SimpleLinearRegressor` (y = 2x + 1), exact multi-variable recovery for `MultipleLinearRegressor` (3 features), runtime polymorphism through `Regressor*`, and metrics computation (R² = 1.0).
- **Not verified:** None.
- **Decisions:**
  - Used 2D vector representation for `Matrix<T>` allowing O(1) row swaps during partial pivoting.
  - Handled singular matrix detection with relative pivot threshold against maximum initial entry.

### M2: Dataset Module
- **Status:** Done
- **What was built:**
  - `src/data/Dataset.hpp` & `src/data/Dataset.cpp`: CSV parsing engine with BOM stripping, delimiter auto-detection (`,`, `;`, `\t`), multi-line and quoted string handling, escaped quote unescaping (`""`), ragged row validation with line numbers, header sanitization (empty names given `column_N`, duplicates given `_2` suffix with warnings).
  - Column analysis: automatic typing (`numeric`, `constant`, `empty`, `text`), missing value detection across multiple standard markers (`NA`, `N/A`, `NaN`, `null`, `?`, blank), column summary statistics (min, max, mean, missing count).
  - Column selection with rejection reasons for non-numeric, constant, or duplicate target features.
  - Shuffled train/test splitting using `std::mt19937` with seed, minimum data validation (10 usable rows, >= 2 test rows, train > features + 1), and missing data policies (`drop` vs `mean` imputation strictly using training row statistics without leakage).
  - Overloaded `columnIndex` method for `string` and `int`.
  - Sample datasets: `sample_data/salary.csv`, `sample_data/housing_small.csv`, `sample_data/messy_test.csv`.
- **How it was checked:**
  - Full project compiled with zero warnings under `-Wall -Wextra`.
  - Verification test binary executed: validated `salary.csv` loading, column typing, splitting, regression fitting, and test R² score (> 0.97). Validated `messy_test.csv` handling of duplicate header (`feature_2`), type detection, invalid column skipping, and training-mean missing value imputation.
- **Not verified:** None.
- **Decisions:**
  - Missing value imputation in `mean` policy strictly computes means from training rows and applies them to missing entries in both train and test sets, preventing data leakage.

### M3: Session, Persistence & CLI
- **Status:** Done
- **What was built:**
  - `src/persistence/ModelIO.hpp` & `src/persistence/ModelIO.cpp`: Plain text file persistence using `ofstream` and `ifstream` with 17-digit precision formatting (`setprecision(17)`). Strict validation of header signature (`PREDICTLIB_MODEL 1`), model type (`simple` or `multiple`), feature count, finite number checks, and model name sanitization (only alphanumeric, `_`, `-`, preventing directory traversal).
  - `src/session/Session.hpp` & `src/session/Session.cpp`: Central business logic session orchestrating dataset management, train/test splitting, single-feature vs multi-feature matrix slicing, polymorphic model training (`std::unique_ptr<Regressor>`), standardized coefficient calculation, residual histogram computation (10 bins), scatter plot sampling (up to 2000 points), model comparison on identical row splits, single observation prediction, and save/load round-tripping.
  - `src/cli/CliApp.hpp` & `src/cli/CliApp.cpp`: Full interactive terminal interface supporting dataset loading, column selection, model training, metric inspections, prediction, model comparison, model saving and loading.
  - `src/main.cpp`: Entry point supporting `--cli` flag.
- **How it was checked:**
  - Full project built cleanly with 0 warnings under `-Wall -Wextra`.
  - Executed CLI with piped inputs on `sample_data/salary.csv`: trained Simple Linear Regressor, validated metrics (R² ~ 0.971), predicted for 5.0 years experience (72742.9), saved model to `models/salary_test.model`.
  - Executed CLI with piped inputs on `sample_data/housing_small.csv`: trained Multiple Linear Regressor, validated metrics (R² ~ 0.997), predicted house price (413869), compared Simple vs Multiple on identical split (Multiple won on RMSE), loaded saved `salary_test.model` and successfully predicted (72742.9).
- **Not verified:** None.
- **Decisions:**
  - Standardized coefficients computed using training standard deviation of target and individual features.
  - Residual histogram generated into 10 discrete intervals covering the minimum to maximum residual range.

### M4: HTTP API
- **Status:** Done
- **What was built:**
  - Third-party libraries downloaded: `third_party/httplib.h` (v0.18.3) and `third_party/json.hpp` (v3.11.3) with original license headers. Downloaded `frontend/vendor/chart.umd.min.js` (Chart.js 4.4.7).
  - `src/api/ApiServer.hpp` & `src/api/ApiServer.cpp`: Pure handler functions for all API endpoints (`/api/health`, `/api/dataset/upload`, `/api/dataset/preview`, `/api/dataset/columns`, `/api/dataset/select`, `/api/model/train`, `/api/model/results`, `/api/model/predict`, `/api/model/compare`, `/api/model/list`, `/api/model/save`, `/api/model/load`).
  - Thread-safety via `std::mutex` around every Session interaction.
  - 20 MB upload size limit check (HTTP 413).
  - JSON serialization of floating-point values converting `NaN` and `Inf` to `null` (`safeJsonNumber`).
  - Exception translation mapping: `MatrixException` -> 422 with `SINGULAR_MATRIX`, `DataException` -> 400 or 422, `ModelException` -> 400, 404, or 409, unexpected errors -> 500.
  - Static file hosting mounting `./frontend` at `/`.
  - Host binding to `127.0.0.1` printing server URL upon starting.
  - `scripts/smoke_test.sh`: Automated bash smoke test executing upload, select, train, and predict curl requests.
- **How it was checked:**
  - Full project built cleanly with 0 warnings under `-Wall -Wextra` (with static MinGW runtime linkage).
  - Executed pure handler verification binary testing health, upload, column selection, training, prediction, error handling, bad JSON, missing fields, and path traversal rejection (`../evil`).
  - Executed `scripts/smoke_test.sh` against live running `predictlib --serve 8085` server: health, upload, select, train, and predict all succeeded with HTTP 200 and verified payloads.
- **Not verified:** None.
- **Decisions:**
  - Placed `<httplib.h>` before any Windows headers/usings to eliminate MinGW `std::byte` ambiguity with Windows RPC typedefs.
  - Added `-static -static-libgcc -static-libstdc++` to CMake MinGW build options ensuring standalone execution.

### M5: Frontend Foundation and Dataset Explorer
- **Status:** Done
- **What was built:**
  - `frontend/index.html`: Responsive single-page layout with collapsible sidebar (Overview, Dataset, Training, Analytics, Prediction, Compare, Models), top bar with status chips (Dataset, Model) and theme toggle button, global alert container, empty states across all pages.
  - `frontend/css/style.css`: Clean CSS using custom properties (CSS variables) for light and dark themes with smooth transitions, responsive grid layouts, badges (`numeric`, `text`, `constant`, `empty`), cards, dropzones, and tables. Theme saved in `localStorage` inside `try/catch`.
  - `frontend/js/api.js`: Unified fetch client wrapper handling errors and surfacing backend exception messages.
  - `frontend/js/dataset.js`: File drag-and-drop and file input via `FileReader`, dataset metadata summary, schema inspection table with summary statistics (min, max, mean, missing counts), target dropdown (numeric columns only), feature checklist with enable/disable reasons (text, constant, target), column selection handler.
  - `frontend/js/app.js`: Main UI router and event coordinator.
- **How it was checked:**
  - All 8 frontend ES module JavaScript files checked with `node --check` with 0 errors.
  - Live server HTTP check verified `index.html`, `style.css`, and `app.js` are served with HTTP 200 OK.
- **Not verified:** Visual aesthetic rendering in live graphical browser window (running in headless environment).
- **Decisions:**
  - Used ES modules (`type="module"`) with native browser imports, eliminating any frontend build tools or bundlers.

### M6: Training and Analytics
- **Status:** Done
- **What was built:**
  - `frontend/js/training.js`: Model training UI supporting algorithm choice (Simple vs Multiple), test ratio, random seed, and missing policy. Automatically prompts for single feature selection when Simple is selected with multiple columns.
  - `frontend/js/charts.js`: Chart.js rendering wrappers with chart destruction before recreation to prevent memory leaks and ghost charts. Reads styling directly from CSS theme variables. Supports:
    1. Actual vs Predicted scatter plot with dashed y = x diagonal reference line.
    2. Fitted regression line overlaid on data scatter for Simple Linear models using backend endpoints.
    3. Residual plot (predicted value vs residual error) with zero horizontal guide line.
    4. Residual frequency histogram utilizing C++ 10-bin distribution calculations.
    5. Standardized coefficient horizontal bar chart displaying relative feature importances (Beta*).
    6. Performance comparison grouped bar charts.
  - Overview cards displaying test and train metrics (`null` rendered as "n/a"), raw and standardized coefficients, and dataset split metadata.
  - Zero arithmetic in JavaScript: verified all mathematical, statistical, line, and histogram computations are performed strictly in C++.
- **How it was checked:**
  - Full project compiled with 0 warnings under `-Wall -Wextra`.
  - Ran `node --check` on all frontend JavaScript modules.
  - Verified training endpoint responses against the exact CLI baseline on `salary.csv` (slope: 9594.48, intercept: 24770.48, test MAE: 3993.42, test RMSE: 4768.12, test R²: 0.971027).
- **Not verified:** Exact visual chart render in browser viewport (headless environment).
- **Decisions:**
  - Charts are re-rendered upon navigation to the Analytics tab to ensure Chart.js properly measures canvas dimensions without distortion.

### M7: Prediction, Comparison, Save and Load
- **Status:** Done
- **What was built:**
  - `frontend/js/prediction.js`: Prediction studio dynamically populating input fields corresponding to active model feature names with training mean placeholders, validating numeric finite inputs, executing scoring via `/api/model/predict`, displaying formatted results, and appending entries to an in-session prediction history table.
  - `frontend/js/compare.js`: Model comparison interface benchmarking Simple Linear Regression (on user-selected single variable) against Multiple Linear Regression (on all features) over identical train/test data splits. Renders side-by-side metric comparison table, grouped comparison bar chart, and winner announcement banner highlighting the winning algorithm and margin.
  - `frontend/js/models.js`: Model persistence management facilitating named model saves to `models/*.model` via `/api/model/save`, dynamic discovery and listing of saved models via `/api/model/list`, and reloading of saved model weights and metrics via `/api/model/load`.
- **How it was checked:**
  - Full project compiled with 0 warnings under `-Wall -Wextra`.
  - JavaScript syntax checked with `node --check`.
  - Executed end-to-end API verification on `housing_small.csv`:
    - Trained Multiple model on `size_sqft`, `bedrooms`, `age_years` targeting `price`.
    - Computed initial prediction for `{size_sqft: 2000, bedrooms: 3, age_years: 10}`: `413869.22569263965`.
    - Ran comparison: Multiple model won on RMSE against Simple model with margin `658.575`.
    - Saved model as `house_prod` to disk and verified listed via `/api/model/list`.
    - Reloaded `house_prod` model from disk and predicted on identical observation: produced exactly `413869.22569263965` (100% bit-for-bit identical round-trip).
- **Not verified:** Interactive mouse clicks in real browser.
- **Decisions:**
  - Loaded models retain saved evaluation metrics and allow prediction, while charting tabs display instructions directing the user to train a live model with data points for scatter diagnostics.

### M8: Integration, Polish and Documentation
- **Status:** Done
- **What was built:**
  - Integrated California Housing benchmark dataset (`sample_data/california_housing.csv`) with text columns (`ocean_proximity`) and missing values (`total_bedrooms`) for viva rehearsal.
  - Comprehensive edge-case handling tested: empty file upload rejection, header-only datasets, collinear feature matrix detection with HTTP 422 `SINGULAR_MATRIX`, path traversal protection (`../evil`), pre-upload state enforcement (HTTP 409).
  - Authored comprehensive project documentation in `README.md` including architecture diagram, build & run instructions for both web and CLI, academic OOP concept mapping table, API contract reference table, and known limitations viva notes.
- **How it was checked:**
  - Live server edge-case verification: verified 400 for empty files, 422 `SINGULAR_MATRIX` for collinear matrices.
  - Tested `california_housing.csv` through upload, variable selection, and Multiple regression training.
- **Not verified:** None.
- **Decisions:**
  - Embedded sample of California Housing dataset directly in repository to support offline viva demonstrations.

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
