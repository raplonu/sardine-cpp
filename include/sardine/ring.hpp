#pragma once

#include <sardine/buffer/base.hpp>

namespace sardine::ring
{
    constexpr auto url_scheme = "ring";

    struct index
    {
        enum class next_policy {
            last, next
        };

        enum class usage {
            producer, consumer
        };

        box<std::size_t> global_index; // move to 2 values to be able to detect full vs empty.
        std::size_t idx;
        std::size_t buffer_nb;
        next_policy policy;

        std::size_t save_index = {};

        index(box<std::size_t> global_index, std::size_t buffer_nb, next_policy policy);

        // check if the next index is available
        bool has_next();

        void send();
        void recv();

        void revert_send();
        void revert_recv();

        sardine::url url() const {
            sardine::url u = global_index.url();

            auto param_ref = u.params();

            param_ref.set("buffer_nb", fmt::to_string(buffer_nb));
            param_ref.set("policy", fmt::to_string(policy));
            // {
            //     json_t j(json::object_arg);

            //     j["bnb"] = buffer_nb;
            //     j["policy"] = policy;

            //     url.parameters().set("parameters", fmt::to_string(j));
            // }

            return u;
        }

        static result<index> open(sardine::url url, std::size_t buffer_nb, next_policy policy);

        // template<typename Idx>
        // result<index> create(Idx&& idx, std::size_t buffer_nb, next_policy policy = next_policy::last) {
        //     auto url = url_of(std::forward<Idx>(idx));
        //     if (not url)
        //         return unexpected(url.error());

        //     auto b = box<std::size_t>::open(*url);
        //     if (not b)
        //         return unexpected(b.error());

        //     return index(*std::move(b), buffer_nb, policy);
        // }

    };

    inline auto format_as(index::next_policy p) {
        switch (p) {
            case index::next_policy::last : return "last";
            case index::next_policy::next : return "next";
        }
        EMU_UNREACHABLE;
    }

    // template<typename SharedImpl>
    // struct buffer {
    //     // sardine::url url;
    //     SharedImpl impl;
    //     std::size_t offset; // distance from the start of the buffer
    //     std::size_t stride; // distance between buffers
    //     std::size_t size; // size of the buffer

    //     sardine::url url() const {
    //         auto url = impl->url();
    //         {
    //             json_t j(jsoncons::json_object_arg);

    //             j["offset"] = offset;
    //             j["stride"] = stride;
    //             j["size"] = size;

    //             url.parameters().set("parameters", fmt::to_string(j));
    //         }

    //         return url;
    //     }

    //     template<typename T>
    //     static result<buffer> create(T&& t, std::size_t offset, std::size_t stride) {
    //         auto url = url_of(EMU_FWD(t));
    //         if (not url)
    //             return unexpected(url.error());

    //         return buffer(*std::move(url), offset, stride);
    //     }


    //     template<emu::cpts::span Span>
    //     static result<buffer> create(Span span, std::size_t offset, std::size_t stride) {
    //         auto url = url_of(EMU_FWD(span));
    //         if (not url)
    //             return unexpected(url.error());

    //         return buffer(*std::move(url), offset, stride);
    //     }

    //     template<emu::cpts::span Span>
    //     static result<buffer> create(Span span) {
    //         auto url = url_of(EMU_FWD(span));
    //         if (not url)
    //             return unexpected(url.error());

    //         return buffer(*std::move(url), 0, 1);
    //     }


    //     template<emu::cpts::mdspan MdSpan>
    //     static result<buffer> create(MdSpan mdspan) {
    //         //
    //         auto submdspan = emu::submdspan(mdspan, 0);
    //         auto url = url_of(EMU_FWD(submdspan));
    //         if (not url)
    //             return unexpected(url.error());

    //         //TODO: remove first dimension

    //         return buffer(*std::move(url), 0, mdspan.stride(0));
    //     }
    // };

} // namespace sardine::ring
