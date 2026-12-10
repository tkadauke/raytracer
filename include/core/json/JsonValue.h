#pragma once

#include "core/Color.h"
#include "core/math/Vector.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QString>

#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

namespace core::json {

  /**
    * @returns whether @p value is finite and has no fractional part, i.e. it
    *   round-trips exactly through an integral type without truncation.
    */
  inline bool isIntegerValued(double value) {
    return std::isfinite(value) && std::floor(value) == value;
  }

  /** Returns a boolean only when @p value is a JSON boolean. */
  inline std::optional<bool> booleanValue(const QJsonValue& value) {
    return value.isBool() ? std::optional<bool>(value.toBool()) : std::nullopt;
  }

  /** Returns a number only when @p value is a JSON number. */
  inline std::optional<double> numberValue(const QJsonValue& value) {
    return value.isDouble() ? std::optional<double>(value.toDouble()) : std::nullopt;
  }

  /** Returns a finite number only when @p value is a JSON number. */
  inline std::optional<double> finiteNumberValue(const QJsonValue& value) {
    const auto number = numberValue(value);
    if (!number)
      return std::nullopt;
    return std::isfinite(*number) ? number : std::nullopt;
  }

  /**
    * Returns an integer when @p value is an exactly integral JSON number that
    * fits in the requested integer type.
    */
  template<class Integer>
  inline std::optional<Integer> integerValue(const QJsonValue& value) {
    static_assert(std::is_integral_v<Integer>, "Integer must be an integral type");
    static_assert(std::numeric_limits<Integer>::digits < std::numeric_limits<double>::max_exponent,
                  "Integer range must be representable as double bounds");
    if (!value.isDouble())
      return std::nullopt;
    const double number = value.toDouble();
    if (!isIntegerValued(number))
      return std::nullopt;

    // Integer maxima such as INT64_MAX are not exactly representable as
    // double: converting them rounds up to the first invalid value (2^63).
    // Power-of-two exclusive upper bounds are exact for every binary integer
    // type and keep the subsequent floating-to-integer conversion in range.
    const double upperExclusive =
      std::ldexp(1.0, static_cast<int>(std::numeric_limits<Integer>::digits));
    if constexpr (std::is_signed_v<Integer>) {
      if (number < -upperExclusive || number >= upperExclusive)
        return std::nullopt;
    } else if (number < 0.0 || number >= upperExclusive) {
      return std::nullopt;
    }
    return static_cast<Integer>(number);
  }

  /** Returns a string only when @p value is a JSON string. */
  inline std::optional<QString> stringValue(const QJsonValue& value) {
    return value.isString() ? std::optional<QString>(value.toString()) : std::nullopt;
  }

  template<class Message, class ErrorHandler>
  inline QJsonArray requireNumberArray(const QJsonValue& value, int expectedSize,
                                       Message arrayMessage, Message sizeMessage,
                                       Message numberMessage, ErrorHandler&& error) {
    if (!value.isArray()) {
      std::forward<ErrorHandler>(error)(std::nullopt, arrayMessage);
      return {};
    }

    const auto array = value.toArray();
    if (array.size() != expectedSize) {
      std::forward<ErrorHandler>(error)(std::nullopt, sizeMessage);
      return {};
    }

    for (int i = 0; i != expectedSize; ++i) {
      if (!array.at(i).isDouble()) {
        std::forward<ErrorHandler>(error)(i, numberMessage);
        return {};
      }
    }

    return array;
  }

  template<std::size_t Size>
  inline std::array<double, Size> numberArrayFromJsonArray(const QJsonArray& array) {
    std::array<double, Size> result{};
    for (std::size_t i = 0; i != Size; ++i)
      result[i] = array.at(static_cast<int>(i)).toDouble();
    return result;
  }

  /**
    * Converts any iterable range of numeric values (a @c std::vector, a
    * @c std::array, an @c std::initializer_list, ...) into a @c QJsonArray of
    * doubles.
    */
  template<class Container>
  inline QJsonArray numericRangeToJsonArray(const Container& values) {
    QJsonArray result;
    for (const auto& value : values)
      result.append(static_cast<double>(value));
    return result;
  }

  /** Converts an iterable range to a JSON array using @p transform for each value. */
  template<class Container, class Transform>
  inline QJsonArray transformedRangeToJsonArray(const Container& values, Transform&& transform) {
    QJsonArray result;
    for (const auto& value : values)
      result.append(transform(value));
    return result;
  }

  /** Converts an iterable range of std::string values into a JSON array. */
  template<class Container>
  inline QJsonArray stringRangeToJsonArray(const Container& values) {
    QJsonArray result;
    for (const auto& value : values)
      result.append(QString::fromStdString(value));
    return result;
  }

  template<class Source, std::size_t Size>
  inline QJsonArray numberArrayToJsonArray(const std::array<Source, Size>& values) {
    return numericRangeToJsonArray(values);
  }

  template<class Result>
  inline Result numberArraySum(const QJsonArray& array) {
    Result result = 0;
    for (const QJsonValue& value : array)
      result += static_cast<Result>(value.toDouble());
    return result;
  }

  template<class Result>
  inline Result numberArrayBack(const QJsonArray& array) {
    return array.isEmpty() ? Result(0) : static_cast<Result>(array.at(array.size() - 1).toDouble());
  }

  template<class Result>
  inline std::string numberArraySummary(const QJsonArray& array, const char* separator,
                                        const char* empty = "") {
    if (array.isEmpty())
      return empty;

    std::string result;
    for (int index = 0; index != array.size(); ++index) {
      if (!result.empty())
        result += separator;
      result += std::to_string(static_cast<Result>(array.at(index).toDouble()));
    }
    return result;
  }

  template<class Value, std::size_t Size>
  inline Value valueFromJsonArray(const QJsonArray& array) {
    static_assert(std::is_constructible_v<Value, std::array<double, Size>>,
                  "Value must be constructible from the requested numeric array size");
    return Value(numberArrayFromJsonArray<Size>(array));
  }

  template<std::size_t Size, class Message, class ErrorHandler>
  inline std::optional<std::array<double, Size>>
  requireNumberArray(const QJsonValue& value, Message arrayMessage, Message sizeMessage,
                     Message numberMessage, ErrorHandler&& error) {
    const auto array = requireNumberArray(value, static_cast<int>(Size), arrayMessage, sizeMessage,
                                          numberMessage, std::forward<ErrorHandler>(error));
    if (array.size() != static_cast<int>(Size))
      return std::nullopt;
    return numberArrayFromJsonArray<Size>(array);
  }

  template<class Value, std::size_t Size, class Message, class ErrorHandler>
  inline Value requireValue(const QJsonValue& value, Message arrayMessage, Message sizeMessage,
                            Message numberMessage, ErrorHandler&& error) {
    const auto values = requireNumberArray<Size>(value, arrayMessage, sizeMessage, numberMessage,
                                                 std::forward<ErrorHandler>(error));
    return values ? Value(*values) : Value();
  }

  inline QJsonArray vector3ToJsonArray(const Vector3d& value) {
    return numberArrayToJsonArray(value.toArray());
  }

  inline QJsonArray colorToJsonArray(const Colord& value) {
    return numberArrayToJsonArray(value.toArray());
  }

  inline Vector3d vector3FromJsonArray(const QJsonArray& array) {
    return valueFromJsonArray<Vector3d, 3>(array);
  }

  inline Colord colorFromJsonArray(const QJsonArray& array) {
    return valueFromJsonArray<Colord, 3>(array);
  }

  template<class Message, class ErrorHandler>
  inline Vector3d requireVector3(const QJsonValue& value, Message arrayMessage, Message sizeMessage,
                                 Message numberMessage, ErrorHandler&& error) {
    return requireValue<Vector3d, 3>(value, arrayMessage, sizeMessage, numberMessage,
                                     std::forward<ErrorHandler>(error));
  }

  template<class Message, class ErrorHandler>
  inline Colord requireColor(const QJsonValue& value, Message arrayMessage, Message sizeMessage,
                             Message numberMessage, ErrorHandler&& error) {
    return requireValue<Colord, 3>(value, arrayMessage, sizeMessage, numberMessage,
                                   std::forward<ErrorHandler>(error));
  }

}
