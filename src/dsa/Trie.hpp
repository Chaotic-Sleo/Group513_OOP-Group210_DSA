#ifndef DSA_TRIE_HPP
#define DSA_TRIE_HPP

/*
 * ============================================================================
 * DSA Core Engine: Prefix Trie (38-char normalized alphabet, Rule of Five)
 * ============================================================================
 * Access Pattern : Exact membership, prefix counting, top-K lexicographical
 *                  prefix suggestions, and safe deletion with passCount (SR4).
 * Time Complexity:
 *   - insert / contains / remove / startsWith / countWithPrefix: O(L)
 *   - suggestTopK(prefix, k): O(L + visited_nodes * kAlphabetSize)
 * Auxiliary Space: O(totalNodes_ * kAlphabetSize) pointers; O(L) recursion stack.
 * Memory Contract: Manual new / delete on TrieNode with complete Rule of Five.
 * ============================================================================
 */

#include <string>
#include <vector>

namespace dsa {

class Trie {
public:
    static constexpr int kAlphabetSize = 38;  // '-', '0'-'9', 'A'-'Z', '_'

    struct TrieNode {
        TrieNode* children[kAlphabetSize];
        int passCount;
        bool isEndOfWord;

        TrieNode() : children{}, passCount(0), isEndOfWord(false) {}
    };

    Trie();
    ~Trie();
    Trie(const Trie& other);
    Trie& operator=(const Trie& other);
    Trie(Trie&& other) noexcept;
    Trie& operator=(Trie&& other) noexcept;

    void swap(Trie& other) noexcept;
    bool keepsPromise() const;
    bool verifyIntegrity() const;

    bool insert(const std::string& word);
    bool contains(const std::string& word) const;
    bool remove(const std::string& word);

    bool startsWith(const std::string& prefix) const;
    int countWithPrefix(const std::string& prefix) const;
    std::vector<std::string> suggestTopK(const std::string& prefix, int k) const;

    void clear();
    int size() const { return wordCount_; }
    int nodeCount() const { return totalNodes_; }
    bool empty() const { return wordCount_ == 0; }

private:
    TrieNode* root_;
    int wordCount_;
    int totalNodes_;

    void ensureRoot();
    bool containsNormalized(const std::string& key) const;
    const TrieNode* findNode(const std::string& key) const;

    static int charToIndex(char ch);
    static char indexToChar(int idx);
    static bool isSupportedChar(char ch);
    static std::string normalizeOrThrow(const std::string& raw);
    static bool tryNormalize(const std::string& raw, bool allowEmpty, std::string& out);

    TrieNode* cloneSubtree(const TrieNode* src);
    void destroySubtree(TrieNode* node);
    void collectTopK(const TrieNode* node, std::string& current, int k, std::vector<std::string>& out) const;
    bool checkSubtree(const TrieNode* node, int& countedWords, int& countedNodes) const;
};

}  // namespace dsa

#endif  // DSA_TRIE_HPP
