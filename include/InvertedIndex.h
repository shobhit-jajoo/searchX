#pragma once

#include <string>
#include <vector>
#include <unordered_map>

// One entry in a word's posting list: which doc, and every token
// position where the word appears there.
struct Posting {
    int docId;
    std::vector<int> positions;

    int termFreq() const { return static_cast<int>(positions.size()); }
};

// Core data structure: word -> list of (doc, positions) postings.
class InvertedIndex {
public:
    // Adds one document's tokens to the index under the given doc ID.
    void addDocument(int docId, const std::vector<std::string>& tokens);

    // Returns doc IDs containing this single word (empty if none).
    std::vector<int> search(const std::string& word) const;

    // Returns doc IDs containing ALL given words (basic AND search).
    std::vector<int> searchAll(const std::vector<std::string>& words) const;

    // Returns doc IDs containing ALL given words, ranked best-first by BM25.
    std::vector<int> searchRanked(const std::vector<std::string>& words) const;

    // Returns doc IDs where the words appear consecutively, in this exact order
    // (e.g. phraseWords = {"machine","learning"} matches "...machine learning...").
    // Note: positions are based on the post-stopword-removal token stream.
    std::vector<int> phraseSearch(const std::vector<std::string>& phraseWords) const;

    size_t vocabularySize() const { return index_.size(); }
    size_t documentCount() const { return docLengths_.size(); }

private:
    std::unordered_map<std::string, std::vector<Posting>> index_;
    std::unordered_map<int, int> docLengths_;   // docId -> number of tokens
    double totalTokens_ = 0.0;

    double averageDocLength() const;
    double bm25Score(int docId, const std::vector<std::string>& words) const;
    const std::vector<Posting>* postingsFor(const std::string& word) const;
};
