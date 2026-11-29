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