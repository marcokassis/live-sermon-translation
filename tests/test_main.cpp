#include "config.hpp"
#include "glossary.hpp"
#include "json.hpp"
#include "translation.hpp"

#include <cassert>

int main() {
    {
        lst::json::Value value = lst::json::parse(R"({"name":"sermon","items":[1,true,"ok"]})");
        assert(value.find("name") != nullptr);
        assert(value.find("items")->as_array().size() == 3);
    }

    {
        lst::Glossary glossary;
        glossary.add(lst::GlossaryEntry{
            .source_phrase = "Theotokos",
            .target_phrase = "والدة الإله",
            .direction = "en->ar",
            .protected_term = false,
            .priority = 100,
        });
        auto translator = lst::make_translator(lst::TranslationConfig{.backend = "demo"});
        std::string output = translator->translate(
            lst::TranslationRequest{
                .text = "Theotokos",
                .source_language = "en",
                .target_language = "ar",
            },
            glossary);
        assert(output == "والدة الإله");
    }

    {
        lst::AppConfig config = lst::default_config();
        lst::json::Value serialized = lst::to_json(config);
        assert(serialized.find("session") != nullptr);
    }

    return 0;
}
