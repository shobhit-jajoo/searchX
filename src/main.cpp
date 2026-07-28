#include "SearchEngine.h"

#include <iostream>

int main(int argc, char* argv[]) {
    std::string dataDir = (argc > 1) ? argv[1] : "sample_data";

    SearchEngine engine;
    if (!engine.loadFromDirectory(dataDir)) {
        std::cerr << "No .txt documents found in '" << dataDir << "'.\n";
        return 1;
    }

    std::cout << "SearchX loaded " << engine.documentCount() << " documents, "
              << engine.vocabularySize() << " unique words.\n";
    std::cout << "  Indexed using " << engine.lastIndexThreadCount() << " thread(s): "
              << "tokenize=" << engine.lastTokenizeMs() << "ms, build=" << engine.lastIndexMs() << "ms.\n";
    std::cout << "Type a query to search, 'auto:<prefix>' for autocomplete, 'phrase:<words>' for exact phrase match,\n";
    std::cout << "or 'fuzzy:<word>' for typo-tolerant suggestions.\n";
    std::cout << "Type 'quit' to exit.\n";

    std::string line;
    while (true) {
        std::cout << "\n> ";
        if (!std::getline(std::cin, line)) break;
        if (line == "quit" || line == "exit") break;
        if (line.empty()) continue;

        if (line.rfind("phrase:", 0) == 0) {
            auto results = engine.phraseSearch(line.substr(7));
            if (results.empty()) {
                std::cout << "  No exact phrase matches.\n";
            } else {
                std::cout << "  " << results.size() << " exact match(es):\n";
                for (const auto& name : results) std::cout << "   - " << name << "\n";
            }
            continue;
        }

        if (line.rfind("fuzzy:", 0) == 0) {
            auto suggestions = engine.fuzzy(line.substr(6));
            if (suggestions.empty()) {
                std::cout << "  No close matches.\n";
            } else {
                std::cout << "  Did you mean:\n";
                for (const auto& s : suggestions) std::cout << "   - " << s << "\n";
            }
            continue;
        }

        if (line.rfind("auto:", 0) == 0) {
            auto suggestions = engine.autocomplete(line.substr(5));
            if (suggestions.empty()) {
                std::cout << "  No autocomplete matches.\n";
            } else {
                std::cout << "  Suggestions:\n";
                for (const auto& s : suggestions) std::cout << "   - " << s << "\n";
            }
            continue;
        }

        auto results = engine.search(line);
        if (results.empty()) {
            std::cout << "  No matches.\n";
            for (const auto& s : engine.fuzzy(line)) {
                std::cout << "  Did you mean '" << s << "'?\n";
                break;
            }
            continue;
        }

        std::cout << "  " << results.size() << " match(es), ranked by BM25:\n";
        int rank = 1;
        for (const auto& hit : results) std::cout << "   " << rank++ << ". " << hit.filename << "\n";
    }

    std::cout << "Goodbye.\n";
    return 0;
}
