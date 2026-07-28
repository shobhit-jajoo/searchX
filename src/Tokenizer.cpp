#include "Tokenizer.h"

#include <cctype>
#include <sstream>
#include <algorithm>

Tokenizer::Tokenizer() {
    stopwords_ = {
        "the", "is", "was", "were", "are", "and", "to", "of", "for",
        "a", "an", "in", "on", "at", "it", "this", "that", "be",
        "as", "by", "with", "or", "from", "has", "have", "had"
    };
}

bool Tokenizer::isStopword(const std::string& word) const {
    return stopwords_.find(word) != stopwords_.end();
}

std::vector<std::string> Tokenizer::tokenize(const std::string& text) const {
    // Lowercase + replace punctuation with spaces in one pass.
    std::string cleaned;
    cleaned.reserve(text.size());
    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            cleaned += static_cast<char>(std::tolower(c));
        } else {
            cleaned += ' ';
        }
    }

    std::vector<std::string> tokens;
    std::istringstream stream(cleaned);
    std::string word;
    while (stream >> word) {
        if (!isStopword(word)) {
            tokens.push_back(word);
        }
    }

    return tokens;
}
