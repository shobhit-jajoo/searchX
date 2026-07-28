#pragma once

#include <string>
#include <unordered_map>

// Reads all .txt files from a directory into memory.
// Key = document ID (assigned in read order), Value = doc content.
class DocumentReader {
public:
    // Loads every .txt file found directly inside dirPath.
    // Returns doc ID -> raw text. Also fills idToFilename for display purposes.
    std::unordered_map<int, std::string> loadDocuments(const std::string& dirPath);

    // Maps doc ID -> original filename (populated after loadDocuments()).
    const std::unordered_map<int, std::string>& getFilenames() const { return idToFilename_; }

private:
    std::unordered_map<int, std::string> idToFilename_;
};
