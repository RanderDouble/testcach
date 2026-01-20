#pragma once
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <functional>

template <typename Key, typename Value>
class S3FIFOCache {
public:
    S3FIFOCache(size_t capacity)
    : capacity_(capacity)
    , small_head_(nullptr)
    , small_tail_(nullptr)
    , small_size_(0)
    , main_head_(nullptr)
    , main_tail_(nullptr)
    , main_size_(0)
    , ghost_ptr_(0)
    , ghost_size_(0) {
        small_capacity_ = capacity / 10;
        if (small_capacity_ < 1)
            small_capacity_ = 1;
        main_capacity_ = capacity - small_capacity_;
        ghost_capacity_ = main_capacity_;

        ghost_q_.resize(ghost_capacity_);
    }

    ~S3FIFOCache() {
        // 清理 Small
        while (small_head_) {
            Node* next = small_head_->next;
            delete small_head_;
            small_head_ = next;
        }
        // 清理 Main
        while (main_head_) {
            Node* next = main_head_->next;
            delete main_head_;
            main_head_ = next;
        }
    }

    Value* Get(const Key& key) {
        auto it = table_.find(key);
        if (it == table_.end())
            return nullptr;

        Node* node = it->second;
        // 限制最大频率为 3
        if (node->freq < 3)
            node->freq++;
        return &node->value;
    }

    void Put(const Key& key, Value value) {
        auto it = table_.find(key);
        if (it != table_.end()) {
            it->second->value = value;
            if (it->second->freq < 3)
                it->second->freq++;
            return;
        }

        // 缓存已满，需要淘汰
        // 直到腾出空间为止
        while (table_.size() >= capacity_) {
            if (small_size_ >= small_capacity_) {
                evict_small();
            } else {
                evict_main();
            }
        }

        Node* node = new Node(key, value);

        // 在 Ghost 中 直接进入 Main
        if (ghost_set_.erase(key)) {
            attach(node, main_head_, main_tail_);
            main_size_++;
        } else {
            // 进入 Small
            attach(node, small_head_, small_tail_);
            small_size_++;
        }
        table_[key] = node;
    }

private:
    struct Node {
        Key key;
        Value value;
        int freq; // 0 - 3
        Node *prev, *next;

        Node(const Key& k, const Value& v)
        : key(k)
        , value(v)
        , freq(0)
        , prev(nullptr)
        , next(nullptr) { }
    };

    size_t capacity_;
    size_t small_capacity_;
    size_t main_capacity_;
    size_t ghost_capacity_;

    Node *small_head_, *small_tail_;
    size_t small_size_;

    Node *main_head_, *main_tail_;
    size_t main_size_;

    std::vector<Key> ghost_q_;
    size_t ghost_ptr_;
    size_t ghost_size_;
    std::unordered_set<Key> ghost_set_;

    // 只需要一个记录所有节点的哈希表即可
    std::unordered_map<Key, Node*> table_;

    // 辅助方法，从链表摘除一个节点
    void detach(Node* node, Node*& head, Node*& tail) {
        if (node->prev)
            node->prev->next = node->next;
        else
            head = node->next;

        if (node->next)
            node->next->prev = node->prev;
        else
            tail = node->prev;

        node->prev = nullptr;
        node->next = nullptr;
    }

    // 辅助方法，将节点附加到链表头部
    void attach(Node* node, Node*& head, Node*& tail) {
        node->next = head;
        node->prev = nullptr;
        if (head)
            head->prev = node;
        head = node;
        if (!tail)
            tail = node;
    }

    // 从 Small 队列淘汰
    void evict_small() {
        if (!small_tail_)
            return;

        Node* node = small_tail_;
        detach(node, small_head_, small_tail_);
        small_size_--;

        // 至少被访问过2次
        if (node->freq > 1) {
            // 插入到 Main
            attach(node, main_head_, main_tail_);
            main_size_++;
        } else {
            // 插入到 Ghost
            InsertGhost(node->key);
            table_.erase(node->key);
            delete node;
        }
    }

    // 从 Main 队列淘汰
    void evict_main() {
        if (!main_tail_)
            return;

        Node* node = main_tail_;
        // 只删除频率为0的节点
        if (node->freq > 0) {
            detach(node, main_head_, main_tail_);
            node->freq--;
            attach(node, main_head_, main_tail_);
        } else {
            // 彻底淘汰
            detach(node, main_head_, main_tail_);
            main_size_--;
            table_.erase(node->key);
            delete node;
        }
    }

    void InsertGhost(const Key& key) {
        if (ghost_size_ < ghost_capacity_) {
            ghost_size_++;
        } else {
            // 覆盖最旧的 Ghost
            ghost_set_.erase(ghost_q_[ghost_ptr_]);
        }
        ghost_q_[ghost_ptr_] = key;
        ghost_set_.insert(key);
        ghost_ptr_ = (ghost_ptr_ + 1) % ghost_capacity_;
    }
};