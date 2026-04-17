#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace lst::json {

class Value {
public:
    using Object = std::map<std::string, Value>;
    using Array = std::vector<Value>;
    using Storage = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

    Value();
    Value(std::nullptr_t value);
    Value(bool value);
    Value(double value);
    Value(int value);
    Value(std::string value);
    Value(const char* value);
    Value(Array value);
    Value(Object value);

    bool is_null() const;
    bool is_bool() const;
    bool is_number() const;
    bool is_string() const;
    bool is_array() const;
    bool is_object() const;

    bool as_bool() const;
    double as_number() const;
    const std::string& as_string() const;
    const Array& as_array() const;
    const Object& as_object() const;
    Array& as_array();
    Object& as_object();

    const Value* find(std::string_view key) const;
    std::string stringify(int indent = 0) const;

private:
    Storage storage_;
};

Value parse(std::string_view input);

}  // namespace lst::json
