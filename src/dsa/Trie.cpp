#include "dsa/Trie.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace dsa {

Trie::Trie() : root_(new TrieNode()), wordCount_(0), totalNodes_(1) {
    assert(keepsPromise());
}

Trie::~Trie() {
    destroySubtree(root_);
    root_ = nullptr;
    wordCount_ = 0;
    totalNodes_ = 0;
}

Trie::Trie(const Trie& other) : root_(nullptr), wordCount_(other.wordCount_), totalNodes_(0) {
    root_ = cloneSubtree(other.root_);
    assert(keepsPromise());
}

Trie& Trie::operator=(const Trie& other) {
    if (this != &other) {
        Trie copy(other);
        swap(copy);
    }
    assert(keepsPromise());
    return *this;
}

Trie::Trie(Trie&& other) noexcept : root_(other.root_), wordCount_(other.wordCount_), totalNodes_(other.totalNodes_) {
    other.root_ = nullptr;
    other.wordCount_ = 0;
    other.totalNodes_ = 0;
}

Trie& Trie::operator=(Trie&& other) noexcept {
    if (this != &other) {
        destroySubtree(root_);
        root_ = other.root_;
        wordCount_ = other.wordCount_;
        totalNodes_ = other.totalNodes_;
        other.root_ = nullptr;
        other.wordCount_ = 0;
        other.totalNodes_ = 0;
    }
    return *this;
}

void Trie::swap(Trie& other) noexcept {
    std::swap(root_, other.root_);
    std::swap(wordCount_, other.wordCount_);
    std::swap(totalNodes_, other.totalNodes_);
}

bool Trie::keepsPromise() const {
    if (root_ == nullptr) {
        return wordCount_ == 0 && totalNodes_ == 0;
    }
    return wordCount_ >= 0 && totalNodes_ >= 1 && root_->passCount == wordCount_;
}

bool Trie::verifyIntegrity() const {
    if (!keepsPromise()) {
        return false;
    }
    if (root_ == nullptr) {
        return true;
    }
    int countedWords = 0;
    int countedNodes = 0;
    if (!checkSubtree(root_, countedWords, countedNodes)) {
        return false;
    }
    return countedWords == wordCount_ && countedNodes == totalNodes_;
}

void Trie::ensureRoot() {
    if (root_ == nullptr) {
        root_ = new TrieNode();
        totalNodes_ = 1;
        wordCount_ = 0;
    }
}

int Trie::charToIndex(char ch) {
    if (ch == '-') {
        return 0;
    }
    if (ch >= '0' && ch <= '9') {
        return 1 + (ch - '0');
    }
    if (ch >= 'A' && ch <= 'Z') {
        return 11 + (ch - 'A');
    }
    if (ch == '_') {
        return 37;
    }
    return -1;
}

char Trie::indexToChar(int idx) {
    if (idx == 0) {
        return '-';
    }
    if (idx >= 1 && idx <= 10) {
        return static_cast<char>('0' + (idx - 1));
    }
    if (idx >= 11 && idx <= 36) {
        return static_cast<char>('A' + (idx - 11));
    }
    return '_';
}

bool Trie::isSupportedChar(char ch) {
    return ch == '-' || ch == '_' || (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}

std::string Trie::normalizeOrThrow(const std::string& raw) {
    if (raw.empty()) {
        throw std::invalid_argument("Word cannot be empty");
    }
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        char ch = raw[i];
        if (!isSupportedChar(ch)) {
            throw std::invalid_argument("Word contains unsupported character");
        }
        if (ch >= 'a' && ch <= 'z') {
            ch = static_cast<char>(ch - ('a' - 'A'));
        }
        out.push_back(ch);
    }
    return out;
}

bool Trie::tryNormalize(const std::string& raw, bool allowEmpty, std::string& out) {
    out.clear();
    if (raw.empty()) {
        return allowEmpty;
    }
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        char ch = raw[i];
        if (!isSupportedChar(ch)) {
            out.clear();
            return false;
        }
        if (ch >= 'a' && ch <= 'z') {
            ch = static_cast<char>(ch - ('a' - 'A'));
        }
        out.push_back(ch);
    }
    return true;
}

bool Trie::containsNormalized(const std::string& key) const {
    const TrieNode* node = findNode(key);
    return node != nullptr && node->isEndOfWord;
}

const Trie::TrieNode* Trie::findNode(const std::string& key) const {
    if (root_ == nullptr) {
        return nullptr;
    }
    const TrieNode* curr = root_;
    for (std::size_t i = 0; i < key.size(); ++i) {
        const int idx = charToIndex(key[i]);
        if (idx < 0 || curr->children[idx] == nullptr) {
            return nullptr;
        }
        curr = curr->children[idx];
    }
    return curr;
}

bool Trie::insert(const std::string& word) {
    const std::string key = normalizeOrThrow(word);
    ensureRoot();
    if (containsNormalized(key)) {
        return false;
    }
    TrieNode* curr = root_;
    curr->passCount += 1;
    for (std::size_t i = 0; i < key.size(); ++i) {
        const int idx = charToIndex(key[i]);
        if (curr->children[idx] == nullptr) {
            curr->children[idx] = new TrieNode();
            ++totalNodes_;
        }
        curr = curr->children[idx];
        curr->passCount += 1;
    }
    curr->isEndOfWord = true;
    ++wordCount_;
    assert(keepsPromise());
    return true;
}

bool Trie::contains(const std::string& word) const {
    std::string key;
    if (!tryNormalize(word, false, key)) {
        return false;
    }
    return containsNormalized(key);
}

bool Trie::remove(const std::string& word) {
    std::string key;
    if (!tryNormalize(word, false, key) || !containsNormalized(key)) {
        return false;
    }
    TrieNode* curr = root_;
    curr->passCount -= 1;
    for (std::size_t i = 0; i < key.size(); ++i) {
        const int idx = charToIndex(key[i]);
        TrieNode* next = curr->children[idx];
        next->passCount -= 1;
        if (next->passCount == 0) {
            curr->children[idx] = nullptr;
            destroySubtree(next);
            --wordCount_;
            assert(keepsPromise());
            return true;
        }
        curr = next;
    }
    curr->isEndOfWord = false;
    --wordCount_;
    assert(keepsPromise());
    return true;
}

bool Trie::startsWith(const std::string& prefix) const {
    std::string key;
    if (!tryNormalize(prefix, true, key)) {
        return false;
    }
    const TrieNode* node = findNode(key);
    return node != nullptr && node->passCount > 0;
}

int Trie::countWithPrefix(const std::string& prefix) const {
    std::string key;
    if (!tryNormalize(prefix, true, key)) {
        return 0;
    }
    const TrieNode* node = findNode(key);
    return node == nullptr ? 0 : node->passCount;
}

std::vector<std::string> Trie::suggestTopK(const std::string& prefix, int k) const {
    if (k < 0) {
        throw std::invalid_argument("Suggestion limit k cannot be negative");
    }
    std::vector<std::string> results;
    if (k == 0 || wordCount_ == 0 || root_ == nullptr) {
        return results;
    }
    std::string key;
    if (!tryNormalize(prefix, true, key)) {
        return results;
    }
    const TrieNode* startNode = findNode(key);
    if (startNode == nullptr || startNode->passCount == 0) {
        return results;
    }
    results.reserve(static_cast<std::size_t>(k));
    std::string buffer = key;
    collectTopK(startNode, buffer, k, results);
    return results;
}

void Trie::clear() {
    destroySubtree(root_);
    root_ = new TrieNode();
    wordCount_ = 0;
    totalNodes_ = 1;
    assert(keepsPromise());
}

Trie::TrieNode* Trie::cloneSubtree(const TrieNode* src) {
    if (src == nullptr) {
        return nullptr;
    }
    TrieNode* copy = new TrieNode();
    ++totalNodes_;
    copy->passCount = src->passCount;
    copy->isEndOfWord = src->isEndOfWord;
    for (int i = 0; i < kAlphabetSize; ++i) {
        if (src->children[i] != nullptr) {
            copy->children[i] = cloneSubtree(src->children[i]);
        }
    }
    return copy;
}

void Trie::destroySubtree(TrieNode* node) {
    if (node == nullptr) {
        return;
    }
    for (int i = 0; i < kAlphabetSize; ++i) {
        if (node->children[i] != nullptr) {
            destroySubtree(node->children[i]);
            node->children[i] = nullptr;
        }
    }
    delete node;
    --totalNodes_;
}

void Trie::collectTopK(const TrieNode* node, std::string& current, int k, std::vector<std::string>& out) const {
    if (node == nullptr || static_cast<int>(out.size()) >= k) {
        return;
    }
    if (node->isEndOfWord) {
        out.push_back(current);
        if (static_cast<int>(out.size()) >= k) {
            return;
        }
    }
    for (int i = 0; i < kAlphabetSize; ++i) {
        if (node->children[i] != nullptr) {
            current.push_back(indexToChar(i));
            collectTopK(node->children[i], current, k, out);
            current.pop_back();
            if (static_cast<int>(out.size()) >= k) {
                return;
            }
        }
    }
}

bool Trie::checkSubtree(const TrieNode* node, int& countedWords, int& countedNodes) const {
    if (node == nullptr || node->passCount < 0) {
        return false;
    }
    ++countedNodes;
    int expectedPass = node->isEndOfWord ? 1 : 0;
    if (node->isEndOfWord) {
        ++countedWords;
    }
    for (int i = 0; i < kAlphabetSize; ++i) {
        const TrieNode* child = node->children[i];
        if (child != nullptr) {
            if (child->passCount <= 0) {
                return false;
            }
            expectedPass += child->passCount;
            if (!checkSubtree(child, countedWords, countedNodes)) {
                return false;
            }
        }
    }
    return node->passCount == expectedPass;
}

}  // namespace dsa
