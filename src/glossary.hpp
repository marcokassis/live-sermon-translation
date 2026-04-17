#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace lst {

struct GlossaryEntry {
    std::string source_phrase;
    std::string target_phrase;
    std::string direction = "both";
    bool protected_term = false;
    int priority = 0;
};

class Glossary {
public:
    void add(GlossaryEntry entry);
    void load_file(const std::filesystem::path& path);

    std::string apply_exact(const std::string& text, const std::string& direction) const;
    const std::vector<GlossaryEntry>& entries() const;

private:
    std::vector<GlossaryEntry> entries_;
};

}  // namespace lst
