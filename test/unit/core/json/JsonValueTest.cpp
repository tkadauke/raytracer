#include <gtest/gtest.h>

#include "core/json/JsonValue.h"

#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
  struct StatefulTransform {
    QString operator()(int value) & { return QString::number(value + calls++); }
    QString operator()(int) && = delete;

    int calls = 0;
  };
}

TEST(JsonValueTest, ConvertsVector3ToAndFromJsonArray) {
  const Vector3d vector(1.5, -2.0, 3.25);

  const QJsonArray json = core::json::vector3ToJsonArray(vector);

  ASSERT_EQ(3, json.size());
  EXPECT_DOUBLE_EQ(1.5, json[0].toDouble());
  EXPECT_DOUBLE_EQ(-2.0, json[1].toDouble());
  EXPECT_DOUBLE_EQ(3.25, json[2].toDouble());
  EXPECT_EQ(vector, core::json::vector3FromJsonArray(json));
}

TEST(JsonValueTest, ConvertsColorToAndFromJsonArray) {
  const Colord color(0.25, 0.5, 0.75);

  const QJsonArray json = core::json::colorToJsonArray(color);

  ASSERT_EQ(3, json.size());
  EXPECT_DOUBLE_EQ(0.25, json[0].toDouble());
  EXPECT_DOUBLE_EQ(0.5, json[1].toDouble());
  EXPECT_DOUBLE_EQ(0.75, json[2].toDouble());
  EXPECT_EQ(color, core::json::colorFromJsonArray(json));
}

TEST(JsonValueTest, ExtractsStrictScalarValues) {
  EXPECT_EQ(true, core::json::booleanValue(QJsonValue(true)));
  EXPECT_EQ(2.5, core::json::numberValue(QJsonValue(2.5)));
  EXPECT_EQ(2.5, core::json::finiteNumberValue(QJsonValue(2.5)));
  EXPECT_EQ(42, core::json::integerValue<int>(QJsonValue(42.0)));
  EXPECT_EQ(QString("value"), core::json::stringValue(QJsonValue("value")));
}

TEST(JsonValueTest, RejectsScalarValuesWithWrongJsonTypes) {
  EXPECT_FALSE(core::json::booleanValue(QJsonValue(1)).has_value());
  EXPECT_FALSE(core::json::numberValue(QJsonValue("2.5")).has_value());
  EXPECT_FALSE(core::json::finiteNumberValue(QJsonValue("2.5")).has_value());
  EXPECT_FALSE(core::json::integerValue<int>(QJsonValue(true)).has_value());
  EXPECT_FALSE(core::json::stringValue(QJsonValue(42)).has_value());
}

TEST(JsonValueTest, RejectsNonFiniteFractionalAndOutOfRangeIntegers) {
  EXPECT_FALSE(
    core::json::finiteNumberValue(QJsonValue(std::numeric_limits<double>::infinity())).has_value());
  EXPECT_FALSE(core::json::integerValue<int>(QJsonValue(1.5)).has_value());
  EXPECT_FALSE(core::json::integerValue<int>(
                 QJsonValue(static_cast<double>(std::numeric_limits<int>::max()) + 1.0))
                 .has_value());
}

TEST(JsonValueTest, ExtractsSigned64BitValuesAtRepresentableBoundaries) {
  const double upperExclusive = std::ldexp(1.0, 63);
  const double largestRepresentable = std::nextafter(upperExclusive, 0.0);

  EXPECT_EQ(static_cast<std::int64_t>(largestRepresentable),
            core::json::integerValue<std::int64_t>(QJsonValue(largestRepresentable)));
  EXPECT_EQ(std::numeric_limits<std::int64_t>::min(),
            core::json::integerValue<std::int64_t>(QJsonValue(-upperExclusive)));
  EXPECT_FALSE(core::json::integerValue<std::int64_t>(QJsonValue(upperExclusive)).has_value());
  EXPECT_FALSE(core::json::integerValue<std::int64_t>(QJsonValue(-std::nextafter(
                 upperExclusive, std::numeric_limits<double>::infinity())))
                 .has_value());
}

TEST(JsonValueTest, ExtractsUnsigned64BitValuesAtRepresentableBoundaries) {
  const double upperExclusive = std::ldexp(1.0, 64);
  const double largestRepresentable = std::nextafter(upperExclusive, 0.0);

  EXPECT_EQ(static_cast<std::uint64_t>(largestRepresentable),
            core::json::integerValue<std::uint64_t>(QJsonValue(largestRepresentable)));
  EXPECT_EQ(0u, core::json::integerValue<std::uint64_t>(QJsonValue(0.0)));
  EXPECT_FALSE(core::json::integerValue<std::uint64_t>(QJsonValue(upperExclusive)).has_value());
  EXPECT_FALSE(core::json::integerValue<std::uint64_t>(QJsonValue(-1.0)).has_value());
}

TEST(JsonValueTest, ConvertsRangeWithTransformationToJsonArray) {
  const std::array<int, 3> values{1, 2, 3};

  const auto json = core::json::transformedRangeToJsonArray(
    values, [](int value) { return QString::number(value * 2); });

  EXPECT_EQ((QJsonArray{"2", "4", "6"}), json);
}

TEST(JsonValueTest, ReusesTemporaryTransformAsLvalue) {
  const std::array<int, 3> values{1, 2, 3};

  const auto json = core::json::transformedRangeToJsonArray(values, StatefulTransform{});

  EXPECT_EQ((QJsonArray{"1", "3", "5"}), json);
}

TEST(JsonValueTest, RequiresNumberArrayWithExpectedSize) {
  const QJsonValue value(QJsonArray{1.0, 2.0, 3.0});

  const QJsonArray result = core::json::requireNumberArray(
    value, 3, "not-array", "wrong-size", "not-number",
    [](std::optional<int>, const char*) { throw std::runtime_error("unexpected error"); });

  ASSERT_EQ(3, result.size());
  EXPECT_DOUBLE_EQ(1.0, result[0].toDouble());
  EXPECT_DOUBLE_EQ(2.0, result[1].toDouble());
  EXPECT_DOUBLE_EQ(3.0, result[2].toDouble());
}

TEST(JsonValueTest, RequiresTypedNumberArrayWithExpectedSize) {
  const QJsonValue value(QJsonArray{1.0, 2.0, 3.0});

  const auto result = core::json::requireNumberArray<3>(
    value, "not-array", "wrong-size", "not-number",
    [](std::optional<int>, const char*) { throw std::runtime_error("unexpected error"); });

  ASSERT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(1.0, result->at(0));
  EXPECT_DOUBLE_EQ(2.0, result->at(1));
  EXPECT_DOUBLE_EQ(3.0, result->at(2));
}

TEST(JsonValueTest, ConvertsJsonArrayToConstructibleValue) {
  const QJsonArray value{1.0, 2.0, 3.0, 4.0};

  const auto result = core::json::valueFromJsonArray<Vector4d, 4>(value);

  EXPECT_EQ(Vector4d(1.0, 2.0, 3.0, 4.0), result);
}

TEST(JsonValueTest, RequiresVector3FromJsonValue) {
  const QJsonValue value(QJsonArray{1.0, 2.0, 3.0});

  const Vector3d result = core::json::requireVector3(
    value, "not-array", "wrong-size", "not-number",
    [](std::optional<int>, const char*) { throw std::runtime_error("unexpected error"); });

  EXPECT_EQ(Vector3d(1.0, 2.0, 3.0), result);
}

TEST(JsonValueTest, RequiresConstructibleValueFromJsonValue) {
  const QJsonValue value(QJsonArray{1.0, 2.0, 3.0, 4.0});

  const Vector4d result = core::json::requireValue<Vector4d, 4>(
    value, "not-array", "wrong-size", "not-number",
    [](std::optional<int>, const char*) { throw std::runtime_error("unexpected error"); });

  EXPECT_EQ(Vector4d(1.0, 2.0, 3.0, 4.0), result);
}

TEST(JsonValueTest, RequiresColorFromJsonValue) {
  const QJsonValue value(QJsonArray{0.25, 0.5, 0.75});

  const Colord result = core::json::requireColor(
    value, "not-array", "wrong-size", "not-number",
    [](std::optional<int>, const char*) { throw std::runtime_error("unexpected error"); });

  EXPECT_EQ(Colord(0.25, 0.5, 0.75), result);
}

TEST(JsonValueTest, ConvertsStdArrayToJsonArray) {
  const auto result = core::json::numberArrayToJsonArray(std::array<double, 3>{1.0, 2.5, 4.0});

  ASSERT_EQ(3, result.size());
  EXPECT_DOUBLE_EQ(1.0, result[0].toDouble());
  EXPECT_DOUBLE_EQ(2.5, result[1].toDouble());
  EXPECT_DOUBLE_EQ(4.0, result[2].toDouble());
}

TEST(JsonValueTest, ConvertsStringRangeToJsonArray) {
  const std::vector<std::string> values{"alpha", "beta"};

  EXPECT_EQ((QJsonArray{"alpha", "beta"}), core::json::stringRangeToJsonArray(values));
}

TEST(JsonValueTest, SumsNumericJsonArrayAsRequestedType) {
  const QJsonArray json{1.0, 2.0, 3.0};

  EXPECT_EQ(6u, core::json::numberArraySum<unsigned int>(json));
}

TEST(JsonValueTest, ReturnsNumericJsonArrayBackAsRequestedType) {
  const QJsonArray json{1.25, 2.5, 3.75};

  EXPECT_DOUBLE_EQ(3.75, core::json::numberArrayBack<double>(json));
  EXPECT_EQ(3u, core::json::numberArrayBack<unsigned int>(json));
}

TEST(JsonValueTest, ReturnsZeroForEmptyNumericJsonArrayBack) {
  EXPECT_EQ(0u, core::json::numberArrayBack<unsigned int>(QJsonArray{}));
}

TEST(JsonValueTest, SummarizesNumericJsonArrayWithSeparatorAndEmptyText) {
  const QJsonArray json{1.0, 2.0, 3.0};

  EXPECT_EQ("1,2,3", core::json::numberArraySummary<unsigned int>(json, ",", "none"));
  EXPECT_EQ("1, 2, 3", core::json::numberArraySummary<unsigned int>(json, ", "));
  EXPECT_EQ("none", core::json::numberArraySummary<unsigned int>(QJsonArray{}, ",", "none"));
  EXPECT_EQ("", core::json::numberArraySummary<unsigned int>(QJsonArray{}, ", "));
}

TEST(JsonValueTest, ReportsNonNumericArrayIndex) {
  const QJsonValue value(QJsonArray{1.0, "two", 3.0});
  std::optional<int> failedIndex;
  const char* failedMessage = nullptr;

  core::json::requireNumberArray(value, 3, "not-array", "wrong-size", "not-number",
                                 [&](std::optional<int> index, const char* message) {
                                   failedIndex = index;
                                   failedMessage = message;
                                 });

  ASSERT_TRUE(failedIndex.has_value());
  EXPECT_EQ(1, *failedIndex);
  EXPECT_STREQ("not-number", failedMessage);
}

TEST(JsonValueTest, RequireVector3ReportsNonNumericArrayIndex) {
  const QJsonValue value(QJsonArray{1.0, "two", 3.0});
  std::optional<int> failedIndex;
  const char* failedMessage = nullptr;

  core::json::requireVector3(value, "not-array", "wrong-size", "not-number",
                             [&](std::optional<int> index, const char* message) {
                               failedIndex = index;
                               failedMessage = message;
                             });

  ASSERT_TRUE(failedIndex.has_value());
  EXPECT_EQ(1, *failedIndex);
  EXPECT_STREQ("not-number", failedMessage);
}
