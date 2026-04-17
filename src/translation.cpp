#include "translation.hpp"

#include <algorithm>
#include <unordered_map>

namespace lst {

namespace {

class DemoTranslator final : public Translator {
public:
    std::string translate(const TranslationRequest& request, const Glossary& glossary) override {
        const std::string direction = request.source_language + "->" + request.target_language;
        if (std::string exact = glossary.apply_exact(request.text, direction); exact != request.text) {
            return exact;
        }

        auto dictionary = dictionary_for(direction);
        auto it = dictionary.find(request.text);
        if (it != dictionary.end()) {
            return it->second;
        }

        return "[demo " + direction + "] " + request.text;
    }

    std::string backend_name() const override {
        return "demo";
    }

private:
    static const std::unordered_map<std::string, std::string>& dictionary_for(const std::string& direction) {
        static const std::unordered_map<std::string, std::string> ar_en{
            {"السلام للجميع", "Peace be with you all"},
            {"السلام لجميعكم", "Peace be with you all"},
            {"والدة الإله", "Theotokos"},
            {"ضابط الكل", "Pantocrator"},
            {"لنصل", "Let us pray"},
        };
        static const std::unordered_map<std::string, std::string> en_ar{
            {"Peace be with you all", "السلام لجميعكم"},
            {"Theotokos", "والدة الإله"},
            {"Pantocrator", "ضابط الكل"},
            {"Let us pray", "لنصل"},
        };
        if (direction == "ar->en") {
            return ar_en;
        }
        return en_ar;
    }
};

class NllbTranslator final : public Translator {
public:
    explicit NllbTranslator(TranslationConfig config) : config_(std::move(config)) {}

    std::string translate(const TranslationRequest& request, const Glossary& glossary) override {
        const std::string direction = request.source_language + "->" + request.target_language;
        if (std::string exact = glossary.apply_exact(request.text, direction); exact != request.text) {
            return exact;
        }

        // Placeholder for a future real NLLB runner. It preserves the runtime boundary
        // without forcing the rest of the app to change when the backend is swapped in.
        return "[nllb pending model=" + config_.model_path + "] " + request.text;
    }

    std::string backend_name() const override {
        return "nllb";
    }

private:
    TranslationConfig config_;
};

}  // namespace

std::unique_ptr<Translator> make_translator(const TranslationConfig& config) {
    if (config.backend == "nllb") {
        return std::make_unique<NllbTranslator>(config);
    }
    return std::make_unique<DemoTranslator>();
}

}  // namespace lst
