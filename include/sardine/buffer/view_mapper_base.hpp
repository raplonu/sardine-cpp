#pragma once

#include <sardine/concepts.hpp>
#include <sardine/view_mapper.hpp>

namespace sardine::buffer
{

    /**
     * interface_base is a proxy to interact easily with view_mapper. It provides a common interface to select a sub region of a buffer.
     *
     * It requires some CRTP boilerplate to work properly.
     *
     * For instance, Using a class that inherits from interface_base<span<int>, Derived> will provide the following methods:
     * - close_lead_dim() // The type returned will be another specialization of Derived but will now inherit from interface_base<int, Derived>.
     * - subspan(std::size_t new_offset, std::size_t new_size = std::dynamic_extent)
     *
     */

    /**
     * @brief
     *
     * @tparam T
     * @tparam Derived
     */
    template <typename T, typename Derived>
    struct interface_base : sardine::view_mapper<T>
    {
        using view_mapper_t = sardine::view_mapper<T>;

        interface_base(const view_mapper_t & a) : view_mapper_t(a) {}
        interface_base(const interface_base &) = default;

        sardine::view_mapper<T>       & view_mapper()       { return *this; }
        sardine::view_mapper<T> const & view_mapper() const { return *this; }

    private:
        const Derived& self() const { return *static_cast<const Derived *>(this); }
    };

    template <cpts::view V, typename Derived>
    struct interface_base< V, Derived > : sardine::view_mapper< V >
    {
        using view_mapper_t = sardine::view_mapper< V >;

        using element_type = typename view_mapper_t::element_type;

        interface_base(const view_mapper_t & a) : view_mapper_t(a) {}
        interface_base(const interface_base &) = default;

        view_mapper_t       & view_mapper()       { return *this; }
        view_mapper_t const & view_mapper() const { return *this; }

        auto close_lead_dim() const
        {
            using new_type = interface_base<element_type, Derived>;
            using new_accessor_t = typename new_type::view_mapper_t;
            return new_type{new_accessor_t{this->offset}};
        }

        auto subspan(std::size_t new_offset, std::size_t new_size = std::dynamic_extent) const {
            // view_mapper is unaware of the element type, so we need to multiply by the size of the element
            return self().clone_with_new_view_mapper(view_mapper_t::subspan(
                new_offset,
                new_size
            ));
        }

    private:
        const Derived &self() const { return *static_cast<const Derived *>(this); }
    };

    template <cpts::mdview V, typename Derived>
    struct interface_base< V, Derived > : sardine::view_mapper< V >
    {
        using view_mapper_t = sardine::view_mapper< V >;

        using element_type = typename V::element_type;

        interface_base(const view_mapper_t & a) : view_mapper_t(a) {}
        interface_base(const interface_base &) = default;

        view_mapper_t       & view_mapper()       { return *this; }
        view_mapper_t const & view_mapper() const { return *this; }

        template<typename = void> // lazy compilation to avoid recursive type instantiation. TODO: check if this is necessary
        auto close_lead_dim() const requires (V::rank() > 0) {
            return submdspan(0);
        }

        template<class... SliceSpecifiers>
        auto submdspan(SliceSpecifiers... specs) const {
            return self().clone_with_new_view_mapper(this->submdspan_view_mapper(specs...));
        }

    private:
        const Derived &self() const { return *static_cast<const Derived *>(this); }
    };


    template <emu::cpts::any_string_view V, typename Derived>
    struct interface_base< V, Derived > : sardine::view_mapper< V >
    {
        using view_mapper_t = sardine::view_mapper< V >;

        using element_type = typename view_mapper_t::element_type;

        interface_base(const view_mapper_t & a) : view_mapper_t(a) {}
        interface_base(const interface_base &) = default;

        view_mapper_t       & view_mapper()       { return *this; }
        view_mapper_t const & view_mapper() const { return *this; }

        auto close_lead_dim() const
        {
            using new_type = interface_base<element_type, Derived>;
            using new_accessor_t = typename new_type::view_mapper_t;
            return new_type{new_accessor_t{this->offset}};
        }

        auto substr(std::size_t new_offset, std::size_t new_size = V::npos) const {
            // view_mapper is unaware of the element type, so we need to multiply by the size of the element
            return self().clone_with_new_view_mapper(view_mapper_t::subspan(
                new_offset,
                new_size
            ));
        }

    private:
        const Derived &self() const { return *static_cast<const Derived *>(this); }
    };

} // namespace sardine::buffer
