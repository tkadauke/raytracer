#include <array>
#include <gtest/gtest.h>
#include "core/math/Matrix.h"
#include "core/math/Vector.h"
#include "core/math/Quaternion.h"
#include "test/helpers/VectorTestHelper.h"
#include "test/helpers/MatrixTestHelper.h"
#include "test/helpers/TypeTestHelper.h"

#include <sstream>

using namespace std;

namespace MatrixTest {
  using namespace ::testing;

  template<class T>
  class MatrixTest : public ::testing::Test {};

  typedef ::testing::Types<float, double, long double> SpecializedMatrixTypes;

  TYPED_TEST_SUITE(MatrixTest, SpecializedMatrixTypes);

  TYPED_TEST(MatrixTest, ShouldInitializeMatrixAsIdentity) {
    Matrix<3, TypeParam> matrix;
    ASSERT_EQ(1, matrix[0][0]);
    ASSERT_EQ(0, matrix[1][0]);
  }

  TYPED_TEST(MatrixTest, ShouldGetAndSetCell) {
    Matrix<3, TypeParam> matrix;
    matrix.setCell(0, 2, 10);
    ASSERT_EQ(10, matrix.cell(0, 2));
  }

  TYPED_TEST(MatrixTest, ShouldGetAndSetCellWithIndexOperator) {
    Matrix<3, TypeParam> matrix;
    matrix[0][2] = 10;
    ASSERT_EQ(10, matrix[0][2]);
  }

  TYPED_TEST(MatrixTest, ShouldConstructFromNestedCArray) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});
    ASSERT_EQ(1, matrix[0][0]);
    ASSERT_EQ(2, matrix[1][0]);
    ASSERT_EQ(1, matrix[2][0]);
  }

  TYPED_TEST(MatrixTest, ShouldCopyFromSmallerMatrix) {
    Matrix<3, TypeParam> source({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<4, TypeParam> expected({{1, 2, 1, 0}, {2, 0, 1, 0}, {1, 1, 1, 0}, {0, 0, 0, 1}});

    Matrix<4, TypeParam> dest = source;
    ASSERT_EQ(expected, dest);
  }

  TYPED_TEST(MatrixTest, ShouldCopyFromLargerMatrix) {
    Matrix<3, TypeParam> source({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<2, TypeParam> expected({{1, 2}, {2, 0}});

    Matrix<2, TypeParam> dest = source;
    ASSERT_EQ(expected, dest);
  }

  TYPED_TEST(MatrixTest, ShouldMultiplyWithOtherSameSizedMatrix) {
    Matrix<3, TypeParam> first({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<3, TypeParam> second({{1, 1, 1}, {2, 3, 1}, {1, 2, 1}});

    Matrix<3, TypeParam> expected({{6, 9, 4}, {3, 4, 3}, {4, 6, 3}});

    ASSERT_EQ(expected, first * second);
  }

  TYPED_TEST(MatrixTest, ShouldMultiplyInPlaceWithOtherSameSizedMatrix) {
    Matrix<3, TypeParam> first({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<3, TypeParam> second({{1, 1, 1}, {2, 3, 1}, {1, 2, 1}});

    Matrix<3, TypeParam> expected({{6, 9, 4}, {3, 4, 3}, {4, 6, 3}});

    first *= second;

    ASSERT_EQ(expected, first);
  }

  TYPED_TEST(MatrixTest, ShouldReturnSameMatrixWhenMultipliedWithIdentity) {
    Matrix<3, TypeParam> first({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});
    Matrix<3, TypeParam> second;

    ASSERT_EQ(first, first * second);
  }

  TYPED_TEST(MatrixTest, ShouldDetermineIfTwoIdentityMatricesAreEqual) {
    Matrix<3, TypeParam> first, second;
    ASSERT_TRUE(first == second);
  }

  TYPED_TEST(MatrixTest, ShouldDetermineIfTwoMatricesAreEqual) {
    TypeParam elements[3][3] = {{1, 2, 1}, {2, 0, 1}, {1, 1, 1}};
    Matrix<3, TypeParam> first(elements), second(elements);
    ASSERT_TRUE(first == second);
  }

  TYPED_TEST(MatrixTest, ShouldDetermineIfTwoMatricesAreNotEqual) {
    TypeParam elements[3][3] = {{1, 2, 1}, {2, 0, 1}, {1, 1, 1}};
    Matrix<3, TypeParam> first(elements), second;
    ASSERT_TRUE(first != second);
  }

  TYPED_TEST(MatrixTest, ShouldReturnRow) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Vector<3, TypeParam> expected({2, 0, 1});

    ASSERT_EQ(expected, matrix.row(1));
  }

  TYPED_TEST(MatrixTest, ShouldReturnCol) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Vector<3, TypeParam> expected({1, 1, 1});

    ASSERT_EQ(expected, matrix.col(2));
  }

  TYPED_TEST(MatrixTest, ShouldCalculateRowSum) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});
    ASSERT_EQ(4, matrix.rowSum(0));
  }

  TYPED_TEST(MatrixTest, ShouldCalculateColSum) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});
    ASSERT_EQ(3, matrix.colSum(1));
  }

  TYPED_TEST(MatrixTest, ShouldReturnOriginalVectorWhenVectorIsMultipliedWithIdentityMatrix) {
    Vector<3, TypeParam> vector({1, 2, 3});
    Matrix<3, TypeParam> matrix;

    Vector<3, TypeParam> result = matrix * vector;

    ASSERT_EQ(1, result[0]);
    ASSERT_EQ(2, result[1]);
    ASSERT_EQ(3, result[2]);
  }

  TYPED_TEST(MatrixTest, ShouldReturnXDirectionVectorWhenMultipliedWithXUnitVector) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Vector<3, TypeParam> vector({1, 0, 0});
    Vector<3, TypeParam> expected({1, 2, 1});
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(MatrixTest, ShouldReturnYDirectionVectorWhenMultipliedWithYUnitVector) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Vector<3, TypeParam> vector({0, 1, 0});
    Vector<3, TypeParam> expected({2, 0, 1});
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(MatrixTest, ShouldReturnZDirectionVectorWhenMultipliedWithZUnitVector) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Vector<3, TypeParam> vector({0, 0, 1});
    Vector<3, TypeParam> expected({1, 1, 1});
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(MatrixTest, ShouldReturnTransformedVectorWhenMultipliedWithMatrix) {
    Matrix<3, TypeParam> matrix({{1, 0, 0}, {0, 0, 1}, {0, 1, 0}});

    Vector<3, TypeParam> vector({1, 2, 3});
    Vector<3, TypeParam> expected({1, 3, 2});
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(MatrixTest, ShouldMultiplyIdentityWithScalar) {
    Matrix<3, TypeParam> matrix;

    Matrix<3, TypeParam> expected({{3, 0, 0}, {0, 3, 0}, {0, 0, 3}});

    ASSERT_EQ(expected, matrix * 3);
  }

  TYPED_TEST(MatrixTest, ShouldMultiplyWithScalar) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<3, TypeParam> expected({{3, 6, 3}, {6, 0, 3}, {3, 3, 3}});

    ASSERT_EQ(expected, matrix * 3);
  }

  TYPED_TEST(MatrixTest, ShouldMultiplyInPlaceWithScalar) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<3, TypeParam> expected({{3, 6, 3}, {6, 0, 3}, {3, 3, 3}});

    matrix *= 3;

    ASSERT_EQ(expected, matrix);
  }

  TYPED_TEST(MatrixTest, ShouldAddTwoMatrices) {
    Matrix<3, TypeParam> first({{1, 0, 0}, {0, 0, 1}, {0, 1, 0}});

    Matrix<3, TypeParam> second({{0, 1, 0}, {0, 1, 0}, {1, 0, 0}});

    Matrix<3, TypeParam> expected({{1, 1, 0}, {0, 1, 1}, {1, 1, 0}});

    ASSERT_EQ(expected, first + second);
  }

  TYPED_TEST(MatrixTest, ShouldDivideIdentityByScalar) {
    Matrix<3, TypeParam> matrix;

    Matrix<3, TypeParam> expected({{0.5, 0, 0}, {0, 0.5, 0}, {0, 0, 0.5}});

    ASSERT_EQ(expected, matrix / 2);
  }

  TYPED_TEST(MatrixTest, ShouldDivideByScalar) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {2, 0, 1}, {1, 1, 1}});

    Matrix<3, TypeParam> expected({{0.5, 1, 0.5}, {1, 0, 0.5}, {0.5, 0.5, 0.5}});

    ASSERT_EQ(expected, matrix / 2);
  }

  TYPED_TEST(MatrixTest, ShouldNotAllowDivisionByZero) {
    Matrix<3, TypeParam> matrix;
    ASSERT_THROW([[maybe_unused]] auto r = (matrix / 0), DivisionByZeroException);
  }

  TYPED_TEST(MatrixTest, ShouldReturnTransposedMatrix) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {3, 0, 2}, {4, 1, 1}});

    Matrix<3, TypeParam> expected({{1, 3, 4}, {2, 0, 1}, {1, 2, 1}});
    ASSERT_EQ(expected, matrix.transposed());
  }

  TYPED_TEST(MatrixTest, ShouldReturnIdentityWhenIdentityIsTransposed) {
    Matrix<3, TypeParam> matrix;
    ASSERT_EQ(matrix, matrix.transposed());
  }

  TYPED_TEST(MatrixTest, ShouldReturnOriginalMatrixIfTransposedTwice) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {3, 0, 2}, {4, 1, 1}});
    ASSERT_EQ(matrix, matrix.transposed().transposed());
  }

  TYPED_TEST(MatrixTest, ToFloatArrayReturnsRowMajorMatrixCells) {
    Matrix<3, TypeParam> m({{TypeParam(1.5), TypeParam(2.5), TypeParam(3.5)},
                            {TypeParam(4.5), TypeParam(5.5), TypeParam(6.5)},
                            {TypeParam(7.5), TypeParam(8.5), TypeParam(9.5)}});

    const std::array<float, 9> values = m.toFloatArray();

    EXPECT_EQ((std::array<float, 9>{1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f, 9.5f}), values);
  }

  TYPED_TEST(MatrixTest, ToFloatArrayEmbedsMatrixInLargerIdentityPaddedStorage) {
    Matrix<3, TypeParam> m({{TypeParam(1.5), TypeParam(2.5), TypeParam(3.5)},
                            {TypeParam(4.5), TypeParam(5.5), TypeParam(6.5)},
                            {TypeParam(7.5), TypeParam(8.5), TypeParam(9.5)}});

    const std::array<float, 16> values = m.template toFloatArray<4>();

    EXPECT_EQ((std::array<float, 16>{1.5f, 2.5f, 3.5f, 0.0f, 4.5f, 5.5f, 6.5f, 0.0f, 7.5f, 8.5f,
                                     9.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}),
              values);
  }

  TYPED_TEST(MatrixTest, ShouldStreamMatrixToString) {
    Matrix<3, TypeParam> matrix({{1, 2, 1}, {3, 0, 2}, {4, 1, 1}});
    ostringstream str;
    str << matrix;
    ASSERT_EQ("1 2 1 \n3 0 2 \n4 1 1 \n", str.str());
  }
}

namespace DerivedMatrixTest {
  using namespace ::testing;

  template<class T>
  class DerivedMatrixTest : public ::testing::Test {};

  typedef ::testing::Types<Matrix2<float>, Matrix3<float>, Matrix4<float>, Matrix2<double>,
                           Matrix3<double>, Matrix4<double>, Matrix2<long double>,
                           Matrix3<long double>, Matrix4<long double>>
    SpecializedMatrixTypes;

  TYPED_TEST_SUITE(DerivedMatrixTest, SpecializedMatrixTypes);

  TYPED_TEST(DerivedMatrixTest, ShouldReturnCorrectTypeForMultiplicationWithMatrix) {
    TypeParam matrix;
    ASSERT_TYPES_EQ(matrix, matrix * matrix);
  }

  TYPED_TEST(DerivedMatrixTest, ShouldReturnCorrectTypeForMultiplicationWithVector) {
    TypeParam matrix;
    typename TypeParam::Vector vector;
    ASSERT_TYPES_EQ(vector, matrix * vector);
  }

  TYPED_TEST(DerivedMatrixTest, ShouldReturnCorrectTypeForMultiplicationWithScalar) {
    TypeParam matrix;
    ASSERT_TYPES_EQ(matrix, matrix * 2);
  }

  TYPED_TEST(DerivedMatrixTest, ShouldReturnCorrectTypeForDivisionByScalar) {
    TypeParam matrix;
    ASSERT_TYPES_EQ(matrix, matrix / 2);
  }

  TYPED_TEST(DerivedMatrixTest, ShouldReturnCorrectTypeForMatrixAddition) {
    TypeParam matrix;
    ASSERT_TYPES_EQ(matrix, matrix + matrix);
  }

  TYPED_TEST(DerivedMatrixTest, ShouldReturnCorrectTypeForTransposedMatrix) {
    TypeParam matrix;
    ASSERT_TYPES_EQ(matrix, matrix.transposed());
  }

  TYPED_TEST(DerivedMatrixTest, ShouldEvaluateEquality) {
    TypeParam matrix1, matrix2;
    ASSERT_TRUE(matrix1 == matrix2);
  }
}

namespace Matrix2Test {
  using namespace ::testing;

  template<class T>
  class Matrix2Test : public ::testing::Test {};

  typedef ::testing::Types<float, double, long double> SpecializedMatrixTypes;

  TYPED_TEST_SUITE(Matrix2Test, SpecializedMatrixTypes);

  TYPED_TEST(Matrix2Test, ShouldInitializeIdentity) {
    Matrix2<TypeParam> matrix;
    ASSERT_EQ(1, matrix[0][0]);
  }

  TYPED_TEST(Matrix2Test, ShouldInitializeWithCells) {
    Matrix2<TypeParam> matrix(1, 1, 0, 1);
    ASSERT_EQ(1, matrix[0][0]);
    ASSERT_EQ(1, matrix[0][1]);
    ASSERT_EQ(0, matrix[1][0]);
    ASSERT_EQ(1, matrix[1][1]);
  }

  TYPED_TEST(Matrix2Test, ShouldCopyFromMatrix3) {
    Matrix3<TypeParam> matrix(2, 1, 2, 3, 3, 2, 4, 1, 2);
    Matrix2<TypeParam> copy(matrix);
    Matrix2<TypeParam> expected(2, 1, 3, 3);

    ASSERT_EQ(expected, copy);
  }

  TYPED_TEST(Matrix2Test, ShouldHaveNonZeroDeterminantForIdentityMatrix) {
    Matrix2<TypeParam> matrix;
    ASSERT_TRUE(matrix.determinant() != 0);
  }

  TYPED_TEST(Matrix2Test, ShouldHaveZeroDeterminantForNonInvertibleMatrix) {
    Matrix2<TypeParam> matrix(0, 0, 1, 0);
    ASSERT_EQ(0, matrix.determinant());
  }

  TYPED_TEST(Matrix2Test, ShouldReturnIdentityWhenIdentityIsInverted) {
    Matrix2<TypeParam> matrix;
    ASSERT_EQ(matrix, matrix.inverted());
  }

  TYPED_TEST(Matrix2Test, ShouldReturnInvertedMatrix) {
    Matrix2<TypeParam> matrix(0, -1, 1, 0);
    Matrix2<TypeParam> expected(0, 1, -1, 0);

    ASSERT_EQ(expected, matrix.inverted());
  }

  TYPED_TEST(Matrix2Test, ShouldGenerate90DegreeRotationMatrix) {
    auto angle = Angle<TypeParam>::fromDegrees(90);
    auto matrix = Matrix2<TypeParam>::rotate(angle);
    auto expected = Matrix2<TypeParam>(0, -1, 1, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldRotateCounterclockwiseByDefault) {
    auto angle = Angle<TypeParam>::fromRadians(0.354);
    auto expected = Matrix2<TypeParam>::rotate(angle),
         actual = Matrix2<TypeParam>::counterclockwise(angle);
    ASSERT_EQ(expected, actual);
  }

  TYPED_TEST(Matrix2Test, ShouldRotateClockwiseByUsingNegativeAngle) {
    auto angle = Angle<TypeParam>::fromRadians(0.354);

    auto expected = Matrix2<TypeParam>::rotate(-angle),
         actual = Matrix2<TypeParam>::clockwise(angle);
    ASSERT_EQ(expected, actual);
  }

  TYPED_TEST(Matrix2Test, ShouldRotateClockwise) {
    auto angle = Angle<TypeParam>::fromDegrees(90);
    auto matrix = Matrix2<TypeParam>::clockwise(angle);
    auto expected = Matrix2<TypeParam>(0, 1, -1, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldRotateCounterClockwise) {
    auto angle = Angle<TypeParam>::fromDegrees(90);
    auto matrix = Matrix2<TypeParam>::counterclockwise(angle);
    auto expected = Matrix2<TypeParam>(0, -1, 1, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateScalingMatrix) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::scale(2);
    Matrix2<TypeParam> expected(2, 0, 0, 2);
    ASSERT_EQ(expected, matrix);
  }

  TYPED_TEST(Matrix2Test, ShouldScaleVector) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::scale(2);
    Vector2<TypeParam> vector(1, 1), expected(2, 2);
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateScalingMatrixWithTwoIndependentFactors) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::scale(2, 3);
    Matrix2<TypeParam> expected(2, 0, 0, 3);
    ASSERT_EQ(expected, matrix);
  }

  TYPED_TEST(Matrix2Test, ShouldScaleVectorWithTwoIndependentFactors) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::scale(2, 3);
    Vector2<TypeParam> vector(1, 1), expected(2, 3);
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateShearingMatrix) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::shear(1, 2), expected(1, 1, 2, 1);
    ASSERT_EQ(expected, matrix);
  }

  TYPED_TEST(Matrix2Test, ShouldShearVector) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::shear(1, 2);
    Vector2<TypeParam> vector(1, 1), expected(2, 3);
    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateReflectionMatrix) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::reflect(1, 1);
    Matrix2<TypeParam> expected(0, 1, 1, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateReflectionMatrixFromVector) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::reflect(Vector2<TypeParam>(1, 1));
    Matrix2<TypeParam> expected(0, 1, 1, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldReflectVector) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::reflect(1, 1);
    Vector2<TypeParam> vector(-1, 1), expected(1, -1);

    ASSERT_VECTOR_NEAR(expected, matrix * vector, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateProjectionMatrix) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::project(1, 1);
    Matrix2<TypeParam> expected(0.5, 0.5, 0.5, 0.5);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldGenerateProjectionMatrixFromVector) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::project(Vector2<TypeParam>(1, 1));
    Matrix2<TypeParam> expected(0.5, 0.5, 0.5, 0.5);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix2Test, ShouldProjectVector) {
    Matrix2<TypeParam> matrix = Matrix2<TypeParam>::project(1, 1);
    Vector2<TypeParam> vector(-1, 1), expected(0, 0);

    ASSERT_EQ(expected, matrix * vector);
  }

  TYPED_TEST(Matrix2Test, ShouldHaveIdentityConstant) {
    Matrix2<TypeParam> expected(1, 0, 0, 1);
    ASSERT_EQ(expected, Matrix2<TypeParam>::identity());
  }

  TYPED_TEST(Matrix2Test, ShouldHave90DegreeRotationConstant) {
    Matrix2<TypeParam> expected(0, -1, 1, 0);
    ASSERT_EQ(expected, Matrix2<TypeParam>::rotate90());
  }

  TYPED_TEST(Matrix2Test, ShouldHave180DegreeRotationConstant) {
    Matrix2<TypeParam> expected(-1, 0, 0, -1);
    ASSERT_EQ(expected, Matrix2<TypeParam>::rotate180());
  }

  TYPED_TEST(Matrix2Test, ShouldHave270DegreeRotationConstant) {
    Matrix2<TypeParam> expected(0, 1, -1, 0);
    ASSERT_EQ(expected, Matrix2<TypeParam>::rotate270());
  }

  TYPED_TEST(Matrix2Test, ShouldHaveXReflectionConstant) {
    Matrix2<TypeParam> expected(-1, 0, 0, 1);
    ASSERT_EQ(expected, Matrix2<TypeParam>::reflectX());
  }

  TYPED_TEST(Matrix2Test, ShouldHaveYReflectionConstant) {
    Matrix2<TypeParam> expected(1, 0, 0, -1);
    ASSERT_EQ(expected, Matrix2<TypeParam>::reflectY());
  }

  TYPED_TEST(Matrix2Test, ShouldHaveXUnitVectorConstant) {
    Vector2<TypeParam> expected(1, 0);
    ASSERT_EQ(expected, Matrix2<TypeParam>::xUnit());
  }

  TYPED_TEST(Matrix2Test, ShouldHaveYUnitVectorConstant) {
    Vector2<TypeParam> expected(0, 1);
    ASSERT_EQ(expected, Matrix2<TypeParam>::yUnit());
  }
}

namespace Matrix3Test {
  using namespace ::testing;

  template<class T>
  class Matrix3Test : public ::testing::Test {};

  typedef ::testing::Types<float, double, long double> SpecializedMatrixTypes;

  TYPED_TEST_SUITE(Matrix3Test, SpecializedMatrixTypes);

  TYPED_TEST(Matrix3Test, ShouldInitializeIdentity) {
    Matrix3<TypeParam> matrix;
    ASSERT_EQ(1, matrix[0][0]);
  }

  TYPED_TEST(Matrix3Test, ShouldInitializeWithCells) {
    Matrix3<TypeParam> matrix(1, 1, 2, 0, 1, 0, 2, 1, 1);
    ASSERT_EQ(1, matrix[0][0]);
    ASSERT_EQ(1, matrix[0][1]);
    ASSERT_EQ(2, matrix[0][2]);
    ASSERT_EQ(0, matrix[1][0]);
    ASSERT_EQ(1, matrix[1][1]);
    ASSERT_EQ(0, matrix[1][2]);
    ASSERT_EQ(2, matrix[2][0]);
    ASSERT_EQ(1, matrix[2][1]);
    ASSERT_EQ(1, matrix[2][2]);
  }

  TYPED_TEST(Matrix3Test, ShouldCopyFromMatrix2) {
    Matrix2<TypeParam> matrix(2, 1, 1, 2);
    Matrix3<TypeParam> copy(matrix), expected(2, 1, 0, 1, 2, 0, 0, 0, 1);

    ASSERT_EQ(expected, copy);
  }

  TYPED_TEST(Matrix3Test, ShouldCopyFromMatrix4) {
    Matrix4<TypeParam> matrix(2, 1, 3, 0, 1, 2, 1, 0, 4, 3, 3, 0, 0, 0, 0, 1);
    Matrix3<TypeParam> copy(matrix), expected(2, 1, 3, 1, 2, 1, 4, 3, 3);

    ASSERT_EQ(expected, copy);
  }

  TYPED_TEST(Matrix3Test, ShouldRotateAroundXAxis) {
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::rotateX(Angle<TypeParam>::fromDegrees(90));
    Matrix3<TypeParam> expected(1, 0, 0, 0, 0, -1, 0, 1, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix3Test, ShouldRotateAroundYAxis) {
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::rotateY(Angle<TypeParam>::fromDegrees(90));
    Matrix3<TypeParam> expected(0, 0, 1, 0, 1, 0, -1, 0, 0);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix3Test, ShouldRotateAroundZAxis) {
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::rotateZ(Angle<TypeParam>::fromDegrees(90));
    Matrix3<TypeParam> expected(0, -1, 0, 1, 0, 0, 0, 0, 1);
    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix3Test, ShouldRotateAroundAllAxes) {
    auto angle = Angle<TypeParam>::fromDegrees(45);
    auto matrix = Matrix3<TypeParam>::rotate(angle, angle, angle);

    auto expected = Matrix3<TypeParam>::rotateZ(angle) * Matrix3<TypeParam>::rotateY(angle) *
                    Matrix3<TypeParam>::rotateX(angle);

    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix3Test, ShouldRotateAroundAllAxesFromVector) {
    auto matrix = Matrix3<TypeParam>::rotate(Vector3d(1.1, 1.1, 1.1));

    auto angle = Angle<TypeParam>::fromRadians(1.1);
    auto expected = Matrix3<TypeParam>::rotateZ(angle) * Matrix3<TypeParam>::rotateY(angle) *
                    Matrix3<TypeParam>::rotateX(angle);

    ASSERT_MATRIX_NEAR(expected, matrix, 0.0001);
  }

  TYPED_TEST(Matrix3Test, ShouldScaleUniformly) {
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::scale(2.0);
    Matrix3<TypeParam> expected(2, 0, 0, 0, 2, 0, 0, 0, 2);
    ASSERT_EQ(expected, matrix);
  }

  TYPED_TEST(Matrix3Test, ShouldScaleDifferentlyForEachAxis) {
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::scale(2, 3, 4);
    Matrix3<TypeParam> expected(2, 0, 0, 0, 3, 0, 0, 0, 4);
    ASSERT_EQ(expected, matrix);
  }

  TYPED_TEST(Matrix3Test, ShouldReturnScaleVector) {
    Matrix3<TypeParam> matrix =
      Matrix3<TypeParam>::rotate(Vector3<TypeParam>(2, 2, 1)) * Matrix3<TypeParam>::scale(1, 4, 3);

    ASSERT_VECTOR_NEAR(Vector3<TypeParam>(1, 4, 3), matrix.scaleVector(), 0.001);
  }

  TYPED_TEST(Matrix3Test, ShouldReturnRotationQuaternion) {
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::rotateX(Angle<TypeParam>::fromDegrees(90));
    Quaternion<TypeParam> quat = matrix.rotationQuaternion();
    ASSERT_EQ(1, quat.length());
  }

  TYPED_TEST(Matrix3Test, ShouldReturnRotationVector) {
    Angle<TypeParam> x = Angle<TypeParam>::fromDegrees(5), y = Angle<TypeParam>::fromDegrees(15),
                     z = Angle<TypeParam>::fromDegrees(8);
    Matrix3<TypeParam> matrix = Matrix3<TypeParam>::rotateZ(z) * Matrix3<TypeParam>::rotateY(y) *
                                Matrix3<TypeParam>::rotateX(x);
    Vector3<TypeParam> rot = matrix.rotationVector();

    ASSERT_NEAR(x.radians(), rot.x(), 0.001);
    ASSERT_NEAR(y.radians(), rot.y(), 0.001);
    ASSERT_NEAR(z.radians(), rot.z(), 0.001);
  }
}

namespace Matrix4Test {
  using namespace ::testing;

  template<class T>
  class Matrix4Test : public ::testing::Test {};

  typedef ::testing::Types<float, double, long double> SpecializedMatrixTypes;

  TYPED_TEST_SUITE(Matrix4Test, SpecializedMatrixTypes);

  TYPED_TEST(Matrix4Test, ShouldHaveExpectedLayout) {
    EXPECT_EQ(16u * sizeof(TypeParam), sizeof(Matrix4<TypeParam>));
    EXPECT_EQ(alignof(TypeParam), alignof(Matrix4<TypeParam>));
  }

  TYPED_TEST(Matrix4Test, ShouldInitializeIdentity) {
    Matrix4<TypeParam> matrix;
    ASSERT_EQ(1, matrix[0][0]);
  }

  TYPED_TEST(Matrix4Test, ShouldInitializeWithCells) {
    Matrix4<TypeParam> matrix(1, 1, 2, 0, 0, 1, 0, 0, 2, 1, 1, 0, 0, 0, 0, 1);
    ASSERT_EQ(1, matrix[0][0]);
    ASSERT_EQ(1, matrix[0][1]);
    ASSERT_EQ(2, matrix[0][2]);
    ASSERT_EQ(0, matrix[0][3]);
    ASSERT_EQ(0, matrix[1][0]);
    ASSERT_EQ(1, matrix[1][1]);
    ASSERT_EQ(0, matrix[1][2]);
    ASSERT_EQ(0, matrix[1][3]);
    ASSERT_EQ(2, matrix[2][0]);
    ASSERT_EQ(1, matrix[2][1]);
    ASSERT_EQ(1, matrix[2][2]);
    ASSERT_EQ(0, matrix[2][3]);
    ASSERT_EQ(0, matrix[3][0]);
    ASSERT_EQ(0, matrix[3][1]);
    ASSERT_EQ(0, matrix[3][2]);
    ASSERT_EQ(1, matrix[3][3]);
  }

  TYPED_TEST(Matrix4Test, ShouldInitializeFromThree3DVectors) {
    Matrix4<TypeParam> matrix(Vector3f(1, 1, 2), Vector3f(0, 1, 0), Vector3f(2, 1, 1));
    ASSERT_EQ(1, matrix[0][0]);
    ASSERT_EQ(1, matrix[0][1]);
    ASSERT_EQ(2, matrix[0][2]);
    ASSERT_EQ(0, matrix[1][0]);
    ASSERT_EQ(1, matrix[1][1]);
    ASSERT_EQ(0, matrix[1][2]);
    ASSERT_EQ(2, matrix[2][0]);
    ASSERT_EQ(1, matrix[2][1]);
    ASSERT_EQ(1, matrix[2][2]);
  }

  TYPED_TEST(Matrix4Test, ShouldCopyFromMatrix3) {
    Matrix3<TypeParam> matrix(2, 1, 3, 1, 2, 1, 4, 3, 3);
    Matrix4<TypeParam> copy(matrix), expected(2, 1, 3, 0, 1, 2, 1, 0, 4, 3, 3, 0, 0, 0, 0, 1);

    ASSERT_EQ(expected, copy);
  }

  TEST(Matrix4, ShouldConvertFromDifferentElementType) {
    Matrix4d m;
    m[0][0] = 1.5;
    m[1][2] = 7.5;
    m[3][3] = 9.5;
    Matrix4f f(m);
    EXPECT_FLOAT_EQ(1.5f, f[0][0]);
    EXPECT_FLOAT_EQ(7.5f, f[1][2]);
    EXPECT_FLOAT_EQ(9.5f, f[3][3]);
  }

  TEST(Matrix4, DataExposesContiguousRowMajorStorage) {
    Matrix4f m;
    for (int r = 0; r != 4; ++r) {
      for (int c = 0; c != 4; ++c) {
        m[r][c] = static_cast<float>(r * 4 + c);
      }
    }
    const float* data = m.data();
    for (int i = 0; i != 16; ++i) {
      EXPECT_FLOAT_EQ(static_cast<float>(i), data[i]);
    }
  }

  TYPED_TEST(Matrix4Test, ShouldReturnVector4WhenMultipliedWithVector) {
    Matrix4<TypeParam> matrix;
    Vector4<TypeParam> vector(1, 2, 3);
    Vector4<TypeParam> result = matrix * vector;
    ASSERT_EQ(vector, result);
  }

  TYPED_TEST(Matrix4Test, ShouldHaveNonZeroDeterminantForIdentityMatrix) {
    Matrix4<TypeParam> matrix;
    ASSERT_TRUE(matrix.determinant() != 0);
  }

  TYPED_TEST(Matrix4Test, ShouldHaveZeroDeterminantForNonInvertibleMatrix) {
    Matrix4<TypeParam> matrix(0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);
    ASSERT_EQ(0, matrix.determinant());
  }

  TYPED_TEST(Matrix4Test, ShouldReturnIdentityWhenIdentityIsInverted) {
    Matrix4<TypeParam> matrix;
    ASSERT_EQ(matrix, matrix.inverted());
  }

  TYPED_TEST(Matrix4Test, ShouldReturnOriginalMatrixWhenInvertedTwice) {
    Matrix4<TypeParam> matrix(1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1);
    ASSERT_EQ(matrix, matrix.inverted().inverted());
  }

  TYPED_TEST(Matrix4Test, ShouldReturnInvertedMatrix) {
    Matrix4<TypeParam> matrix(1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1);
    Matrix4<TypeParam> expected(1, 0, 0, 0, 0, 1, 0, 0, 0, -1, 1, 0, 0, 0, 0, 1);

    ASSERT_EQ(expected, matrix.inverted());
  }

  TYPED_TEST(Matrix4Test, ShouldInvertMatrixWithSingularDBlock) {
    // Bottom-right 2×2 block has det=0, but the full matrix is invertible.
    // This exercises the cofactor fallback path added to handle cases like
    // Camera matrices where the view direction is horizontal (zAxis.z == 0).
    Matrix4<TypeParam> matrix(TypeParam(0), TypeParam(0), TypeParam(-1), TypeParam(0), TypeParam(0),
                              TypeParam(1), TypeParam(0), TypeParam(0), TypeParam(1), TypeParam(0),
                              TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0),
                              TypeParam(1));
    Matrix4<TypeParam> expected(TypeParam(0), TypeParam(0), TypeParam(1), TypeParam(0),
                                TypeParam(0), TypeParam(1), TypeParam(0), TypeParam(0),
                                TypeParam(-1), TypeParam(0), TypeParam(0), TypeParam(0),
                                TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(1));
    ASSERT_EQ(expected, matrix.inverted());
  }

  TYPED_TEST(Matrix4Test, ShouldInvertAffineTransformWithNearSingularDBlock) {
    // A 90° X rotation leaves cos(x) as a tiny floating-point value, not
    // always exact zero. The block inverse must treat that pivot as singular;
    // otherwise transformed instances such as rotated tori get a corrupted
    // world-to-local matrix.
    const TypeParam halfPi = std::acos(TypeParam(-1)) / TypeParam(2);
    Matrix4<TypeParam> matrix =
      Matrix4<TypeParam>::translate(TypeParam(1.15), TypeParam(0.15), TypeParam(-0.15)) *
      Matrix3<TypeParam>::rotate(Vector3<TypeParam>(halfPi, TypeParam(0.2), TypeParam(0))) *
      Matrix3<TypeParam>::scale(TypeParam(0.45), TypeParam(0.45), TypeParam(0.45));

    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, matrix * matrix.inverted(), TypeParam(0.0001));
  }

  // Numerical-stability battery: verify ||M·M^{-1} - I|| stays tight.
  // These exercise the block-inverse path against well-conditioned and
  // near-singular inputs.

  TYPED_TEST(Matrix4Test, ShouldHaveSmallResidualForTRSMatrix) {
    // Rotation 30° + translation, condition number ≈ 1.
    Matrix4<TypeParam> m(TypeParam(0.866), TypeParam(-0.5), TypeParam(0), TypeParam(1),
                         TypeParam(0.5), TypeParam(0.866), TypeParam(0), TypeParam(2), TypeParam(0),
                         TypeParam(0), TypeParam(1), TypeParam(3), TypeParam(0), TypeParam(0),
                         TypeParam(0), TypeParam(1));
    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, m * m.inverted(), 1e-4);
  }

  TYPED_TEST(Matrix4Test, ShouldHaveSmallResidualForNearSingularMatrix) {
    // Rows 0 and 1 are nearly parallel: det(top-left 2×2) ≈ 0.01.
    // Condition number ≈ 200 — a genuine stress test for numerical stability.
    Matrix4<TypeParam> m(TypeParam(1), TypeParam(0.995), TypeParam(0), TypeParam(0),
                         TypeParam(0.995), TypeParam(1), TypeParam(0), TypeParam(0), TypeParam(0),
                         TypeParam(0), TypeParam(1), TypeParam(0), TypeParam(0), TypeParam(0),
                         TypeParam(0), TypeParam(1));
    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, m * m.inverted(), 1e-3);
  }

  TYPED_TEST(Matrix4Test, ShouldHaveSmallResidualForLargeTranslationMatrix) {
    // Large translation values stress the off-diagonal blocks.
    Matrix4<TypeParam> m(TypeParam(1), TypeParam(0), TypeParam(0), TypeParam(1000), TypeParam(0),
                         TypeParam(1), TypeParam(0), TypeParam(1000), TypeParam(0), TypeParam(0),
                         TypeParam(1), TypeParam(1000), TypeParam(0), TypeParam(0), TypeParam(0),
                         TypeParam(1));
    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, m * m.inverted(), 1e-4);
  }

  TYPED_TEST(Matrix4Test, ShouldReturnTranslationMatrixFromVector) {
    Matrix4<TypeParam> expected(1, 0, 0, 1, 0, 1, 0, 2, 0, 0, 1, 3, 0, 0, 0, 1);
    ASSERT_EQ(expected, Matrix4<TypeParam>::translate(Vector3f(1, 2, 3)));
  }

  TYPED_TEST(Matrix4Test, ShouldReturnTranslationMatrixFromCoordinates) {
    Matrix4<TypeParam> expected(1, 0, 0, 1, 0, 1, 0, 2, 0, 0, 1, 3, 0, 0, 0, 1);
    ASSERT_EQ(expected, Matrix4<TypeParam>::translate(1, 2, 3));
  }

  TYPED_TEST(Matrix4Test, ShouldExtractTranslationFromMatrix) {
    Vector3f expected(1, 2, 3);
    ASSERT_EQ(expected, Matrix4<TypeParam>::translate(expected).translationVector());
  }

  TYPED_TEST(Matrix4Test, LookAtShouldPlaceEyeAtTranslationColumn) {
    Vector3<TypeParam> eye(0, 0, -1), target(0, 0, 0), up(0, 1, 0);
    auto m = Matrix4<TypeParam>::lookAt(eye, target, up);
    ASSERT_NEAR(TypeParam(0), m.cell(0, 3), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(0), m.cell(1, 3), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(-1), m.cell(2, 3), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(1), m.cell(3, 3), TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, LookAtShouldAlignForwardColumnWithTargetDirection) {
    // Camera at origin looking along +X toward (1,0,0)
    Vector3<TypeParam> eye(0, 0, 0), target(1, 0, 0), up(0, 1, 0);
    auto m = Matrix4<TypeParam>::lookAt(eye, target, up);
    // col 2 is the forward (Z) axis in world space
    ASSERT_NEAR(TypeParam(1), m.cell(0, 2), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(0), m.cell(1, 2), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(0), m.cell(2, 2), TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, LookAtShouldProduceOrthonormalBasis) {
    Vector3<TypeParam> eye(3, 2, 1), target(0, 0, 0), up(0, 1, 0);
    auto m = Matrix4<TypeParam>::lookAt(eye, target, up);
    // Columns 0, 1, 2 are the right, up, forward axes — each should be unit
    for (int col = 0; col < 3; ++col) {
      TypeParam len2 = m.cell(0, col) * m.cell(0, col) + m.cell(1, col) * m.cell(1, col) +
                       m.cell(2, col) * m.cell(2, col);
      ASSERT_NEAR(TypeParam(1), len2, TypeParam(0.0001));
    }
    // Columns should be pairwise orthogonal
    auto dot01 =
      m.cell(0, 0) * m.cell(0, 1) + m.cell(1, 0) * m.cell(1, 1) + m.cell(2, 0) * m.cell(2, 1);
    auto dot02 =
      m.cell(0, 0) * m.cell(0, 2) + m.cell(1, 0) * m.cell(1, 2) + m.cell(2, 0) * m.cell(2, 2);
    auto dot12 =
      m.cell(0, 1) * m.cell(0, 2) + m.cell(1, 1) * m.cell(1, 2) + m.cell(2, 1) * m.cell(2, 2);
    ASSERT_NEAR(TypeParam(0), dot01, TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(0), dot02, TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(0), dot12, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, LookAtShouldMatchKnownCameraMatrix) {
    // Camera at (0,0,-1) looking at origin — matches existing CameraTest expectation
    Vector3<TypeParam> eye(0, 0, -1), target(0, 0, 0), up(0, 1, 0);
    Matrix4<TypeParam> expected(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -1, 0, 0, 0, 1);
    ASSERT_MATRIX_NEAR(expected, Matrix4<TypeParam>::lookAt(eye, target, up), TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, PerspectiveShouldMapNearPlaneToMinusOne) {
    auto fov = Angle<TypeParam>::fromDegrees(90);
    auto m = Matrix4<TypeParam>::perspective(fov, TypeParam(1), TypeParam(1), TypeParam(10));
    // z_ndc at z_eye = 1 (near): (z_clip) / w_clip = (M[2][2]*1 + M[2][3]) / 1
    TypeParam z_clip = m.cell(2, 2) * TypeParam(1) + m.cell(2, 3) * TypeParam(1);
    TypeParam w_clip = m.cell(3, 2) * TypeParam(1);
    ASSERT_NEAR(TypeParam(-1), z_clip / w_clip, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, PerspectiveShouldMapFarPlaneToOne) {
    auto fov = Angle<TypeParam>::fromDegrees(90);
    auto m = Matrix4<TypeParam>::perspective(fov, TypeParam(1), TypeParam(1), TypeParam(10));
    TypeParam z_clip = m.cell(2, 2) * TypeParam(10) + m.cell(2, 3) * TypeParam(1);
    TypeParam w_clip = m.cell(3, 2) * TypeParam(10);
    ASSERT_NEAR(TypeParam(1), z_clip / w_clip, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, PerspectiveShouldMapEdgeXToOne) {
    // 90-degree fovY, aspect 1: at z=near=1 the visible x range is [-1, 1]
    auto fov = Angle<TypeParam>::fromDegrees(90);
    auto m = Matrix4<TypeParam>::perspective(fov, TypeParam(1), TypeParam(1), TypeParam(10));
    // x_ndc = M[0][0]*x / z_eye; at x=1, z=1: x_ndc = M[0][0]*1/1
    TypeParam x_ndc = m.cell(0, 0) * TypeParam(1) / TypeParam(1);
    ASSERT_NEAR(TypeParam(1), x_ndc, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, OrthographicShouldMapNearToMinusOne) {
    auto m = Matrix4<TypeParam>::orthographic(TypeParam(-2), TypeParam(2), TypeParam(-2),
                                              TypeParam(2), TypeParam(1), TypeParam(10));
    TypeParam z_ndc = m.cell(2, 2) * TypeParam(1) + m.cell(2, 3);
    ASSERT_NEAR(TypeParam(-1), z_ndc, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, OrthographicShouldMapFarToOne) {
    auto m = Matrix4<TypeParam>::orthographic(TypeParam(-2), TypeParam(2), TypeParam(-2),
                                              TypeParam(2), TypeParam(1), TypeParam(10));
    TypeParam z_ndc = m.cell(2, 2) * TypeParam(10) + m.cell(2, 3);
    ASSERT_NEAR(TypeParam(1), z_ndc, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, OrthographicShouldMapRightEdgeXToOne) {
    auto m = Matrix4<TypeParam>::orthographic(TypeParam(-2), TypeParam(2), TypeParam(-2),
                                              TypeParam(2), TypeParam(1), TypeParam(10));
    TypeParam x_ndc = m.cell(0, 0) * TypeParam(2) + m.cell(0, 3);
    ASSERT_NEAR(TypeParam(1), x_ndc, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, OrthographicShouldMapLeftEdgeXToMinusOne) {
    auto m = Matrix4<TypeParam>::orthographic(TypeParam(-2), TypeParam(2), TypeParam(-2),
                                              TypeParam(2), TypeParam(1), TypeParam(10));
    TypeParam x_ndc = m.cell(0, 0) * TypeParam(-2) + m.cell(0, 3);
    ASSERT_NEAR(TypeParam(-1), x_ndc, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, FrustumShouldMapNearPlaneToMinusOne) {
    auto m = Matrix4<TypeParam>::frustum(TypeParam(-1), TypeParam(1), TypeParam(-1), TypeParam(1),
                                         TypeParam(1), TypeParam(10));
    TypeParam z_clip = m.cell(2, 2) * TypeParam(1) + m.cell(2, 3) * TypeParam(1);
    TypeParam w_clip = m.cell(3, 2) * TypeParam(1);
    ASSERT_NEAR(TypeParam(-1), z_clip / w_clip, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, FrustumShouldMapFarPlaneToOne) {
    auto m = Matrix4<TypeParam>::frustum(TypeParam(-1), TypeParam(1), TypeParam(-1), TypeParam(1),
                                         TypeParam(1), TypeParam(10));
    TypeParam z_clip = m.cell(2, 2) * TypeParam(10) + m.cell(2, 3) * TypeParam(1);
    TypeParam w_clip = m.cell(3, 2) * TypeParam(10);
    ASSERT_NEAR(TypeParam(1), z_clip / w_clip, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, FrustumShouldMatchPerspectiveForSymmetricCase) {
    // frustum(-1,1,-1,1,1,10) == perspective(90°, 1, 1, 10) because
    // tan(45°) = 1, so half-width = near * tan(fovY/2) = 1 * 1 = 1
    auto fov = Angle<TypeParam>::fromDegrees(90);
    auto mp = Matrix4<TypeParam>::perspective(fov, TypeParam(1), TypeParam(1), TypeParam(10));
    auto mf = Matrix4<TypeParam>::frustum(TypeParam(-1), TypeParam(1), TypeParam(-1), TypeParam(1),
                                          TypeParam(1), TypeParam(10));
    ASSERT_MATRIX_NEAR(mp, mf, TypeParam(0.0001));
  }

  TYPED_TEST(Matrix4Test, TransformPointShouldMatchHomogeneousPathForAffineMatrix) {
    // Verify bit-identical result against the full Matrix4 * Vector4 path.
    Matrix4<TypeParam> m(TypeParam(0.866), TypeParam(-0.5), TypeParam(0), TypeParam(1),
                         TypeParam(0.5), TypeParam(0.866), TypeParam(0), TypeParam(2), TypeParam(0),
                         TypeParam(0), TypeParam(1), TypeParam(3), TypeParam(0), TypeParam(0),
                         TypeParam(0), TypeParam(1));
    Vector3<TypeParam> p(TypeParam(4), TypeParam(5), TypeParam(6));
    Vector3<TypeParam> fast = m.transformPoint(p);
    Vector3<TypeParam> full = Vector3<TypeParam>(m * Vector4<TypeParam>(p));
    ASSERT_EQ(fast.x(), full.x());
    ASSERT_EQ(fast.y(), full.y());
    ASSERT_EQ(fast.z(), full.z());
  }

  TYPED_TEST(Matrix4Test, TransformDirectionShouldMatchHomogeneousPathForAffineMatrix) {
    // Verify bit-identical result against the full Matrix4 * Vector4(d, 0) path.
    Matrix4<TypeParam> m(TypeParam(0.866), TypeParam(-0.5), TypeParam(0), TypeParam(1),
                         TypeParam(0.5), TypeParam(0.866), TypeParam(0), TypeParam(2), TypeParam(0),
                         TypeParam(0), TypeParam(1), TypeParam(3), TypeParam(0), TypeParam(0),
                         TypeParam(0), TypeParam(1));
    Vector3<TypeParam> d(TypeParam(1), TypeParam(0), TypeParam(0));
    Vector3<TypeParam> fast = m.transformDirection(d);
    Vector4<TypeParam> v4(d.x(), d.y(), d.z(), TypeParam(0));
    Vector3<TypeParam> full = Vector3<TypeParam>(m * v4);
    ASSERT_EQ(fast.x(), full.x());
    ASSERT_EQ(fast.y(), full.y());
    ASSERT_EQ(fast.z(), full.z());
  }

  TYPED_TEST(Matrix4Test, TransformPointShouldApplyTranslation) {
    // Translation must affect points (w=1).
    auto m = Matrix4<TypeParam>::translate(TypeParam(10), TypeParam(20), TypeParam(30));
    Vector3<TypeParam> p(TypeParam(1), TypeParam(2), TypeParam(3));
    Vector3<TypeParam> result = m.transformPoint(p);
    ASSERT_EQ(TypeParam(11), result.x());
    ASSERT_EQ(TypeParam(22), result.y());
    ASSERT_EQ(TypeParam(33), result.z());
  }

  TYPED_TEST(Matrix4Test, TransformDirectionShouldIgnoreTranslation) {
    // Translation must not affect directions (w=0).
    auto m = Matrix4<TypeParam>::translate(TypeParam(10), TypeParam(20), TypeParam(30));
    Vector3<TypeParam> d(TypeParam(1), TypeParam(0), TypeParam(0));
    Vector3<TypeParam> result = m.transformDirection(d);
    ASSERT_EQ(TypeParam(1), result.x());
    ASSERT_EQ(TypeParam(0), result.y());
    ASSERT_EQ(TypeParam(0), result.z());
  }

  TYPED_TEST(Matrix4Test, TransformPointShouldReturnInputForIdentity) {
    Matrix4<TypeParam> m;
    Vector3<TypeParam> p(TypeParam(3), TypeParam(7), TypeParam(-2));
    ASSERT_EQ(p, m.transformPoint(p));
  }

  TYPED_TEST(Matrix4Test, TransformDirectionShouldReturnInputForIdentity) {
    Matrix4<TypeParam> m;
    Vector3<TypeParam> d(TypeParam(0), TypeParam(1), TypeParam(0));
    ASSERT_EQ(d, m.transformDirection(d));
  }
}

namespace MatrixTest {

  TYPED_TEST(MatrixTest, LUReconstructsPivotedMatrix3) {
    Matrix3<TypeParam> matrix(TypeParam(2), TypeParam(1), TypeParam(1), TypeParam(4), TypeParam(-6),
                              TypeParam(0), TypeParam(-2), TypeParam(7), TypeParam(2));

    const auto decomposition = matrix.luDecomposition();

    ASSERT_FALSE(decomposition.singular);
    ASSERT_MATRIX_NEAR(decomposition.permutation() * matrix,
                       decomposition.lower() * decomposition.upper(), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(-16), decomposition.determinant(), TypeParam(0.0001));
  }

  TYPED_TEST(MatrixTest, LUSolvesCanonicalSystem4) {
    Matrix4<TypeParam> matrix(TypeParam(3), TypeParam(0), TypeParam(2), TypeParam(-1), TypeParam(1),
                              TypeParam(2), TypeParam(0), TypeParam(-2), TypeParam(4), TypeParam(0),
                              TypeParam(6), TypeParam(-3), TypeParam(5), TypeParam(0), TypeParam(2),
                              TypeParam(0));
    Vector4<TypeParam> expected(TypeParam(1), TypeParam(2), TypeParam(-1), TypeParam(3));
    Vector4<TypeParam> rhs = matrix * expected;

    const auto decomposition = matrix.luDecomposition();

    ASSERT_FALSE(decomposition.singular);
    const Vector4<TypeParam> actual = decomposition.solve(rhs);
    for (int i = 0; i != 4; ++i) {
      ASSERT_NEAR(expected[i], actual[i], TypeParam(0.0001));
    }
  }

  TYPED_TEST(MatrixTest, QRReconstructsCanonicalMatrix3WithOrthonormalQ) {
    Matrix3<TypeParam> matrix(TypeParam(12), TypeParam(-51), TypeParam(4), TypeParam(6),
                              TypeParam(167), TypeParam(-68), TypeParam(-4), TypeParam(24),
                              TypeParam(-41));

    const auto decomposition = matrix.qrDecomposition();

    Matrix3<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, decomposition.q.transposed() * decomposition.q, TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(matrix, decomposition.q * decomposition.r, TypeParam(0.001));
    ASSERT_NEAR(TypeParam(14), std::abs(decomposition.r[0][0]), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(175), std::abs(decomposition.r[1][1]), TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(35), std::abs(decomposition.r[2][2]), TypeParam(0.0001));
  }

  TYPED_TEST(MatrixTest, SVDReconstructsDiagonalMatrix3) {
    Matrix3<TypeParam> matrix(TypeParam(3), TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(2),
                              TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(1));

    const auto decomposition = matrix.svdDecomposition();

    Matrix3<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, decomposition.u.transposed() * decomposition.u, TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(identity, decomposition.v.transposed() * decomposition.v, TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(3), decomposition.singularValues[0], TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(2), decomposition.singularValues[1], TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(1), decomposition.singularValues[2], TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(matrix,
                       decomposition.u * decomposition.sigma() * decomposition.v.transposed(),
                       TypeParam(0.0001));
  }

  TYPED_TEST(MatrixTest, SVDReconstructsGeneralMatrix4) {
    Matrix4<TypeParam> matrix(TypeParam(1), TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0),
                              TypeParam(0), TypeParam(2), TypeParam(0), TypeParam(0), TypeParam(3),
                              TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0),
                              TypeParam(-4));

    const auto decomposition = matrix.svdDecomposition();

    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, decomposition.u.transposed() * decomposition.u, TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(identity, decomposition.v.transposed() * decomposition.v, TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(4), decomposition.singularValues[0], TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(3), decomposition.singularValues[1], TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(2), decomposition.singularValues[2], TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(1), decomposition.singularValues[3], TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(matrix,
                       decomposition.u * decomposition.sigma() * decomposition.v.transposed(),
                       TypeParam(0.0001));
  }

  TYPED_TEST(MatrixTest, SVDCompletesOrthonormalBasisForRankDeficientMatrix4) {
    Matrix4<TypeParam> matrix(TypeParam(1), TypeParam(2), TypeParam(0), TypeParam(0), TypeParam(2),
                              TypeParam(4), TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0),
                              TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0), TypeParam(0),
                              TypeParam(0));

    const auto decomposition = matrix.svdDecomposition();

    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, decomposition.u.transposed() * decomposition.u, TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(identity, decomposition.v.transposed() * decomposition.v, TypeParam(0.0001));
    ASSERT_MATRIX_NEAR(matrix,
                       decomposition.u * decomposition.sigma() * decomposition.v.transposed(),
                       TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(5), decomposition.singularValues[0], TypeParam(0.0001));
    ASSERT_NEAR(TypeParam(0), decomposition.singularValues[1], TypeParam(0.0001));
  }

  TYPED_TEST(MatrixTest, StableInverseMatchesBlockInverseForWellConditionedMatrix4) {
    Matrix4<TypeParam> matrix(TypeParam(0.866), TypeParam(-0.5), TypeParam(0), TypeParam(1),
                              TypeParam(0.5), TypeParam(0.866), TypeParam(0), TypeParam(2),
                              TypeParam(0), TypeParam(0), TypeParam(1), TypeParam(3), TypeParam(0),
                              TypeParam(0), TypeParam(0), TypeParam(1));

    ASSERT_MATRIX_NEAR(matrix.inverted(), matrix.stableInverse(), TypeParam(0.0001));
  }

  TYPED_TEST(MatrixTest, StableInverseKeepsSmallResidualForIllConditionedMatrix4) {
    Matrix4<TypeParam> matrix(TypeParam(1), TypeParam(0.999999), TypeParam(0), TypeParam(0),
                              TypeParam(0.999999), TypeParam(1), TypeParam(0), TypeParam(0),
                              TypeParam(0), TypeParam(0), TypeParam(1), TypeParam(0), TypeParam(0),
                              TypeParam(0), TypeParam(0), TypeParam(1));

    Matrix4<TypeParam> identity;
    ASSERT_MATRIX_NEAR(identity, matrix * matrix.stableInverse(), TypeParam(0.01));
  }

  TYPED_TEST(MatrixTest, FromColumnMajorTransposesTheSixteenValues) {
    std::array<TypeParam, 16> values{};
    for (int i = 0; i != 16; ++i)
      values[i] = TypeParam(i);

    const auto matrix = Matrix4<TypeParam>::fromColumnMajor(values);
    for (int column = 0; column != 4; ++column)
      for (int row = 0; row != 4; ++row)
        EXPECT_EQ(values[column * 4 + row], matrix[row][column]);
  }
}

TEST(MatrixNumerics, ObliqueLineReflectionAndProjection) {
  const Matrix2<double> reflection(-7.0 / 25, 24.0 / 25, 24.0 / 25, 7.0 / 25);
  const Matrix2<double> projection(9.0 / 25, 12.0 / 25, 12.0 / 25, 16.0 / 25);
  ASSERT_MATRIX_NEAR(reflection, Matrix2<double>::reflect(3, 4), 1e-14);
  ASSERT_MATRIX_NEAR(projection, Matrix2<double>::project(3, 4), 1e-14);
}

TEST(MatrixNumerics, DenseInverseWithRegularAndSingularLowerBlocks) {
  // Both full matrices are nonsingular. The second needs the cofactor fallback.
  for (double corner : {8.0, 6.0}) {
    const Matrix4<double> matrix(3, 7, 4, 2, 5, 3, 6, 9, 7, 8, 2, 4, 6, 4, 3, corner);
    EXPECT_EQ(std::max(22.0, 15 + corner), matrix.norm1());
    ASSERT_MATRIX_NEAR(Matrix4<double>(), matrix * matrix.inverted(), 1e-11);
  }
}

TEST(MatrixNumerics, AsymmetricClipVolumes) {
  const auto perspective = Matrix4<double>::perspective(Angle<double>::fromDegrees(60), 2, 3, 15);
  EXPECT_NEAR(std::sqrt(3.0) / 2, perspective[0][0], 1e-10);
  EXPECT_DOUBLE_EQ(-7.5, perspective[2][3]);
  const Matrix4<double> orthographic(0.25, 0, 0, -0.5, 0, 0.2, 0, -0.4, 0, 0, 1.0 / 6, -1.5, 0, 0,
                                     0, 1);
  const Matrix4<double> frustum(0.75, 0, -0.5, 0, 0, 0.6, -0.4, 0, 0, 0, 1.5, -7.5, 0, 0, 1, 0);
  ASSERT_MATRIX_NEAR(orthographic, Matrix4<double>::orthographic(-2, 6, -3, 7, 3, 15), 1e-14);
  ASSERT_MATRIX_NEAR(frustum, Matrix4<double>::frustum(-2, 6, -3, 7, 3, 15), 1e-14);
}

TEST(MatrixNumerics, ScaledRotationPreservesQuaternionSigns) {
  for (double sign : {-1.0, 1.0}) {
    const auto q = Quaternion<double>(1, 2, sign * 3, 4).normalized();
    auto matrix = q.toMatrix3();
    for (int col = 0; col < 3; ++col)
      matrix.setCol(col, matrix.col(col) * 16.0);
    const auto result = matrix.rotationQuaternion();
    EXPECT_NEAR(q.w(), result.w(), 1e-13);
    EXPECT_NEAR(q.x(), result.x(), 1e-13);
    EXPECT_NEAR(q.y(), result.y(), 1e-13);
    EXPECT_NEAR(q.z(), result.z(), 1e-13);
  }
}

TEST(MatrixNumerics, PivotTiesAndScaledTolerance) {
  const Matrix2<double> tied(2, 1, -2, 3);
  EXPECT_EQ(0, tied.luDecomposition().swapCount);
  const double epsilon = std::numeric_limits<double>::epsilon();
  const Matrix2<double> tiny(8, 0, 0, 16 * epsilon);
  EXPECT_TRUE(tiny.luDecomposition().singular);
  const Matrix2<double> dependent(8, 0, 0, -512 * epsilon);
  EXPECT_EQ(1, dependent.qrDecomposition().q[1][1]);
  EXPECT_EQ(1, dependent.svdDecomposition().u[1][1]);
}

TEST(MatrixNumerics, BasisSelectionRespectsPreferenceAndTolerance) {
  const Matrix3<double> identity;
  EXPECT_EQ(Vector3d(0, 1, 0), identity.orthogonalizedBasisVector(0, 1, 0));
  EXPECT_EQ(Vector3d(0, 0, 1), identity.orthogonalizedBasisVector(2, 0, 0));
  EXPECT_EQ(Vector3d::zero, identity.orthogonalizedBasisVector(0, 1, 1));
}

TEST(MatrixNumerics, NearSingularLowerBlockUsesCofactors) {
  const double delta = 64 * std::numeric_limits<double>::epsilon();
  const Matrix4<double> matrix(3, 7, 4, 2, 5, 3, 6, 9, 7, 8, 1, 2, 6, 4, 0.5, 1 + delta);
  ASSERT_MATRIX_NEAR(Matrix4<double>(), matrix * matrix.inverted(), 1e-11);
}

TEST(MatrixNumerics, JacobiRotationForEqualLengthColumns) {
  const Matrix2<double> matrix(2, 1, 1, 2);
  const auto svd = matrix.svdDecomposition();
  EXPECT_NEAR(3, svd.singularValues[0], 1e-13);
  EXPECT_NEAR(1, svd.singularValues[1], 1e-13);
  ASSERT_MATRIX_NEAR(matrix, svd.u * svd.sigma() * svd.v.transposed(), 1e-13);
}

TEST(MatrixNumerics, JacobiResolvesSmallCorrelation) {
  const Matrix2<double> matrix(2, 1e-10, 0, 4);
  const auto svd = matrix.svdDecomposition();
  EXPECT_NEAR(0, svd.u.col(0) * svd.u.col(1), 1e-15);
  ASSERT_MATRIX_NEAR(matrix, svd.u * svd.sigma() * svd.v.transposed(), 1e-14);
}

TEST(MatrixNumerics, IllConditionedTransformUsesPivotedInverse) {
  const Matrix4<double> matrix(1, 1, 1, 1, 1, 1.000001, 1, 1, 1, 1, 1.000002, 1, 1, 1, 1, 1.000003);
  ASSERT_MATRIX_NEAR(Matrix4<double>(), matrix * matrix.stableInverse(), 1e-8);
}

TEST(MatrixNumerics, JacobiSkipsCorrelationsBelowRelativeTolerance) {
  const double epsilon = std::numeric_limits<double>::epsilon();
  const Matrix2<double> matrix(2, 1024 * epsilon, 0, 4);
  const auto svd = matrix.svdDecomposition();
  EXPECT_EQ(0, svd.v[0][0]);
  EXPECT_EQ(1, svd.v[1][0]);
}

TEST(MatrixNumerics, JacobiThresholdsIncludeEquality) {
  const double tolerance = 64 * std::numeric_limits<double>::epsilon();
  // The second column has length exactly tolerance, with a nonzero projection.
  const Matrix2<double> small(1, 0.6 * tolerance, 0, 0.8 * tolerance);
  EXPECT_EQ(0, small.svdDecomposition().v[0][1]);
  // Unit floor on the matrix norm. Both squared column lengths round to 1/4.
  const Matrix2<double> correlated(0.5, 0.5 * tolerance, 0, 0.5);
  EXPECT_EQ(0, correlated.svdDecomposition().v[0][1]);
}

TEST(MatrixNumerics, StableInverseKeepsBlockResultAtConditionLimit) {
  const Matrix4<double> matrix(100000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 2, 0, 0, 3, 10);
  const auto block = matrix.inverted();
  ASSERT_EQ(100000, matrix.norm1() * block.norm1());
  EXPECT_EQ(block[2][2], matrix.stableInverse()[2][2]);
}
