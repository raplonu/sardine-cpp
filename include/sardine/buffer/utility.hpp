#pragma once

#include <sardine/type.hpp>
#include <sardine/sequenced/package.hpp>

#include <vector>

namespace sardine::buffer
{

// namespace detail
// {

//     template <typename T>
//     struct adaptor_type {
//         // using value_type = T;
//         // using proxy_type = T;
//         using interface_type = T&;
//     };

//     template <cpts::all_view V>
//     struct adaptor_type< V > {
//         // using value_type = typename V::value_type;
//         // using proxy_type = std::span<value_type>;
//         using interface_type = V;
//     };

// } // namespace detail

//     /// Type returned by producer and consumer.
//     /// For values, result is a reference to the value.
//     /// For views, result is the view itself.
//     template<typename T>
//     using interface_type = typename detail::adaptor_type<T>::interface_type;

    template<typename T>
    struct storage
    {
        using type = emu::rm_cvref<T>;

        type value;

        storage(T value)
            : value(value)
        {}
    };

    template<emu::cpts::tensor Tensor>
    struct storage< Tensor >
    {
        using tensor_traits = emu::tensor_traits<Tensor>;
        using value_type = typename tensor_traits::element_type;

        //TODO: Need to know where the data should be based on the package manifest. For now, we just copy it in a local vector.
        // Unless the Tensor specifies a accessor that can tell where the data is, a default_accessor will leave the decision to the manifest.
        std::vector< value_type > local_data;

        Tensor value;

        storage(Tensor shm_data)
            : local_data(
                tensor_traits::data_handle(shm_data),
                tensor_traits::data_handle(shm_data) + tensor_traits::required_span_size(shm_data)
            )
            , value(local_data)
        {}
    };

namespace detail
{

    template<typename Src, typename Dst, typename Ctx>
    struct copy_impl;

    /**
     * @brief Default implementation of copy.
     *
     * @tparam Src
     * @tparam Dst
     * @tparam Ctx
     */
    template<typename Src, typename Dst>
    struct copy_impl<Src, Dst, sequenced::context>
    {
        static void copy(const Src& src, Dst& dst, sequenced::context& ) {
            dst = src;
        }
    };

    template<typename T, typename Ctx>
    struct copy_impl< std::span<T>, std::span<T>, Ctx >
    {
        static void copy(const std::span<T>& src, std::span<T>& dst, Ctx& ) {
            std::copy(src.begin(), src.end(), dst.begin());
        }
    };

} // namespace detail

    template<typename Src, typename Dst, typename Ctx>
    void copy(const Src& src, Dst& dst, Ctx& ctx) {
        detail::copy_impl<Src, Dst, Ctx>::copy(src, dst, ctx);
    }

} // namespace sardine::buffer
