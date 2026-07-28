#include "SearchEngine.h"

#include <thread>
#include <chrono>
#include <unordered_set>
#include <algorithm>
#include <cctype>

SearchEngine::SearchEngine() : resultCache_(50) {}

namespace {
    std::string normalize(const std::string& s) {
        std::string out = s;
        for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    }
}

bool SearchEngine::loadFromDirectory(const std::string& dirPath) {
    auto docs = reader_.loadDocuments(dirPath);
    if (docs.empty()) return false;

    std::vector<std::pair<int, std::string>> docList(docs.begin(), docs.end());
    std::vector<std::vector<std::string>> tokensPerDoc(docList.size());

    unsigned int hwThreads = std::thread::hardware_concurrency();
    if (hwThreads == 0) hwThreads = 4;
    unsigned int numThreads = std::min<unsigned int>(hwThreads, static_cast<unsigned int>(docList.size()));
    if (numThreads == 0) numThreads = 1;

    auto startTime = std::chrono::steady_clock::now();

    std::vector<std::thread> workers;
    size_t batchSize = (docList.size() + numThreads - 1) / numThreads;
    for (unsigned int t = 0; t < numThreads; ++t) {
        size_t start = t * batchSize;
        size_t end = std::min(start + batchSize, docList.size());
        if (start >= end) continue;

        workers.emplace_back([&, start, end]() {
            Tokenizer localTokenizer;
            for (size_t i = start; i < end; ++i) {
                tokensPerDoc[i] = localTokenizer.tokenize(docList[i].second);
            }
        });
    }
    for (auto& w : workers) w.join();

    auto tokenizeTime = std::chrono::steady_clock::now();

    std::unordered_set<std::string> vocabulary;
    for (size_t i = 0; i < docList.size(); ++i) {
        index_.addDocument(docList[i].first, tokensPerDoc[i]);
        for (const auto& token : tokensPerDoc[i]) vocabulary.insert(token);
    }

    auto indexTime = std::chrono::steady_clock::now();

    for (const auto& word : vocabulary) {
        trie_.insert(word);
        fuzzyMatcher_.addWord(word);
    }

    documentCount_ = docList.size();
    lastThreadCount_ = numThreads;
    lastTokenizeMs_ = std::chrono::duration<double, std::milli>(tokenizeTime - startTime).count();
    lastIndexMs_ = std::chrono::duration<double, std::milli>(indexTime - tokenizeTime).count();

    return true;
}

std::vector<std::string> SearchEngine::filenamesFor(const std::vector<int>& docIds) const {
    const auto& filenames = reader_.getFilenames();
    std::vector<std::string> out;
    out.reserve(docIds.size());
    for (int id : docIds) {
        auto it = filenames.find(id);
        out.push_back(it != filenames.end() ? it->second : "doc" + std::to_string(id));
    }
    return out;
}

std::vector<SearchHit> SearchEngine::search(const std::string& query) {
    auto queryTokens = tokenizer_.tokenize(query);
    if (queryTokens.empty()) return {};

    std::string cacheKey;
    for (const auto& t : queryTokens) { cacheKey += t; cacheKey += ' '; }

    std::vector<int> results;
    {
        std::lock_guard<std::mutex> lock(cacheMutex_);
        if (auto cached = resultCache_.get(cacheKey)) {
            results = *cached;
        } else {
            results = index_.searchRanked(queryTokens);
            resultCache_.put(cacheKey, results);
        }
    }

    auto names = filenamesFor(results);
    std::vector<SearchHit> hits;
    hits.reserve(names.size());
    for (const auto& name : names) hits.push_back(SearchHit{name, 0.0}); // score already baked into order
    return hits;
}

std::vector<std::string> SearchEngine::phraseSearch(const std::string& query) {
    auto tokens = tokenizer_.tokenize(query);
    if (tokens.empty()) return {};
    return filenamesFor(index_.phraseSearch(tokens));
}

std::vector<std::string> SearchEngine::autocomplete(const std::string& prefix) {
    return trie_.autocomplete(normalize(prefix));
}

std::vector<std::string> SearchEngine::fuzzy(const std::string& word) {
    return fuzzyMatcher_.findClosest(normalize(word));
}
