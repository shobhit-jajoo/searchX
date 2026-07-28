#include "Trie.h"

#include <algorithm>

void Trie::insert(const std::string& word) {
    Node* current = &root_;
    for (char c : word) {
        auto& child = current->children[c];
        if (!child) child = std::make_unique<Node>();
        current = child.get();
    }
    current->isWordEnd = true;
}

const Trie::Node* Trie::findNode(const std::string& prefix) const {
    const Node* current = &root_;
    for (char c : prefix) {
        auto it = current->children.find(c);
        if (it == current->children.end()) return nullptr;
        current = it->second.get();
    }
    return current;
}

void Trie::collectWords(const Node* node, std::string prefix,
                         std::vector<std::string>& results, size_t maxResults) const {
    if (!node || results.size() >= maxResults) return;

    if (node->isWordEnd) {
        results.push_back(prefix);
        if (results.size() >= maxResults) return;
    }

    // Iterate children in sorted character order for deterministic, alphabetical output.
    std::vector<char> keys;
    keys.reserve(node->children.size());
    for (const auto& [ch, child] : node->children) keys.push_back(ch);
    std::sort(keys.begin(), keys.end());

    for (char ch : keys) {
        collectWords(node->children.at(ch).get(), prefix + ch, results, maxResults);
        if (results.size() >= maxResults) return;
    }
}

std::vector<std::string> Trie::autocomplete(const std::string& prefix, size_t maxResults) const {
    std::vector<std::string> results;
    const Node* start = findNode(prefix);
    if (!start) return results;
    collectWords(start, prefix, results, maxResults);
    return results;
}
