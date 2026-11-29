#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "matrix/Matrix.hpp"
#include "matrix/MatrixExceptions.hpp"

using Catch::Approx;

TEST_CASE("Matrix: Explicit Copy Constructor performs deep copy", "[matrix]")
{
    Matrix<double> original(2, 2, 5.0);
    Matrix<double> copy(original);

    // Modify the copy
    copy(0, 0) = 99.0;

    // Verify original is intact
    REQUIRE(original(0, 0) == Approx(5.0));
    REQUIRE(original(0, 1) == Approx(5.0));
    REQUIRE(copy(0, 0) == Approx(99.0));
}

TEST_CASE("Matrix: Dimension mismatches throw MatrixException", "[matrix]")
{
    Matrix<double> a(2, 3, 1.0);
    Matrix<double> b(3, 2, 2.0);
    Matrix<double> c(2, 2, 3.0);

    // Addition dimension mismatch
    REQUIRE_THROWS_AS(a + b, MatrixException);

    // Subtraction dimension mismatch
    REQUIRE_THROWS_AS(a - b, MatrixException);

    // Multiplication dimension mismatch (2x3 * 2x2 is invalid)
    REQUIRE_THROWS_AS(a * c, MatrixException);

    // Out of bounds access
    REQUIRE_THROWS_AS(a(2, 0), MatrixException);
    REQUIRE_THROWS_AS(a(0, 3), MatrixException);
}

TEST_CASE("Matrix: 2x2 Inverse against hand-calculated values", "[matrix]")
{
    // A = [4, 7; 2, 6]
    // det(A) = 24 - 14 = 10
    // A^-1 = [0.6, -0.7; -0.2, 0.4]
    Matrix<double> a(2, 2);
    a(0, 0) = 4.0; a(0, 1) = 7.0;
    a(1, 0) = 2.0; a(1, 1) = 6.0;

    Matrix<double> inv = a.inverse();

    REQUIRE(inv(0, 0) == Approx(0.6).margin(1e-9));
    REQUIRE(inv(0, 1) == Approx(-0.7).margin(1e-9));
    REQUIRE(inv(1, 0) == Approx(-0.2).margin(1e-9));
    REQUIRE(inv(1, 1) == Approx(0.4).margin(1e-9));

    // A * A^-1 == I
    Matrix<double> prod = a * inv;
    REQUIRE(prod(0, 0) == Approx(1.0).margin(1e-9));
    REQUIRE(prod(0, 1) == Approx(0.0).margin(1e-9));
    REQUIRE(prod(1, 0) == Approx(0.0).margin(1e-9));
    REQUIRE(prod(1, 1) == Approx(1.0).margin(1e-9));
}

TEST_CASE("Matrix: 3x3 Inverse against hand-calculated values", "[matrix]")
{
    // B = [1, 2, 3; 0, 1, 4; 5, 6, 0]
    // det(B) = 1(0 - 24) - 2(0 - 20) + 3(0 - 5) = -24 + 40 - 15 = 1
    // Hand calculated inverse:
    // [-24,  18,   5]
    // [ 20, -15,  -4]
    // [ -5,   4,   1]
    Matrix<double> b(3, 3);
    b(0, 0) = 1.0; b(0, 1) = 2.0; b(0, 2) = 3.0;
    b(1, 0) = 0.0; b(1, 1) = 1.0; b(1, 2) = 4.0;
    b(2, 0) = 5.0; b(2, 1) = 6.0; b(2, 2) = 0.0;

    Matrix<double> inv = b.inverse();

    REQUIRE(inv(0, 0) == Approx(-24.0).margin(1e-9));
    REQUIRE(inv(0, 1) == Approx(18.0).margin(1e-9));
    REQUIRE(inv(0, 2) == Approx(5.0).margin(1e-9));

    REQUIRE(inv(1, 0) == Approx(20.0).margin(1e-9));
    REQUIRE(inv(1, 1) == Approx(-15.0).margin(1e-9));
    REQUIRE(inv(1, 2) == Approx(-4.0).margin(1e-9));

    REQUIRE(inv(2, 0) == Approx(-5.0).margin(1e-9));
    REQUIRE(inv(2, 1) == Approx(4.0).margin(1e-9));
    REQUIRE(inv(2, 2) == Approx(1.0).margin(1e-9));
}

TEST_CASE("Matrix: Singular matrix throws MatrixException", "[matrix]")
{
    // S = [1, 2; 2, 4] -> det = 4 - 4 = 0
    Matrix<double> s(2, 2);
    s(0, 0) = 1.0; s(0, 1) = 2.0;
    s(1, 0) = 2.0; s(1, 1) = 4.0;

    REQUIRE_THROWS_AS(s.inverse(), MatrixException);

    // Non-square matrix
    Matrix<double> rect(2, 3, 1.0);
    REQUIRE_THROWS_AS(rect.inverse(), MatrixException);
}
