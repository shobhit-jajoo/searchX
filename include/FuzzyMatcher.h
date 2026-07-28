#pragma once

#include <string>
#include <vector>

// Finds vocabulary words close to a misspelled query word using
// Levenshtein (edit) distance.
class FuzzyMatcher {
public:
    void addWord(const std::string& word);

    // Returns words within maxDistance edits of `word`, closest first,
    // capped at maxResults.
    std::vector<std::string> findClosest(const std::string& word,
                                          int maxDistance = 2,
                                          size_t maxResults = 5) const;

    // Classic Levenshtein edit distance between two strings.
    static int editDistance(const std::string& a, const std::string& b);

private:
    std::vector<std::string> vocabulary_;
};
