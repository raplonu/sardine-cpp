#pragma once

#include <sardine/json/base.hpp>

#include <emu/macro.hpp>
#include <emu/type_traits.hpp>
#include <emu/optional.hpp>

#include <fmt/format.h>

#include <memory>

namespace sardine
{

    struct json_t {

        struct maybe_delete {
            void operator()(json::impl_t* impl) const {
                if (do_delete) {
                    delete impl;
                }
            }

            bool do_delete = true;
        };

        std::shared_ptr<json::impl_t> impl;
        json::allocator alloc;

        json_t(json::allocator alloc = heap_allocator)
            : impl(new json::impl_t(jsoncons::json_object_arg, alloc), maybe_delete{true})
            , alloc(alloc)
        {}

        json_t(json::impl_t* impl, json::allocator alloc)
            : impl(impl, maybe_delete{false})
            , alloc(alloc)
        {}

        json_t(json::impl_t impl, json::allocator alloc)
            : impl(new json::impl_t(std::move(impl)), maybe_delete{true})
            , alloc(alloc)
        {}

        template<typename T>
        json_t& operator=(T&& value) {
            // Needs to use to_json to be sure to use allocator.
            *impl = jsoncons::json_type_traits<json::impl_t, emu::decay<T>>::to_json(EMU_FWD(value), alloc);
            return *this;
        }

        template<cpts::json_parsable T>
        T as() const {
            if constexpr ( std::is_same_v<json_t, T> ) {
                return *this;
            } else
                return impl->template as<T>();
        }

        template<cpts::json_parsable T>
        bool is() const {
            return impl->template is<T>();
        }

        auto at(auto&& idx) const {
            return json_t{&impl->at(EMU_FWD(idx)), alloc};
        }

        template<typename T>
        auto at(auto&& idx) const {
            return at(EMU_FWD(idx)).template as<T>();
        }

        template<typename T>
        emu::optional<T> opt() const {
            return as<emu::optional<T>>();
        }

        template<typename T>
        emu::optional<T> opt(auto&& idx) const {
            if (impl->contains(idx))
                return at(idx).template as<emu::optional<T>>();
            else
                return emu::nullopt;
        }

        // template<typename T>

        auto operator[](auto&& idx) const { return at(EMU_FWD(idx)); }

        json::impl_t& operator*() const { return *impl; }
        json::impl_t* operator->() const { return impl.get(); }

        // Providing a conversion operator enable static_cast conversion. i.e. using emu::as<T>(json)
        // template<cpts::json_parsable T>
        // operator T() const {
        //     return as<T>();
        // }

        static json_t parse(std::string_view s, json::allocator alloc = heap_allocator);

        static json_t null() {
            return json_t(json::impl_t(jsoncons::null_type(), jsoncons::semantic_tag::none), heap_allocator);
        }

    };

} // namespace sardine

template <typename CharT>
struct fmt::formatter<sardine::json_t, CharT> : fmt::formatter<sardine::json::impl_t, CharT>
{
    using base = fmt::formatter<sardine::json::impl_t, CharT>;

    template <typename FormatContext>
    auto format(const sardine::json_t &j, FormatContext &ctx) const {
        return base::format(*j, ctx);
    }
};
