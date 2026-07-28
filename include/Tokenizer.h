#pragma once

#include <string>
#include <vector>
#include <unordered_set>

// Turns raw text into a clean list of searchable words:
// lowercase -> strip punctuation -> split on whitespace -> drop stopwords.
class Tokenizer {
public:
    Tokenizer();

    std::vector<std::string> tokenize(const std::string& text) const;

private:
    std::unordered_set<std::string> stopwords_;

    bool isStopword(const std::string& word) const;
};
