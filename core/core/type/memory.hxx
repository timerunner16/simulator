/*
 *  core/type/memory.hxx
 *
 *  smart pointer types
 */

#ifndef simulator_core_type_memory_hxx
#define simulator_core_type_memory_hxx

#include <memory>

namespace core {
template <class T> class Shared : public std::shared_ptr<T> {
  public:
    using std::shared_ptr<T>::shared_ptr;

    constexpr Shared(const std::shared_ptr<T> &ptr) : std::shared_ptr<T>(ptr) {}

    constexpr Shared(std::shared_ptr<T> &&ptr) : std::shared_ptr<T>(std::move(ptr)) {}

    template <class... Args>
    constexpr static Shared<T> create(Args &&...args)
        requires(!std::is_array_v<T> && std::constructible_from<T, Args...>)
    {
        return std::make_shared<T>(std::forward<Args>(args)...);
    }

    constexpr static Shared<T> create(std::size_t n)
        requires std::is_unbounded_array_v<T>
    {
        return std::make_shared<T>(n);
    }

    constexpr static Shared<T> create(std::size_t n, const std::remove_extent_t<T> &u)
        requires std::is_unbounded_array_v<T>
    {
        return std::make_shared<T>(n, std::forward<decltype(u)>(u));
    }

    constexpr static Shared<T> create()
        requires std::is_bounded_array_v<T>
    {
        return std::make_shared<T>();
    }

    constexpr static Shared<T> create(const std::remove_extent_t<T> &u)
        requires std::is_bounded_array_v<T>
    {
        return std::make_shared<T>(std::forward<decltype(u)>(u));
    }
};

template <class T> using Weak = std::weak_ptr<T>;

template <class T, class Dp = std::default_delete<T>> class Unique : public std::unique_ptr<T> {
  public:
    using std::unique_ptr<T, Dp>::unique_ptr;

    constexpr Unique(std::unique_ptr<T, Dp> &&ptr) : std::unique_ptr<T, Dp>(std::move(ptr)) {}

    template <class... Args>
    constexpr static Unique<T> create(Args &&...args)
        requires(!std::is_array_v<T> && std::constructible_from<T, Args...>)
    {
        return std::make_unique<T>(std::forward<Args>(args)...);
    }

    constexpr static Unique<T> create(std::size_t n)
        requires std::is_unbounded_array_v<T>
    {
        return std::make_unique<T>(n);
    }

    template <class... Args>
    constexpr static Unique<T> create(Args &&...args)
        requires std::is_bounded_array_v<T>
    = delete;
};
} // namespace core

#endif
