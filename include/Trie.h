#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

// Prefix tree used for autocomplete: insert full words, then ask for
// every known word starting with a given prefix.
class Trie {
public:
    void insert(const std::string& word);

    // Returns up to maxResults words that start with prefix, alphabetically sorted.
    std::vector<std::string> autocomplete(const std::string& prefix, size_t maxResults = 10) const;

private:
    struct Node {
        std::unordered_map<char, std::unique_ptr<Node>> children;
        bool isWordEnd = false;
    };

    Node root_;

    // Walks down to the node representing `prefix`, or nullptr if it doesn't exist.
    const Node* findNode(const std::string& prefix) const;

    // Collects all complete words reachable from `node`, prefixed by `prefix`.
    void collectWords(const Node* node, std::string prefix,
                       std::vector<std::string>& results, size_t maxResults) const;
};
