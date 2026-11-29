# PredictLib web: final milestones

C++17 regression engine with a browser dashboard. Upload a CSV, pick a target and features, train Simple or Multiple Linear Regression, analyse the results on a web page. All maths stays in C++. The frontend only displays what the backend returns.

## How to use this file

1. Put the AGENTS.md block from section 4 in the repo root first.
2. Give the agent one milestone at a time, with the line "Do only milestone N. Do not touch anything outside it."
3. After each milestone: build, run the tests, commit. Move on only when every "Done when" item is true.
4. Milestone 0 is an audit. No code changes until you approve its report.

---

## 1. Changes made to the original spec

| # | Change | Why |
|---|---|---|
| 1 | The spec says "rebuild" and also "don't delete working code". Milestone 0 is now a decision gate: audit the repo, reuse what works, do new work on a branch. | The two instructions contradict each other. Matrix, regressors and metrics probably exist already. |
| 2 | Train/test split is a shuffle with a fixed seed (default 42), not a sequential cut. | Many CSVs are sorted. A sequential split on the salary file puts the highest-experience rows in the test set. |
| 3 | Missing feature values are filled with the mean of the training rows only, after the split. | The spec asks for no data leakage. Filling before the split lets test rows influence the training means. |
| 4 | Model comparison: Simple Linear on one chosen feature versus Multiple Linear on all selected features, same rows, same split. | With one feature both models solve the same equation and give identical numbers, so that comparison tells you nothing. |
| 5 | "Training progress" becomes status states: idle, training, trained, error. | Training these two models takes milliseconds. A progress bar would be fake. |
| 6 | CSV upload sends the file text inside a JSON body. No multipart. | Simpler server code. The parsing still happens in C++. |
| 7 | The C++ server also serves the `frontend/` folder on the same port. | No CORS problems, one command to run the whole thing. |
| 8 | A `Session` class holds the dataset, selection, split and trained model. The CLI and the API both use it. | The API handlers do not repeat any regression logic, and the CLI keeps working. |
| 9 | Handlers are plain functions: request body in, status and body out. The HTTP library only calls them. | The API logic can be unit tested without opening sockets. |
| 10 | Determinant removed from Matrix. | Nothing needs it. Gauss-Jordan with partial pivoting already detects a singular matrix. |
| 11 | `unique_ptr` is used in one place only: `Session` owns a `unique_ptr<Regressor>`. Everything else uses plain objects. | The college reference never uses smart pointers. A small test also shows the classic `Regressor* r = new ...; delete r;` form for the viva. |
| 12 | Histogram bins and regression-line endpoints are computed in C++. JavaScript only draws. | Keeps "no calculations in JS" literally true. |
| 13 | The coefficient chart shows standardized coefficients. The table shows raw ones. | Raw weights on different scales (square feet versus bedrooms) can't be compared on one bar chart. |
| 14 | Chart.js is saved in `frontend/vendor/` instead of loaded from a CDN. | The demo should not depend on college Wi-Fi. |
| 15 | Added: a messy sample CSV, model-name sanitising, localhost-only binding, an upload size limit, and a cap on chart points. | Safe file handling, which the spec asks for, needs these. |
| 16 | Undefined metrics (R² with a constant target) are sent as `null` and shown as "n/a". | NaN is not valid JSON. |

---

## 2. Locked decisions

- **Libraries:** cpp-httplib (HTTP) and nlohmann/json (JSON), both single headers, copied into `third_party/`. Catch2 through CMake FetchContent. These handle plumbing only. Matrix, regression, metrics, CSV parsing and persistence are all handwritten. Viva answer: "we wrote the parts the course is about and used a library for sockets and JSON."
- **Session:** one user, one in-memory session, protected by a mutex because cpp-httplib uses threads.
- **Server:** binds to 127.0.0.1, default port 8080, port can be passed as an argument.
- **Limits:** upload 20 MB, at most 200 columns, at most 2000 points sent to each scatter chart (sampled evenly, metrics always use all rows).
- **Minimum data:** at least 10 usable rows, test rows at least 2, train rows greater than number of features plus 1, test ratio between 0.1 and 0.5.
- **Missing markers:** empty cell, `NA`, `N/A`, `NaN`, `null`, `?`.
- **Missing target:** those rows are always dropped and counted. The target is never filled.
- **Column types:** `numeric` if every non-missing cell parses fully as a number, `constant` if numeric with one distinct value, `empty` if all cells are missing, otherwise `text`. Only numeric columns can be features. The target must be numeric.
- **Known limitation (say it out loud in the viva):** no categorical encoding, and decimal commas such as `3,5` are read as text.
- **Run modes:** `predictlib` or `predictlib --serve [port]` starts the web app. `predictlib --cli` starts the terminal version.

---

## 3. Final project structure

```
PredictLib/
├── AGENTS.md
├── CMakeLists.txt
├── README.md
├── src/
│   ├── matrix/        Matrix.hpp, MatrixExceptions.hpp
│   ├── data/          Dataset.hpp, Dataset.cpp, DataExceptions.hpp
│   ├── regressors/    Regressor.hpp, SimpleLinearRegressor.hpp/.cpp,
│   │                  MultipleLinearRegressor.hpp/.cpp
│   ├── metrics/       Metrics.hpp, Metrics.cpp
│   ├── persistence/   ModelIO.hpp, ModelIO.cpp, ModelExceptions.hpp
│   ├── session/       Session.hpp, Session.cpp
│   ├── api/           ApiServer.hpp, ApiServer.cpp
│   ├── cli/           CliApp.hpp, CliApp.cpp
│   └── main.cpp
├── frontend/
│   ├── index.html
│   ├── css/style.css
│   ├── js/            app.js, api.js, dataset.js, training.js,
│   │                  charts.js, prediction.js, compare.js, models.js
│   └── vendor/        chart.umd.min.js
├── third_party/       httplib.h, json.hpp
├── sample_data/       salary.csv, housing_small.csv, messy_test.csv
├── models/            (saved .model files, gitignored except .gitkeep)
└── tests/             test_matrix.cpp, test_dataset.cpp, test_regressors.cpp,
                       test_metrics.cpp, test_session.cpp, test_modelio.cpp,
                       test_api.cpp
```

CMake targets: `predictlib_core` (static library with everything except main), `predictlib` (the executable), `predictlib_tests`. Link `ws2_32` on Windows. Compile with `-Wall -Wextra`.

---

## 4. AGENTS.md block (paste into the repo root)

```markdown
# PredictLib: agent rules

## Scope
C++17 regression engine with a browser dashboard. Exactly two models:
SimpleLinearRegressor (y = mx + c) and MultipleLinearRegressor
(normal equation, theta = (X^T X)^-1 X^T y). Do not add any other algorithm.
All maths is in C++. JavaScript never computes regression results.
No Eigen, mlpack, Python or React.

## College OOP style (mandatory, see "oop style.txt")
- Write simple, readable code a second-year student can explain in a viva.
- `using namespace std;` is used, as in the college examples.
- Data members are private (or protected only in Regressor). Public member
  functions give access.
- Show constructors explicitly: default, parameterized and copy constructor
  (Matrix must have an explicit copy constructor).
- Inheritance: Regressor is the base class. SimpleLinearRegressor and
  MultipleLinearRegressor derive from it with `public`.
- Runtime polymorphism: virtual fit() and predict(), overridden in both derived
  classes, virtual destructor in the base. Session calls them through a
  Regressor pointer and never checks the concrete type after construction.
- Exceptions use try, throw and catch. At most three custom exception classes:
  MatrixException, DataException, ModelException (all derive from runtime_error).
- File handling uses ifstream and ofstream (model files, CLI CSV loading).
- Matrix<T> is a class template. Add a function template only where it fits
  naturally (for example mean<T>).
- Add a short comment where a concept appears, like:
  // OOP: encapsulation, members are private
- No design patterns, no service layers, no clever syntax.
- Allowed external code: cpp-httplib, nlohmann/json, Catch2. Nothing else.

## Workflow
- Do only the milestone you were given. Do not edit unrelated files.
- Build and run tests after every change. Zero warnings under -Wall -Wextra.
- Never remove or weaken an existing test to make the build pass.
- Never say a feature is done until it has been built and its tests pass.
```

---

## 5. API contract

All requests and responses are JSON. Errors look like `{"error":{"code":"SINGULAR_MATRIX","message":"..."}}`.

| Status | Meaning |
|---|---|
| 200 | Success |
| 400 | Invalid input (bad JSON, missing field, bad column, bad number, bad model name) |
| 404 | Saved model not found |
| 409 | Wrong state (no dataset loaded yet, no trained model yet) |
| 413 | Upload too large |
| 422 | Input is valid but can't be computed (singular matrix, not enough rows) |
| 500 | Unexpected error |

| Endpoint | Request | Response |
|---|---|---|
| `GET /api/health` | none | `{status, version, hasDataset, hasModel}` |
| `POST /api/dataset/upload` | `{fileName, content}` | `{fileName, rows, cols, delimiter, columns:[{index,name,type,missing,min,max,mean}], preview:[[...]]}` (first 20 rows) |
| `GET /api/dataset/preview?limit=20` | none | `{header:[...], rows:[[...]]}` |
| `GET /api/dataset/columns` | none | same `columns` array as upload |
| `POST /api/dataset/select` | `{target, features:[...]}` | `{rowsWithMissingTarget, rowsWithMissingFeatures, warnings:[...], skipped:[{name,reason}]}` |
| `POST /api/model/train` | `{model:"simple"\|"multiple", feature?, testRatio, seed, missingPolicy:"drop"\|"mean"}` | training result (below) |
| `GET /api/model/results` | none | last training result |
| `POST /api/model/predict` | `{values:{featureName:number,...}}` | `{prediction, inputs}` |
| `POST /api/model/compare` | `{simpleFeature, metric:"mae"\|"mse"\|"rmse"\|"r2", testRatio, seed, missingPolicy}` | `{rows, trainRows, testRows, models:[{model, features, metrics}], winner:{model, metric, margin}}` |
| `GET /api/model/list` | none | `{models:["name1","name2"]}` |
| `POST /api/model/save` | `{name}` | `{file}` |
| `POST /api/model/load` | `{name}` | `{model, target, features, intercept, coefficients, savedMetrics}` |

For `simple`, if more than one feature is selected the request must include `feature`, otherwise the answer is 400.

**Training result:**

```
{
  model, modelName, fileName, target, features,
  rowsUsed, rowsDroppedMissingTarget, rowsFilledMean, trainRows, testRows,
  intercept,
  coefficients: [{name, value, standardized}],
  metrics: { test: {mae, mse, rmse, r2}, train: {mae, mse, rmse, r2} },
  points: { actual:[...], predicted:[...], x:[...] },   // x only for simple
  line: { x:[x0,x1], y:[y0,y1] },                       // only for simple
  residuals: [...],
  histogram: { edges:[...], counts:[...] },
  pointsShown, notes:[...]
}
```

**Saved model file** (plain text, written with `ofstream`, numbers with 17 digits so a reload gives the same predictions):

```
PREDICTLIB_MODEL 1
type: multiple
target: price
features: 3
size_sqft
age_years
distance_to_city
intercept: 1234.5
coefficients:
12.3
-45.6
7.8
train_rows: 800
test_rows: 200
metrics_test: mae mse rmse r2
...
```

Loading checks the first line, the model type, that the number of coefficients matches the number of features, that a simple model has exactly one feature, and that every number is finite. Any failure throws `ModelException`. Model names may only contain letters, digits, `_` and `-`, and files are only ever written to and read from `models/`.

---

## 6. Milestones

### M0. Repository audit and decision gate (no code changes)

**Tasks**
- Read the existing repo: sources, tests, CMake, README, AGENTS.md.
- Report: what exists and works, what is missing or broken, and what can be reused as is.
- Say whether `Matrix<T>`, `Regressor`, the two regressors, `Metrics` and `ModelIO` can be kept.
- Propose the order of work for M1 to M8, adjusted to what exists.
- Create a branch for the web version.

**Done when:** you have read the report and said "go". Nothing in the repo has changed except the branch.

### M1. Core engine

**Tasks**
- `Matrix<T>` as a class template, header-only. Default, sized and explicit copy constructor, destructor, `operator+`, `operator-`, `operator*` (matrix times matrix and matrix times scalar), `operator()` with bounds checks, `transpose()`, `identity()`, `inverse()` by Gauss-Jordan with partial pivoting. A pivot smaller than `1e-12` times the largest entry throws `MatrixException`. Dimension mismatches throw `MatrixException`.
- `Regressor` abstract base class. Protected: model name, feature names, target name, intercept, coefficients, trained flag. Pure virtual `fit(X, y)`. Virtual `predict(X)` overridden in both derived classes. Non-virtual overload `predict(const vector<double>&)` for one row. Getters for everything. Virtual destructor.
- `SimpleLinearRegressor`: slope and intercept from the closed-form formulas. Throws if X has more than one column or if all x values are equal.
- `MultipleLinearRegressor`: add a column of ones, then the six commented steps (transpose, XtX, inverse, Xty, multiply, read off intercept and coefficients).
- `Metrics`: MAE, MSE, RMSE, R². R² returns NaN when the target has zero variance (the API turns NaN into `null`). A function template `mean<T>` lives here.
- CMake with the three targets, Catch2 and warnings.

**Tests:** 2x2 and 3x3 inverse against hand values, singular matrix throws, bad dimensions throw, copy constructor really copies (change the copy, original stays), y = 2x + 1 recovered exactly, a 3-feature example with known weights recovered, singular XtX throws `MatrixException`, metrics on a 4-point example worked out by hand, zero-variance target gives NaN for R². One test holds both regressors behind `Regressor*` and calls the same function on each.

**Done when:** the build has zero warnings and all tests pass.

### M2. Dataset module

**Tasks**
- `Dataset` with private storage of raw text cells and header.
- `loadFromText(fileName, text)` does the parsing. `loadFromFile(path)` reads the file with `ifstream` and calls it, so file handling is used by the CLI.
- Parser: strips a BOM, handles `\r\n`, picks the delimiter (comma, semicolon or tab) from the header line, handles quoted fields, commas inside quotes and escaped quotes (`""`), trims spaces, skips blank lines. A ragged row throws `DataException` with the line number.
- Header cleanup: empty names become `column_N`, duplicate names get a `_2` suffix, and a warning is recorded.
- Column info: type (see section 2), missing count, min, max, mean for numeric columns.
- Selection: `selectColumns(target, features)` checks that names exist, the target is numeric, features are numeric and not constant, and the target is not also a feature. Features that fail are reported with a reason instead of being silently dropped.
- Preparation: `prepare(missingPolicy, testRatio, seed)` drops rows with a missing target, shuffles with `mt19937(seed)`, splits, then fills (policy `mean`, using training means) or drops (policy `drop`) rows with missing features. Returns train and test matrices plus the counts. Enforces the minimum-data rules.
- `Dataset::columnIndex` has an `int` and a `string` overload where it helps.

**Tests (fixtures written inline to temp files):** BOM, CRLF, semicolon file, tab file, quoted comma, escaped quote, ragged row, duplicate header, text column skipped with a reason, constant column rejected, non-numeric target rejected, missing target rows dropped, `drop` versus `mean` row counts, the filled value equals the training mean and not the overall mean, same seed gives the same split, different seed gives a different one, fewer than 10 rows throws.

Add `sample_data/messy_test.csv` with several of these problems at once.

**Done when:** every fixture behaves as listed and earlier tests still pass.

### M3. Session, persistence and CLI

**Tasks**
- `Session`: private dataset, selection, split data, `unique_ptr<Regressor>`, last result. Public: `loadCsvText`, `loadCsvFile`, `select`, `train`, `predict`, `compare`, `saveModel`, `loadModel`, `listModels`. A plain `TrainResult` struct holds everything in the training result from section 5, including standardized coefficients, histogram bins and the line endpoints for simple regression.
- The only place that looks at the model name is the line that creates the object. After that, everything goes through the `Regressor` pointer.
- `compare` trains Simple on the chosen feature and Multiple on all selected features, on the same split, and picks the winner by the requested metric.
- `ModelIO` with `save` and `load` for the file format in section 5. Uses `ofstream` and `ifstream`. Throws `ModelException` on any problem.
- `CliApp`: a menu that does the same flow through `Session` (load CSV path, choose target and features, train, show metrics, predict, save, load).
- `main.cpp` reads `--cli` or `--serve`.

**Tests:** full flow through `Session` with the sample files, results match the M1 numbers, predictions after a save and load round trip are identical, loading a damaged file throws, a bad name like `../x` is rejected, predicting before training throws `ModelException`.

**Done when:** you can train, predict, save and load from the CLI on `salary.csv` and `housing_small.csv`, and all tests pass.

### M4. HTTP API

**Tasks**
- `ApiServer` with one handler function per endpoint, each taking the request body (and query string where needed) and returning a status and a JSON string. The cpp-httplib routes only call these.
- All endpoints from section 5, with input checks and the status codes listed there. Exceptions are caught in one place and turned into the error JSON: `DataException` becomes 400 or 422, `MatrixException` becomes 422 with code `SINGULAR_MATRIX` and a message about duplicate or perfectly correlated columns, `ModelException` becomes 400 or 404, anything else becomes 500.
- Serve `frontend/` as static files at `/`.
- Mutex around every call into `Session`. Upload limit 20 MB. NaN and infinity written as `null`.
- Bind to 127.0.0.1. Print the address when starting.
- A short `scripts/smoke_test.sh` using curl that runs upload, select, train, predict.

**Tests (handlers called directly, no sockets):** each endpoint on the success path, 409 before upload and before training, 400 for broken JSON and for missing fields, 400 for an unknown column, 422 for a dataset with two identical feature columns, 400 for `../evil` as a model name, a prediction with a missing feature, a text value, or `NaN` is rejected, save then load then predict gives the same answer.

**Done when:** the smoke script passes against a running server and all tests pass.

### M5. Frontend foundation and dataset explorer

**Tasks**
- `index.html`, `style.css`, and the JS files as ES modules.
- Layout: sidebar (Overview, Dataset, Training, Analytics, Prediction, Compare, Models), top bar with dataset and model status chips and a theme toggle. Colours as CSS variables, light and dark, theme saved in `localStorage` inside try/catch. Works on a laptop screen and stays usable on a phone-width window (sidebar collapses).
- `api.js`: one `fetch` wrapper that returns data or throws an error carrying the backend's message. Every call shows a loading state and every failure shows a visible message.
- Dataset page: file picker or drag and drop, read with `FileReader`, send to `/api/dataset/upload`. Show file name, rows, columns, delimiter, a preview table, and a column table with type badge, missing count and min/max/mean. Target dropdown (numeric columns only). Feature checkboxes (numeric, non-constant columns only, with a short reason shown beside disabled ones). A button calls `/api/dataset/select` and shows the warnings.
- Empty states on every page until a dataset exists.

**Done when:** you can upload `messy_test.csv` and `housing_small.csv`, see the right types and warnings, select columns, and see a clear message for bad files.

### M6. Training and analytics

**Tasks**
- Training page: model choice (Simple or Multiple), test ratio, seed, missing-value policy, Train button, status chip (idle, training, trained, error). When Simple is chosen and several features are selected, ask which one to use.
- Overview page: record count, feature count, current model, status, and the MAE, MSE, RMSE, R² cards (`null` shown as "n/a"), with test metrics first and train metrics smaller underneath.
- Coefficient table (name, raw value, standardized value) and intercept.
- `charts.js`: one helper that destroys the old chart before drawing a new one, reads colours from the CSS variables, and draws charts only when their page is visible (Chart.js sizes charts wrongly inside hidden tabs).
  1. Actual versus predicted scatter with a dashed y = x line.
  2. Regression line over the scatter (simple model only), using `line` and `points.x` from the backend.
  3. Residual plot, predicted versus residual, with a zero line.
  4. Residual histogram from the backend's bins.
  5. Standardized coefficient bar chart (multiple model).
- If `pointsShown` is smaller than the test size, say so under the chart.

**Done when:** the numbers on screen match the CLI output for the same dataset, seed and ratio, and every chart uses backend data only. Search the JS for any arithmetic on results and remove it.

### M7. Prediction, comparison, save and load

**Tasks**
- Prediction studio: one input per feature, labelled with real names, placeholder showing the training mean. Check for empty or non-numeric values before sending. Show the result and keep a small history of predictions made in this session.
- Compare page: choose the feature for Simple, choose the metric, run. Show a table of both models (features used, MAE, MSE, RMSE, R²), a grouped bar chart, and one sentence saying which model won on the chosen metric and by how much. Make clear that Simple uses one feature and Multiple uses all of them.
- Models page: name field and Save button, a list of saved models from `/api/model/list`, a Load button. A loaded model can predict and shows its coefficients and saved metrics. It has no test data, so the charts show an empty state telling the user to upload and train for charts.

**Done when:** predictions from the page match `Session` output for the same inputs, comparison shows two models on identical rows, and save then reload then predict returns the same value.

### M8. Integration, polish and demo

**Tasks**
- Run the whole flow by hand with `salary.csv`, `housing_small.csv`, `messy_test.csv`, and a real Kaggle file (California Housing). Fix what breaks.
- Check bad paths: empty file, a file with only a header, all-text file, target equal to a feature, two identical feature columns, a huge file, a request sent before upload.
- Run all tests, fix every warning.
- README: what it is, how to build (`cmake -B build && cmake --build build`), how to run (`./build/predictlib`, then open the printed address), how to run tests, the project structure, the OOP concept map, the API table, known limitations.
- Rehearse the demo script in section 7.

**Done when:** a fresh clone builds from the README alone, the demo script runs start to finish, and all tests pass.

---

## 7. Demo script and viva notes

**Demo (about 5 minutes)**
1. Start the server. The terminal prints the address.
2. Upload California Housing. Point at the column table: `ocean_proximity` is text and unusable, `total_bedrooms` has missing values.
3. Target `median_house_value`, features `median_income` and a few others. Show the warning about missing values and the `mean` policy.
4. Train Multiple. Read out RMSE and R², show the actual-versus-predicted and residual charts, then the standardized coefficients.
5. Compare Simple on `median_income` against Multiple. Say why Multiple wins, or whether it does.
6. Type values into the prediction studio. Save the model, then load it and predict again.
7. Upload `messy_test.csv` to show the parser handling the awkward file.

**OOP concept map**

| Concept | Where | College example |
|---|---|---|
| Classes and objects | `Dataset`, `Session`, `ApiServer` | A |
| Encapsulation | Private members and getters everywhere, protected members only in `Regressor` | B |
| Constructors | `Matrix` default, sized and explicit copy; `Dataset` default; regressors with parameters | C |
| Inheritance | `Regressor` to `SimpleLinearRegressor` and `MultipleLinearRegressor` | E |
| Runtime polymorphism | `Session` calls `fit` and `predict` through a `Regressor` pointer | E, virtual |
| Function overloading | `predict(Matrix)` and `predict(vector)`, `columnIndex(int)` and `columnIndex(string)` | |
| Exception handling | `MatrixException`, `DataException`, `ModelException` thrown in the core, caught in `Session`, the CLI and the API | Exception handling |
| File handling | `ModelIO` and `Dataset::loadFromFile` with `ifstream` and `ofstream` | File handling |
| Templates | `Matrix<T>`, `mean<T>` | Templates |

**Questions to expect**
- Why shuffle before splitting? Sorted files make a sequential test set unrepresentative.
- Why fill missing values after the split? Otherwise the test rows leak into the training means.
- Why can't you compare Simple and Multiple on one feature? They solve the same equation and give the same answer.
- What happens with two identical columns? XtX is singular, the inverse throws `MatrixException`, and the API returns 422 with an explanation.
- Why a library for HTTP and JSON? They are plumbing. Everything the course covers is written by us.

---

## 8. Questions to settle before M0

1. Does the course allow cpp-httplib and nlohmann/json? If not, ask the professor now. Writing your own HTTP server is a large extra task and would change this plan.
2. Is this a new repository or the existing `Regression` repo? M0 handles either, but the branch step differs.
3. Which OS will the demo run on? Windows needs `ws2_32` linked and sometimes a MinGW flag, so it is better to find that out in M4 than during the demo.
