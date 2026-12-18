#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include <algorithm>

class PoolState {
public:
    explicit PoolState(std::size_t batchSize)
        : batchSize_(batchSize == 0 ? 1 : batchSize) {}

    ~PoolState() {
        release_all();
    }

    PoolState(const PoolState&) = delete;
    PoolState& operator=(const PoolState&) = delete;

    void* allocate(std::size_t n, std::size_t elemSize, std::size_t align) {
        if (n == 0) {
            n = 1;
        }

        const std::size_t blockSize = round_up(elemSize, align);
        Pool& pool = get_pool(blockSize, align);

        // Ищем непрерывный участок из n свободных блоков.
        for (auto& chunk : pool.chunks) {
            const std::size_t pos = find_free(chunk, n);
            if (pos != npos) {
                for (std::size_t i = 0; i < n; ++i) {
                    chunk.used[pos + i] = 1;
                }
                return chunk.base + pos * blockSize;
            }
        }

        // Если не нашли — расширяем пул.
        const std::size_t count = std::max(n, batchSize_);
        char* base = static_cast<char*>(::operator new(count * blockSize));

        Chunk chunk;
        chunk.base = base;
        chunk.count = count;
        chunk.blockSize = blockSize;
        chunk.used.assign(count, 0);

        for (std::size_t i = 0; i < n; ++i) {
            chunk.used[i] = 1;
        }

        pool.chunks.push_back(std::move(chunk));
        return base;
    }

    void deallocate(void* p, std::size_t n,
                    std::size_t elemSize, std::size_t align) noexcept {
        if (p == nullptr) {
            return;
        }

        const std::size_t blockSize = round_up(elemSize, align);
        Pool* pool = find_pool(blockSize, align);
        if (pool == nullptr) {
            return;
        }

        char* ptr = static_cast<char*>(p);

        for (auto& chunk : pool->chunks) {
            const std::uintptr_t base =
                reinterpret_cast<std::uintptr_t>(chunk.base);
            const std::uintptr_t addr =
                reinterpret_cast<std::uintptr_t>(ptr);

            if (addr >= base && addr < base + chunk.count * chunk.blockSize) {
                const std::size_t offset =
                    static_cast<std::size_t>(addr - base);

                if (offset % chunk.blockSize != 0) {
                    return;
                }

                const std::size_t pos = offset / chunk.blockSize;

                for (std::size_t i = 0; i < n && pos + i < chunk.count; ++i) {
                    chunk.used[pos + i] = 0;
                }
                return;
            }
        }
    }

    void release_all() noexcept {
        for (auto& pool : pools_) {
            for (auto& chunk : pool.chunks) {
                ::operator delete(chunk.base);
            }
        }
        pools_.clear();
    }

    std::size_t batch_size() const noexcept {
        return batchSize_;
    }

private:
    struct Chunk {
        char* base = nullptr;
        std::size_t count = 0;
        std::size_t blockSize = 0;
        std::vector<unsigned char> used;
    };

    struct Pool {
        std::size_t blockSize = 0;
        std::size_t align = 0;
        std::vector<Chunk> chunks;
    };

    static constexpr std::size_t npos =
        static_cast<std::size_t>(-1);

    static std::size_t round_up(std::size_t size, std::size_t align) {
        if (align == 0) {
            align = 1;
        }
        return ((size + align - 1) / align) * align;
    }

    Pool& get_pool(std::size_t blockSize, std::size_t align) {
        for (auto& pool : pools_) {
            if (pool.blockSize == blockSize && pool.align == align) {
                return pool;
            }
        }

        pools_.push_back(Pool{blockSize, align, {}});
        return pools_.back();
    }

    Pool* find_pool(std::size_t blockSize, std::size_t align) {
        for (auto& pool : pools_) {
            if (pool.blockSize == blockSize && pool.align == align) {
                return &pool;
            }
        }
        return nullptr;
    }

    static std::size_t find_free(const Chunk& chunk, std::size_t n) {
        if (n > chunk.count) {
            return npos;
        }

        std::size_t run = 0;

        for (std::size_t i = 0; i < chunk.count; ++i) {
            if (chunk.used[i] == 0) {
                ++run;
                if (run == n) {
                    return i - n + 1;
                }
            } else {
                run = 0;
            }
        }

        return npos;
    }

    std::size_t batchSize_;
    std::vector<Pool> pools_;
};

// Аллокатор с фиксированным количеством элементов, выделяемых за раз. BatchSize — размер порции.
template <class T, std::size_t BatchSize = 10>
class PoolAllocator {
public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using void_pointer = void*;
    using const_void_pointer = const void*;

    using propagate_on_container_copy_assignment = std::false_type;
    using propagate_on_container_move_assignment = std::false_type;
    using propagate_on_container_swap = std::false_type;
    using is_always_equal = std::false_type;

    template <class U>
    struct rebind {
        using other = PoolAllocator<U, BatchSize>;
    };

    PoolAllocator()
        : state_(std::make_shared<PoolState>(BatchSize)) {}

    explicit PoolAllocator(std::shared_ptr<PoolState> state)
        : state_(std::move(state)) {}

    template <class U>
    PoolAllocator(const PoolAllocator<U, BatchSize>& other) noexcept
        : state_(other.state_) {}

    PoolAllocator(const PoolAllocator&) noexcept = default;
    PoolAllocator& operator=(const PoolAllocator&) noexcept = default;
    ~PoolAllocator() = default;

    T* allocate(std::size_t n) {
        return static_cast<T*>(
            state_->allocate(n, sizeof(T), alignof(T))
        );
    }

    void deallocate(T* p, std::size_t n) noexcept {
        state_->deallocate(p, n, sizeof(T), alignof(T));
    }

    template <class U, class... Args>
    void construct(U* p, Args&&... args) {
        ::new (static_cast<void*>(p)) U(std::forward<Args>(args)...);
    }

    template <class U>
    void destroy(U* p) {
        p->~U();
    }

    // Полное освобождение всей зарезервированной памяти.
    void release() noexcept {
        if (state_) {
            state_->release_all();
        }
    }

    std::size_t batch_size() const noexcept {
        return state_ ? state_->batch_size() : BatchSize;
    }

    template <class U>
    bool operator==(const PoolAllocator<U, BatchSize>& other) const noexcept {
        return state_ == other.state_;
    }

    template <class U>
    bool operator!=(const PoolAllocator<U, BatchSize>& other) const noexcept {
        return !(*this == other);
    }

private:
    std::shared_ptr<PoolState> state_;

    template <class U, std::size_t B>
    friend class PoolAllocator;
};