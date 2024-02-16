#pragma once

#include <sardine/type.hpp>
#include <sardine/managed/shared_memory.hpp>

#include <variant>

namespace sardine::json
{

namespace detail
{
    /**
     * @brief Heap allocator adaptor that adopt the same interface than boost interprocess allocator.
     */
    template <typename T>
    struct allocator_adaptor : std::allocator<T>
    {
        using impl = std::allocator<T>; // the underlying allocator
        using interface = managed::allocator<T>; // the interface to adopt

        using value_type = typename interface::value_type;
        using pointer = typename interface::pointer;
        using size_type = typename interface::size_type;
        using difference_type = typename interface::difference_type;

        allocator_adaptor() = default;

        template<typename U>
        allocator_adaptor(const allocator_adaptor<U>& other)
            : impl{other}
        {}

        [[nodiscard]] pointer allocate(size_type n) {
            return impl::allocate(n);
        }

        void deallocate(pointer p, size_type n) {
            impl::deallocate(p.get(), n);
        }
    };

} // namespace detail

    /**
     * @brief A variant allocator that can be either a boost interprocess allocator or a heap allocator.
     */
    template<typename T>
    struct v_allocator
    {

        using value_type      = typename managed::allocator<T>::value_type;
        using pointer         = typename managed::allocator<T>::pointer;
        using size_type       = typename managed::allocator<T>::size_type;
        using difference_type = typename managed::allocator<T>::difference_type;

        using segment_manager = boost::interprocess::managed_shared_memory::segment_manager;

        template<typename U>
        using var_t = std::variant<managed::allocator<U>, detail::allocator_adaptor<U>>;

        var_t<T> alloc;

        /**
         * @brief Rebind the variant allocator to another type.
         *
         * @tparam U source type
         * @param v variant allocator
         * @return var_t<T> new variant with equivalent active member as v
         */
        template<typename U>
        static var_t<T> _rebind(const var_t<U>& v) {
            return std::visit([](const auto& alloc) -> var_t<T> {
                using allocator_type = std::decay_t<decltype(alloc)>;

                using rebind_type = typename std::allocator_traits<allocator_type>::template rebind_alloc<T>;
                rebind_type sub_alloc(alloc);
                return var_t<T>{sub_alloc};
            }, v);
        }

        /**
         * @brief Construct a new v_allocator object.
         *
         * Default constructor is deleted because we need
         * don't want to implicitly construct a heap allocator.
         *
         *
         */
        v_allocator() = delete;

        template<typename U>
        v_allocator(const v_allocator<U> &other)
            : alloc{_rebind(other.alloc)}
        {}

        /**
         * @brief Construct a new v_allocator object using shm memory segment.
         *
         * @param segment the segment manager to use
         */
        v_allocator(segment_manager* segment)
            : alloc{managed::allocator<T>{segment}}
        {}

        /**
         * @brief Construct a new v allocator object using a heap allocator.
         *
         */
        v_allocator(heap_allocator_tag)
            : alloc{detail::allocator_adaptor<T>{}}
        {}

        v_allocator(const v_allocator& other) = default;

        v_allocator &operator=(const v_allocator& other) = default;

        [[nodiscard]] pointer allocate(size_type n) {
            return std::visit([n](auto &alloc) { return alloc.allocate(n); }, alloc);
        }

        void deallocate(pointer p, size_type n) {
            std::visit([&](auto &alloc) { alloc.deallocate(p.get(), n); }, alloc);
        }

    };

    template<typename T, typename U>
    bool operator==(const v_allocator<T> &lhs, const v_allocator<U> &rhs) noexcept {
        return lhs.alloc == rhs.alloc;
    }

    template<typename T, typename U>
    bool operator!=(const v_allocator<T> &lhs, const v_allocator<U> &rhs) noexcept {
        return !(lhs == rhs);
    }

} // namespace sardine::json
