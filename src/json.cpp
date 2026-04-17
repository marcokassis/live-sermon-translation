#include "json.hpp"

#include <cctype>
#include <cmath>
#include <sstream>

namespace lst::json {

namespace {

class Parser {
public:
    explicit Parser(std::string_view input) : input_(input) {}

    Value parse_value() {
        skip_ws();
        if (match("null")) {
            return Value(nullptr);
        }
        if (match("true")) {
            return Value(true);
        }
        if (match("false")) {
            return Value(false);
        }
        if (peek() == '"') {
            return Value(parse_string());
        }
        if (peek() == '[') {
            return Value(parse_array());
        }
        if (peek() == '{') {
            return Value(parse_object());
        }
        if (peek() == '-' || std::isdigit(static_cast<unsigned char>(peek()))) {
            return Value(parse_number());
        }
        throw std::runtime_error("invalid JSON value");
    }

    void ensure_done() {
        skip_ws();
        if (!eof()) {
            throw std::runtime_error("unexpected trailing JSON content");
        }
    }

private:
    char peek() const {
        return eof() ? '\0' : input_[pos_];
    }

    bool eof() const {
        return pos_ >= input_.size();
    }

    void skip_ws() {
        while (!eof() && std::isspace(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
    }

    bool match(std::string_view token) {
        skip_ws();
        if (input_.substr(pos_, token.size()) == token) {
            pos_ += token.size();
            return true;
        }
        return false;
    }

    void consume(char expected) {
        skip_ws();
        if (peek() != expected) {
            throw std::runtime_error("unexpected JSON character");
        }
        ++pos_;
    }

    std::string parse_string() {
        consume('"');
        std::string out;
        while (!eof()) {
            char c = input_[pos_++];
            if (c == '"') {
                return out;
            }
            if (c == '\\') {
                if (eof()) {
                    throw std::runtime_error("unterminated JSON escape");
                }
                char escaped = input_[pos_++];
                switch (escaped) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default: throw std::runtime_error("unsupported JSON escape");
                }
            } else {
                out.push_back(c);
            }
        }
        throw std::runtime_error("unterminated JSON string");
    }

    double parse_number() {
        skip_ws();
        std::size_t start = pos_;
        if (peek() == '-') {
            ++pos_;
        }
        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            ++pos_;
        }
        if (peek() == '.') {
            ++pos_;
            while (std::isdigit(static_cast<unsigned char>(peek()))) {
                ++pos_;
            }
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') {
                ++pos_;
            }
            while (std::isdigit(static_cast<unsigned char>(peek()))) {
                ++pos_;
            }
        }
        return std::stod(std::string(input_.substr(start, pos_ - start)));
    }

    Value::Array parse_array() {
        consume('[');
        Value::Array values;
        skip_ws();
        if (peek() == ']') {
            ++pos_;
            return values;
        }
        while (true) {
            values.push_back(parse_value());
            skip_ws();
            if (peek() == ']') {
                ++pos_;
                return values;
            }
            consume(',');
        }
    }

    Value::Object parse_object() {
        consume('{');
        Value::Object values;
        skip_ws();
        if (peek() == '}') {
            ++pos_;
            return values;
        }
        while (true) {
            std::string key = parse_string();
            consume(':');
            values.emplace(std::move(key), parse_value());
            skip_ws();
            if (peek() == '}') {
                ++pos_;
                return values;
            }
            consume(',');
        }
    }

    std::string_view input_;
    std::size_t pos_ = 0;
};

std::string escape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string indent(int amount) {
    return std::string(static_cast<std::size_t>(amount), ' ');
}

}  // namespace

Value::Value() : storage_(nullptr) {}
Value::Value(std::nullptr_t value) : storage_(value) {}
Value::Value(bool value) : storage_(value) {}
Value::Value(double value) : storage_(value) {}
Value::Value(int value) : storage_(static_cast<double>(value)) {}
Value::Value(std::string value) : storage_(std::move(value)) {}
Value::Value(const char* value) : storage_(std::string(value)) {}
Value::Value(Array value) : storage_(std::move(value)) {}
Value::Value(Object value) : storage_(std::move(value)) {}

bool Value::is_null() const { return std::holds_alternative<std::nullptr_t>(storage_); }
bool Value::is_bool() const { return std::holds_alternative<bool>(storage_); }
bool Value::is_number() const { return std::holds_alternative<double>(storage_); }
bool Value::is_string() const { return std::holds_alternative<std::string>(storage_); }
bool Value::is_array() const { return std::holds_alternative<Array>(storage_); }
bool Value::is_object() const { return std::holds_alternative<Object>(storage_); }

bool Value::as_bool() const { return std::get<bool>(storage_); }
double Value::as_number() const { return std::get<double>(storage_); }
const std::string& Value::as_string() const { return std::get<std::string>(storage_); }
const Value::Array& Value::as_array() const { return std::get<Array>(storage_); }
const Value::Object& Value::as_object() const { return std::get<Object>(storage_); }
Value::Array& Value::as_array() { return std::get<Array>(storage_); }
Value::Object& Value::as_object() { return std::get<Object>(storage_); }

const Value* Value::find(std::string_view key) const {
    if (!is_object()) {
        return nullptr;
    }
    const auto& object = as_object();
    auto it = object.find(std::string(key));
    return it == object.end() ? nullptr : &it->second;
}

std::string Value::stringify(int indent_level) const {
    if (is_null()) {
        return "null";
    }
    if (is_bool()) {
        return as_bool() ? "true" : "false";
    }
    if (is_number()) {
        std::ostringstream out;
        double value = as_number();
        if (std::floor(value) == value) {
            out << static_cast<long long>(value);
        } else {
            out << value;
        }
        return out.str();
    }
    if (is_string()) {
        return "\"" + escape(as_string()) + "\"";
    }
    if (is_array()) {
        const auto& array = as_array();
        if (array.empty()) {
            return "[]";
        }
        std::ostringstream out;
        out << "[\n";
        for (std::size_t i = 0; i < array.size(); ++i) {
            out << indent(indent_level + 2) << array[i].stringify(indent_level + 2);
            if (i + 1 != array.size()) {
                out << ",";
            }
            out << "\n";
        }
        out << indent(indent_level) << "]";
        return out.str();
    }
    const auto& object = as_object();
    if (object.empty()) {
        return "{}";
    }
    std::ostringstream out;
    out << "{\n";
    std::size_t index = 0;
    for (const auto& [key, value] : object) {
        out << indent(indent_level + 2) << "\"" << escape(key) << "\": " << value.stringify(indent_level + 2);
        if (++index != object.size()) {
            out << ",";
        }
        out << "\n";
    }
    out << indent(indent_level) << "}";
    return out.str();
}

Value parse(std::string_view input) {
    Parser parser(input);
    Value value = parser.parse_value();
    parser.ensure_done();
    return value;
}

}  // namespace lst::json
