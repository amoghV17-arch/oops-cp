# PredictLib

> A high-performance, viva-ready C++17 regression engine with an interactive web dashboard.

---

## 1. Overview
PredictLib is a lightweight machine learning regression system implemented entirely in modern C++17 with clean College OOP design principles. It provides exact analytical solutions for:
- **Simple Linear Regression** ($y = mx + c$) via closed-form ordinary least squares.
- **Multiple Linear Regression** using the normal equation ($\theta = (X^T X)^{-1} X^T y$) via Gauss-Jordan elimination with partial pivoting.

All mathematical computations, matrix operations, statistical transformations, histogram binning, and regression evaluations are computed entirely in C++. The frontend is written in vanilla HTML5, CSS3, and modern ES module JavaScript strictly for data visualization and user interaction, performing zero statistical or mathematical calculations on results.

---

## 2. Architecture & Project Structure

```
PredictLib/
├── AGENTS.md
├── CMakeLists.txt
├── README.md
├── AUDIT.md
├── PROGRESS.md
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
├── sample_data/       salary.csv, housing_small.csv, messy_test.csv, california_housing.csv
├── models/            (saved .model weights)
└── tests/             Unit and integration tests
```

---

## 3. College OOP Concept Map

| Concept | Implementation in PredictLib | Academic Context |
|---|---|---|
| **Classes & Objects** | `Dataset`, `Session`, `ApiServer`, `CliApp` | Real-world domain entities encapsulating state and behavior |
| **Encapsulation & Data Hiding** | Private member variables with public member functions across all core classes | Protects internal matrix representations, datasets, and models |
| **Constructors & Destructors** | Default, parameterized, and explicit deep copy constructors in `Matrix<T>`, `Dataset`, and `Regressor` hierarchy | Guarantees resource management (RAII) and clean deep-copy semantics |
| **Inheritance** | `Regressor` base class inherited publicly by `SimpleLinearRegressor` and `MultipleLinearRegressor` | Code reuse and common regression interface |
| **Runtime Polymorphism** | Pure virtual `fit()`, virtual `predict()`, virtual base destructor `~Regressor()`. `Session` operates strictly on `std::unique_ptr<Regressor>` base pointers | Type-agnostic model training and evaluation |
| **Function Overloading** | Overloaded `predict(Matrix)` and `predict(vector<double>)`; overloaded `columnIndex(string)` and `columnIndex(int)` | Multiple intuitive entry points for callers |
| **Operator Overloading** | `operator+`, `operator-`, `operator*` (matrix-matrix and matrix-scalar), `operator()` (element access with bounds checks) | Intuitive linear algebra syntax for equations |
| **Exception Handling** | Custom hierarchy (`MatrixException`, `DataException`, `ModelException` deriving from `std::runtime_error`) with try-catch blocks | Robust recovery and graceful HTTP error mapping |
| **File Handling** | Model persistence (`ModelIO`) and dataset ingestion (`Dataset`) using `std::ifstream` and `std::ofstream` | Reliable serialized data and plain text file I/O |
| **Templates** | Class template `Matrix<T>` and function template `mean<T>` | Generic numeric computation without code duplication |

---

## 4. How to Build & Run

### Prerequisites
- Modern C++17 compiler (GCC 7+, Clang 6+, or MSVC 2019+)
- CMake 3.16+
- Make or Ninja

### Build
```bash
cmake -B build
cmake --build build
```

### Run Web Dashboard
```bash
# Starts web dashboard bound to 127.0.0.1:8080
./build/predictlib

# Or specify a custom port:
./build/predictlib --serve 8080
```
Open your browser to: **`http://127.0.0.1:8080`**

### Run Terminal CLI
```bash
./build/predictlib --cli
```

### Run Tests
```bash
ctest --test-dir build --output-on-failure
# Or run test executable directly:
./build/predictlib_tests
```

---

## 5. API Reference Table

All API requests and responses utilize standard JSON (`application/json`). In case of failure, error objects follow `{ "error": { "code": "...", "message": "..." } }`.

| Method | Endpoint | Description | Status Codes |
|---|---|---|---|
| `GET` | `/api/health` | Health check and session status | 200 |
| `POST` | `/api/dataset/upload` | Upload CSV dataset (`fileName`, `content`) | 200, 400, 413 |
| `GET` | `/api/dataset/preview` | Preview first $N$ rows of uploaded dataset | 200, 409 |
| `GET` | `/api/dataset/columns` | Retrieve column metadata, types, and statistics | 200, 409 |
| `POST` | `/api/dataset/select` | Select target variable and feature set | 200, 400, 409 |
| `POST` | `/api/model/train` | Fit Simple or Multiple linear regression model | 200, 400, 409, 422 |
| `GET` | `/api/model/results` | Retrieve metrics and diagnostics for active model | 200, 409 |
| `POST` | `/api/model/predict` | Predict target value for new observation | 200, 400, 409 |
| `POST` | `/api/model/compare` | Benchmark Simple vs Multiple regression on identical split | 200, 400, 409, 422 |
| `GET` | `/api/model/list` | List names of all saved models in `models/` | 200 |
| `POST` | `/api/model/save` | Save trained model weights to disk | 200, 400, 409 |
| `POST` | `/api/model/load` | Reload saved model weights from disk | 200, 400, 404 |

---

## 6. Known Limitations (Viva Notes)
- **Categorical Variables:** PredictLib strictly analyzes numerical features. Text columns (e.g., `ocean_proximity`) are flagged and disabled from feature selection. Categorical one-hot encoding is not implemented.
- **European Number Formats:** Decimal commas (such as `3,5`) are classified as text. Standard decimal point notation (`.`) is required.
- **Extreme Multicollinearity:** If two or more feature columns are exact linear multiples, $X^T X$ is singular and non-invertible. PredictLib gracefully traps this condition and returns HTTP 422 with code `SINGULAR_MATRIX`.
