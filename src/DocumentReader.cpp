#include "DocumentReader.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>

namespace fs = std::filesystem;

std::unordered_map<int, std::string> DocumentReader::loadDocuments(const std::string& dirPath) {
    std::unordered_map<int, std::string> docs;
    int nextId = 0;

    if (!fs::exists(dirPath) || !fs::is_directory(dirPath)) {
        std::cerr << "DocumentReader: directory not found: " << dirPath << "\n";
        return docs;
    }

    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".txt") continue;

        std::ifstream file(entry.path());
        if (!file.is_open()) {
            std::cerr << "DocumentReader: failed to open " << entry.path() << "\n";
            continue;
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();

        int id = nextId++;
        docs[id] = buffer.str();
        idToFilename_[id] = entry.path().filename().string();
    }

    return docs;
}
