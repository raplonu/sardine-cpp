#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/type/url.hpp>
#include <sardine/json.hpp>

#include <emu/mdspan.hpp>
#include <emu/info.hpp>

#include <fmt/format.h>

namespace sardine
{

// namespace accessor
// {

//     template<typename T>
//     struct adaptor {
//         using shm_type = std::span<T>;
//         using return_type = T&;

//         adaptor(map_t parameter) {}

//         return_type convert(shm_type value) {
//             return value.front();
//         }

//         // Not used since we are not using a view.
//         // return_type convert_buffer(shm_type value) {
//         //     return convert(value);
//         // }
//     };

//     template<typename T, std::size_t Extent>
//     struct adaptor<std::span<T, Extent>> {
//         using shm_type = std::span<T>;
//         using return_type = std::span<T, Extent>;

//         adaptor(map_t parameter) {
//             // test for subspan and maybe separate fixed and dynamic extent.
//         }

//         return_type convert(shm_type value) {
//             if constexpr (Extent == std::dynamic_extent)
//                 return value;
//             else
//                 return value.template first<Extent>();
//         }

//         // Use to convert a local buffer to a return_type.
//         return_type convert_buffer(shm_type value) {
//             return convert(value);
//         }
//     };

//     template<emu::cpts::mdspan MdSpan>
//     struct adaptor< MdSpan > {
//         using shm_type = std::span< typename MdSpan::value_type >;
//         using return_type = MdSpan;

//         using mapping_type = typename MdSpan::mapping_type;

//         adaptor(map_t parameter)
//             : mapping(init_mapping<MdSpan>(parameter))
//         {}

//         mapping_type mapping;

//         return_type convert(shm_type value) {
//             return {value.data(), mapping};
//         }

//         return_type convert_buffer(shm_type value) {
//             // As oppose to convert, this function is used to convert a local buffer which is never strided.
//             return {value.data(), mapping.extents()};
//         }
//     };

// } // namespace accessor

    template<typename T, typename Storage, typename Accessor>
    struct box_impl {

        Storage storage;
        Accessor accessor;
        host_ctx ctx = {};

        T init() {
            return accessor.convert(storage.view());
        }

        void send(const T& value) {
            accessor.convert(storage.view()) = value;
            storage.send(ctx);
        }

        void recv(T& value) {
            storage.recv(ctx);
            value = accessor.convert(storage.view());
        }
    };

    template<sardine::cpts::view View, typename Storage, typename Accessor>
    struct box_impl<View, Storage, Accessor> {

        //TODO: strided view is not supported yet.

        using value_type = typename View::value_type;

        Storage storage;
        Accessor accessor;
        std::vector<value_type> buffer;
        host_ctx ctx = {};


        box_impl(Storage storage, Accessor accessor)
            : storage(std::move(storage)) // maybe strided
            , accessor(std::move(accessor))
            , buffer(storage.view().size()) // never strided
        {}

        View init() {
            return accessor.convert(storage.view());
        }

        void send(const View&) {
            auto view = accessor.convert(storage.view());
            if (emu::detail::c_contigous(view)) {
                value_type* ptr;
                if constexpr (emu::cpts::mdspan<View>) {
                    ptr = view.data_handle();
                } else {
                    ptr = view.data();
                }
                std::ranges::copy(buffer, ptr);
            } else
                throw std::runtime_error("copy of a strided range: not implemented");

            storage.send(ctx);
        }

        void recv(View& value) {
            storage.recv(ctx);

            auto view = accessor.convert(storage.view());
            if (emu::detail::c_contigous(view)) {
                const value_type* ptr;
                if constexpr (emu::cpts::mdspan<View>) {
                    ptr = view.data_handle();
                } else {
                    ptr = view.data();
                }
                std::ranges::copy_n(ptr, view.size(), buffer.begin());
            } else
                throw std::runtime_error("copy of a strided range: not implemented");
            value = accessor.convert_buffer(buffer);
        }
    };


    template <typename Storage, typename Accessor>
    struct consumer {

        Storage storage;
        Accessor accessor;

        decltype(auto) view() { return accessor.convert(storage.view()); }
        void recv(host_ctx& ctx) { storage.recv(ctx); }
        void revert() { storage.revert(); }
    };

    template <typename Storage, typename Accessor>
    struct producer {

        Storage storage;
        Accessor accessor;

        decltype(auto) view() { return accessor.convert(storage.view()); }
        void send(host_ctx& ctx) { storage.send(ctx); }
        void revert() { storage.revert(); }
    };

    struct index
    {
        enum class next_policy
        {
            last,
            next
        };

        enum class usage
        {
            producer,
            consumer
        };

        box<std::size_t> global_index; // move to 2 values to but able to detect full vs empty.
        std::size_t local_index;
        std::size_t buffer_nb;
        std::size_t size;
        std::size_t offset;

        next_policy policy;

        std::size_t save_index;

        index(map_t parameter, usage u);

        // check if the next index is available
        bool has_next();

        void send();
        void recv();

        void revert_send();
        void revert_recv();

        auto subspan(emu::cpts::span auto span) {
            return span.subspan(local_index * offset, size);
        }

    };

    inline auto format_as(index::next_policy p) {
        switch (p) {
            case index::next_policy::last : return "last";
            case index::next_policy::next : return "next";
        }
        EMU_UNREACHABLE;
    }

    template<typename T, typename Ctx, typename Impl>
    struct buffer_producer_adaptor
    {

        buffer_producer_adaptor(Impl impl, map_t parameter)
            : impl  (std::move(impl))
            , idx (parameter, index::usage::producer)
        {}

        Impl impl;
        index idx;

        auto view() {
            auto res = idx.subspan(emu::as_t<T>(impl.view()));
            return emu::as_writable_bytes(res);
        }

        void send(host_ctx& ctx) {
            // order does not matter here.
            idx.send();
            impl.send(ctx);
        }

        void revert() {
            idx.revert_send();
        }

    };

    template<typename T, typename Ctx, typename Impl>
    struct buffer_consumer_adaptor
    {

        buffer_consumer_adaptor(Impl impl, map_t parameter)
            : impl  (std::move(impl))
            , idx (parameter, index::usage::consumer)
        {}

        Impl impl;
        index idx;

        auto view() {
            auto res = idx.subspan(emu::as_t<T>(impl.view()));
            return emu::as_writable_bytes(res);
        }

        void recv(host_ctx& ctx) {
            // order does not matter here.
            idx.recv();
            impl.recv(ctx);
        }

        void revert() {
            idx.revert_recv();
        }

    };

} // namespace sardine

JSONCONS_ENUM_TRAITS(sardine::index::next_policy, last, next)
