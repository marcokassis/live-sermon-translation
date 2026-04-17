#pragma once

#include "config.hpp"
#include "glossary.hpp"

#include <memory>
#include <string>

namespace lst {

struct TranslationRequest {
    std::string text;
    std::string source_language;
    std::string target_language;
};

class Translator {
public:
    virtual ~Translator() = default;
    virtual std::string translate(const TranslationRequest& request, const Glossary& glossary) = 0;
    virtual std::string backend_name() const = 0;
};

std::unique_ptr<Translator> make_translator(const TranslationConfig& config);

}  // namespace lst
