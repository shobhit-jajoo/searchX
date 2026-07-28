#pragma once

#include "DocumentReader.h"
#include "Tokenizer.h"
#include "InvertedIndex.h"
#include "Trie.h"
#include "FuzzyMatcher.h"
#include "LRUCache.h"

#include <string>
#include <vector>
#include <mutex>

// A single ranked search hit: the filename and its BM25 score.
struct SearchHit {
    std::string filename;
    double score;
};

// Wraps the whole SearchX pipeline (load, tokenize, index, rank, cache)
// behind one clean interface, so both the console app and the REST API
// can share the exact same engine instead of duplicating logic.
// Thread-safe for concurrent reads (the HTTP server may call these
// from multiple connection threads at once); loadFromDirectory() must
// finish before any concurrent queries start.
class SearchEngine {
public:
    SearchEngine();

    // Loads and indexes every .txt file in dirPath, using multiple
    // threads for tokenization. Returns false if no documents were found.
    bool loadFromDirectory(const std::string& dirPath);

    std::vector<SearchHit> search(const std::string& query);
    std::vector<std::string> phraseSearch(const std::string& query);
    std::vector<std::string> autocomplete(const std::string& prefix);
    std::vector<std::string> fuzzy(const std::string& word);

    size_t documentCount() const { return documentCount_; }
    size_t vocabularySize() const { return index_.vocabularySize(); }
    unsigned int lastIndexThreadCount() const { return lastThreadCount_; }
    double lastTokenizeMs() const { return lastTokenizeMs_; }
    double lastIndexMs() const { return lastIndexMs_; }

private:
    DocumentReader reader_;
    Tokenizer tokenizer_;
    InvertedIndex index_;
    Trie trie_;
    FuzzyMatcher fuzzyMatcher_;
    LRUCache<std::string, std::vector<int>> resultCache_;
    std::mutex cacheMutex_; // guards resultCache_ for concurrent HTTP requests

    size_t documentCount_ = 0;
    unsigned int lastThreadCount_ = 0;
    double lastTokenizeMs_ = 0.0;
    double lastIndexMs_ = 0.0;

    std::vector<std::string> filenamesFor(const std::vector<int>& docIds) const;
};
