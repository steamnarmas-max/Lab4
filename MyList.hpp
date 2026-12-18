#pragma once

#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>

// Однонаправленный список с поддержкой аллокатора.
// Поддерживает push_back, обход итераторами, size(), empty().
template <class T, class Alloc = std::allocator<T>>
class MyList {
private:
    struct Node {
        T value;
        Node* next;

        explicit Node(const T& v)
            : value(v), next(nullptr) {}
    };

    using NodeAlloc =
        typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;

public:
    using value_type = T;
    using allocator_type = Alloc;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;

    template <class Ptr, class Ref>
    class BasicIterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = Ptr;
        using reference = Ref;

        BasicIterator(Ptr node = nullptr)
            : node_(node) {}

        Ref operator*() const {
            return node_->value;
        }

        auto operator->() const {
            return &node_->value;
        }

        BasicIterator& operator++() {
            node_ = node_->next;
            return *this;
        }

        BasicIterator operator++(int) {
            BasicIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        template <class P2, class R2>
        bool operator==(const BasicIterator<P2, R2>& other) const noexcept {
            return node_ == other.node_;
        }

        template <class P2, class R2>
        bool operator!=(const BasicIterator<P2, R2>& other) const noexcept {
            return !(*this == other);
        }

    private:
        Ptr node_;

        template <class, class>
        friend class BasicIterator;
    };

    using iterator = BasicIterator<Node*, T&>;
    using const_iterator = BasicIterator<const Node*, const T&>;

    MyList()
        : alloc_(), head_(nullptr), tail_(nullptr), size_(0) {}

    explicit MyList(const Alloc& alloc)
        : alloc_(alloc), head_(nullptr), tail_(nullptr), size_(0) {}

    MyList(const MyList& other)
        : alloc_(other.alloc_), head_(nullptr), tail_(nullptr), size_(0) {
        for (const auto& value : other) {
            push_back(value);
        }
    }

    MyList& operator=(const MyList& other) {
        if (this != &other) {
            clear();
            alloc_ = other.alloc_;
            for (const auto& value : other) {
                push_back(value);
            }
        }
        return *this;
    }

    ~MyList() {
        clear();
    }

    void push_back(const T& value) {
        Node* node = std::allocator_traits<NodeAlloc>::allocate(alloc_, 1);

        try {
            std::allocator_traits<NodeAlloc>::construct(alloc_, node, value);
        } catch (...) {
            std::allocator_traits<NodeAlloc>::deallocate(alloc_, node, 1);
            throw;
        }

        node->next = nullptr;

        if (head_ == nullptr) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }

        ++size_;
    }

    void clear() noexcept {
        Node* current = head_;

        while (current != nullptr) {
            Node* next = current->next;
            std::allocator_traits<NodeAlloc>::destroy(alloc_, current);
            std::allocator_traits<NodeAlloc>::deallocate(alloc_, current, 1);
            current = next;
        }

        head_ = tail_ = nullptr;
        size_ = 0;
    }

    size_type size() const noexcept {
        return size_;
    }

    bool empty() const noexcept {
        return head_ == nullptr;
    }

    iterator begin() noexcept {
        return iterator(head_);
    }

    iterator end() noexcept {
        return iterator(nullptr);
    }

    const_iterator begin() const noexcept {
        return const_iterator(head_);
    }

    const_iterator end() const noexcept {
        return const_iterator(nullptr);
    }

    const_iterator cbegin() const noexcept {
        return begin();
    }

    const_iterator cend() const noexcept {
        return end();
    }

private:
    NodeAlloc alloc_;
    Node* head_;
    Node* tail_;
    size_type size_;
};