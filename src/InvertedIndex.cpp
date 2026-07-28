#include "InvertedIndex.h"

#include <algorithm>
#include <unordered_map>
#include <cmath>

namespace {
    // Standard BM25 tuning constants.
    constexpr double K1 = 1.5;
    constexpr double B = 0.75;
}

void InvertedIndex::addDocument(int docId, const std::vector<std::string>& tokens) {
    // Collect every position each word occurs at within this document.
    std::unordered_map<std::string, std::vector<int>> positionsByWord;
    for (int pos = 0; pos < static_cast<int>(tokens.size()); ++pos) {
        positionsByWord[tokens[pos]].push_back(pos);
    }
    for (auto& [word, positions] : positionsByWord) {
        index_[word].push_back(Posting{docId, std::move(positions)});
    }

    docLengths_[docId] = static_cast<int>(tokens.size());
    totalTokens_ += tokens.size();
}

const std::vector<Posting>* InvertedIndex::postingsFor(const std::string& word) const {
    auto it = index_.find(word);
    if (it == index_.end()) return nullptr;
    return &it->second;
}

std::vector<int> InvertedIndex::search(const std::string& word) const {
    const auto* postings = postingsFor(word);
    if (!postings) return {};

    std::vector<int> docIds;
    docIds.reserve(postings->size());
    for (const auto& p : *postings) docIds.push_back(p.docId);
    return docIds;
}

std::vector<int> InvertedIndex::searchAll(const std::vector<std::string>& words) const {
    if (words.empty()) return {};

    std::vector<int> result = search(words[0]);
    std::sort(result.begin(), result.end());

    for (size_t i = 1; i < words.size() && !result.empty(); ++i) {
        std::vector<int> postings = search(words[i]);
        std::sort(postings.begin(), postings.end());

        std::vector<int> intersected;
        std::set_intersection(
            result.begin(), result.end(),
            postings.begin(), postings.end(),
            std::back_inserter(intersected)
        );
        result = std::move(intersected);
    }

    return result;
}

double InvertedIndex::averageDocLength() const {
    if (docLengths_.empty()) return 0.0;
    return totalTokens_ / static_cast<double>(docLengths_.size());
}

double InvertedIndex::bm25Score(int docId, const std::vector<std::string>& words) const {
    double score = 0.0;
    double avgLen = averageDocLength();
    int docLen = docLengths_.count(docId) ? docLengths_.at(docId) : 0;
    double N = static_cast<double>(docLengths_.size());

    for (const auto& word : words) {
        const auto* postings = postingsFor(word);
        if (!postings) continue;

        // Document frequency: how many docs contain this word at all.
        double df = static_cast<double>(postings->size());
        double idf = std::log((N - df + 0.5) / (df + 0.5) + 1.0);

        // Term frequency for this word in this specific doc.
        int tf = 0;
        for (const auto& p : *postings) {
            if (p.docId == docId) { tf = p.termFreq(); break; }
        }
        if (tf == 0) continue;

        double numerator = tf * (K1 + 1.0);
        double denominator = tf + K1 * (1.0 - B + B * (docLen / avgLen));
        score += idf * (numerator / denominator);
    }

    return score;
}

std::vector<int> InvertedIndex::phraseSearch(const std::vector<std::string>& phraseWords) const {
    if (phraseWords.empty()) return {};
    if (phraseWords.size() == 1) return search(phraseWords[0]);

    // Only consider docs that contain every word at all (cheap prefilter).
    std::vector<int> candidates = searchAll(phraseWords);
    if (candidates.empty()) return {};

    // Grab each word's postings map (docId -> positions) once up front.
    std::vector<const std::vector<Posting>*> allPostings;
    for (const auto& word : phraseWords) {
        const auto* p = postingsFor(word);
        if (!p) return {}; // shouldn't happen given candidates check, but be safe
        allPostings.push_back(p);
    }

    auto findPositions = [](const std::vector<Posting>& postings, int docId) -> const std::vector<int>* {
        for (const auto& p : postings) {
            if (p.docId == docId) return &p.positions;
        }
        return nullptr;
    };

    std::vector<int> matches;
    for (int docId : candidates) {
        const auto* firstPositions = findPositions(*allPostings[0], docId);
        if (!firstPositions) continue;

        bool found = false;
        for (int startPos : *firstPositions) {
            bool sequenceOk = true;
            for (size_t i = 1; i < phraseWords.size(); ++i) {
                const auto* positions = findPositions(*allPostings[i], docId);
                if (!positions) { sequenceOk = false; break; }
                int expectedPos = startPos + static_cast<int>(i);
                if (std::find(positions->begin(), positions->end(), expectedPos) == positions->end()) {
                    sequenceOk = false;
                    break;
                }
            }
            if (sequenceOk) { found = true; break; }
        }
        if (found) matches.push_back(docId);
    }

    return matches;
}

std::vector<int> InvertedIndex::searchRanked(const std::vector<std::string>& words) const {
    std::vector<int> candidates = searchAll(words);
    if (candidates.empty()) return {};

    std::vector<std::pair<double, int>> scored;
    scored.reserve(candidates.size());
    for (int docId : candidates) {
        scored.emplace_back(bm25Score(docId, words), docId);
    }

    std::sort(scored.begin(), scored.end(),
        [](const auto& a, const auto& b) { return a.first > b.first; });

    std::vector<int> ranked;
    ranked.reserve(scored.size());
    for (const auto& [score, docId] : scored) ranked.push_back(docId);
    return ranked;
}
