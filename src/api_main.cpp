#include "SearchEngine.h"
#include "HttpServer.h"

#include <iostream>
#include <sstream>

namespace {

std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            default:   out += c;
        }
    }
    return out;
}

std::string jsonStringArray(const std::vector<std::string>& items) {
    std::ostringstream out;
    out << "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) out << ",";
        out << "\"" << jsonEscape(items[i]) << "\"";
    }
    out << "]";
    return out.str();
}

} // namespace

int main(int argc, char* argv[]) {
    std::string dataDir = (argc > 1) ? argv[1] : "sample_data";
    int port = (argc > 2) ? std::stoi(argv[2]) : 8080;

    SearchEngine engine;
    if (!engine.loadFromDirectory(dataDir)) {
        std::cerr << "No .txt documents found in '" << dataDir << "'.\n";
        return 1;
    }

    std::cout << "SearchX API: loaded " << engine.documentCount() << " documents, "
              << engine.vocabularySize() << " unique words "
              << "(indexed with " << engine.lastIndexThreadCount() << " thread(s)).\n";
    std::cout << "Endpoints:\n";
    std::cout << "  GET /search?q=machine+learning\n";
    std::cout << "  GET /phrase?q=machine+learning\n";
    std::cout << "  GET /autocomplete?prefix=mach\n";
    std::cout << "  GET /fuzzy?word=machne\n";
    std::cout << "  GET /stats\n";

    HttpServer server(port);

    server.setHandler([&engine](const std::string& path, const std::map<std::string, std::string>& params) -> std::string {
        if (path == "/search") {
            auto it = params.find("q");
            if (it == params.end() || it->second.empty()) {
                return R"({"error":"missing required query param 'q'"})";
            }
            auto hits = engine.search(it->second);
            std::vector<std::string> filenames;
            for (const auto& h : hits) filenames.push_back(h.filename);

            std::ostringstream out;
            out << R"({"query":")" << jsonEscape(it->second) << R"(","results":)"
                << jsonStringArray(filenames) << "}";
            return out.str();
        }

        if (path == "/phrase") {
            auto it = params.find("q");
            if (it == params.end() || it->second.empty()) {
                return R"({"error":"missing required query param 'q'"})";
            }
            auto results = engine.phraseSearch(it->second);
            std::ostringstream out;
            out << R"({"phrase":")" << jsonEscape(it->second) << R"(","results":)"
                << jsonStringArray(results) << "}";
            return out.str();
        }

        if (path == "/autocomplete") {
            auto it = params.find("prefix");
            if (it == params.end() || it->second.empty()) {
                return R"({"error":"missing required query param 'prefix'"})";
            }
            auto results = engine.autocomplete(it->second);
            std::ostringstream out;
            out << R"({"prefix":")" << jsonEscape(it->second) << R"(","suggestions":)"
                << jsonStringArray(results) << "}";
            return out.str();
        }

        if (path == "/fuzzy") {
            auto it = params.find("word");
            if (it == params.end() || it->second.empty()) {
                return R"({"error":"missing required query param 'word'"})";
            }
            auto results = engine.fuzzy(it->second);
            std::ostringstream out;
            out << R"({"word":")" << jsonEscape(it->second) << R"(","suggestions":)"
                << jsonStringArray(results) << "}";
            return out.str();
        }

        if (path == "/stats") {
            std::ostringstream out;
            out << "{"
                << R"("documents":)" << engine.documentCount() << ","
                << R"("vocabulary_size":)" << engine.vocabularySize() << ","
                << R"("index_threads_used":)" << engine.lastIndexThreadCount()
                << "}";
            return out.str();
        }

        return R"({"error":"unknown endpoint"})";
    });

    if (!server.run()) {
        std::cerr << "Failed to start server on port " << port << ".\n";
        return 1;
    }

    return 0;
}
