#include "glossary.hpp"

#include "json.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace lst {

namespace {

std::string read_text(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open glossary: " + path.string());
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

bool matches_direction(const std::string& entry_direction, const std::string& requested_direction) {
    return entry_direction == "both" || entry_direction == requested_direction;
}

std::string string_or(const json::Value::Object& object, const std::string& key, const std::string& fallback) {
    auto it = object.find(key);
    if (it == object.end() || !it->second.is_string()) {
        return fallback;
    }
    return it->second.as_string();
}

bool bool_or(const json::Value::Object& object, const std::string& key, bool fallback) {
    auto it = object.find(key);
    if (it == object.end() || !it->second.is_bool()) {
        return fallback;
    }
    return it->second.as_bool();
}

int int_or(const json::Value::Object& object, const std::string& key, int fallback) {
    auto it = object.find(key);
    if (it == object.end() || !it->second.is_number()) {
        return fallback;
    }
    return static_cast<int>(it->second.as_number());
}

}  // namespace

void Glossary::add(GlossaryEntry entry) {
    entries_.push_back(std::move(entry));
    std::sort(entries_.begin(), entries_.end(), [](const GlossaryEntry& left, const GlossaryEntry& right) {
        return left.priority > right.priority;
    });
}

void Glossary::load_file(const std::filesystem::path& path) {
    json::Value root = json::parse(read_text(path));
    if (!root.is_array()) {
        throw std::runtime_error("glossary file must contain a JSON array");
    }
    for (const auto& item : root.as_array()) {
        if (!item.is_object()) {
            continue;
        }
        const auto& object = item.as_object();
        GlossaryEntry entry;
        entry.source_phrase = string_or(object, "source_phrase", "");
        entry.target_phrase = string_or(object, "target_phrase", "");
        entry.direction = string_or(object, "direction", "both");
        entry.protected_term = bool_or(object, "protected_term", false);
        entry.priority = int_or(object, "priority", 0);
        if (!entry.source_phrase.empty()) {
            add(std::move(entry));
        }
    }
}

std::string Glossary::apply_exact(const std::string& text, const std::string& direction) const {
    for (const auto& entry : entries_) {
        if (!matches_direction(entry.direction, direction)) {
            continue;
        }
        if (entry.source_phrase == text) {
            return entry.protected_term ? entry.source_phrase : entry.target_phrase;
        }
    }
    return text;
}

const std::vector<GlossaryEntry>& Glossary::entries() const {
    return entries_;
}

}  // namespace lst
