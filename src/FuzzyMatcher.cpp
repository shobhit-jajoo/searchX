#include "FuzzyMatcher.h"

#include <algorithm>
#include <vector>

void FuzzyMatcher::addWord(const std::string& word) {
    vocabulary_.push_back(word);
}

int FuzzyMatcher::editDistance(const std::string& a, const std::string& b) {
    const size_t n = a.size();
    const size_t m = b.size();

    // dp[i][j] = edit distance between a[0..i) and b[0..j)
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(m + 1, 0));

    for (size_t i = 0; i <= n; ++i) dp[i][0] = static_cast<int>(i);
    for (size_t j = 0; j <= m; ++j) dp[0][j] = static_cast<int>(j);

    for (size_t i = 1; i <= n; ++i) {
        for (size_t j = 1; j <= m; ++j) {
            if (a[i - 1] == b[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1];
            } else {
                dp[i][j] = 1 + std::min({
                    dp[i - 1][j],     // deletion
                    dp[i][j - 1],     // insertion
                    dp[i - 1][j - 1]  // substitution
                });
            }
        }
    }

    return dp[n][m];
}

std::vector<std::string> FuzzyMatcher::findClosest(const std::string& word,
                                                     int maxDistance,
                                                     size_t maxResults) const {
    std::vector<std::pair<int, std::string>> candidates;

    for (const auto& vocabWord : vocabulary_) {
        if (vocabWord == word) continue; // exact match isn't a "fuzzy" suggestion
        int dist = editDistance(word, vocabWord);
        if (dist <= maxDistance) {
            candidates.emplace_back(dist, vocabWord);
        }
    }

    std::sort(candidates.begin(), candidates.end(),
        [](const auto& a, const auto& b) {
            if (a.first != b.first) return a.first < b.first;
            return a.second < b.second; // alphabetical tie-break
        });

    std::vector<std::string> results;
    for (size_t i = 0; i < candidates.size() && i < maxResults; ++i) {
        results.push_back(candidates[i].second);
    }
    return results;
}
