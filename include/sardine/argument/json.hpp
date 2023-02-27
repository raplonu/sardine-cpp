#pragma once

#include <sardine/argument/base.hpp>
#include <sardine/type.hpp>
#include <sardine/type/json.hpp>

#include <emu/optional.h>

#include <jsoncons_ext/mergepatch/mergepatch.hpp>

#include <algorithm>
#include <span>

namespace sardine::argument::json
{

    // template <typename T>
    // concept IsJsonParsable = json_type_traits<json, T>::is_compatible or not requires(){json_type_traits<json, T>::is_compatible;};

    template <typename T>
    concept JsonParsable = requires(T value, json_handle handle)
    {
        value = handle.json->as<T>();
        *handle.json = jsoncons::json_type_traits<shm_json, T>::to_json(value, handle.alloc);
    };

    template <typename T>
    struct Argument : Interface<T>
    {
        static constexpr bool custom_json_handle = false;
        using impl_type = T;

        Argument(json_handle handle) : handle(handle)
        {
        }

        json_handle handle;

        void recv(T &value) override
        {
            value = handle.json->as<T>();
        }

        void send(const T &value) override
        {
            *handle.json = jsoncons::json_type_traits<shm_json, T>::to_json(value, handle.alloc);
        }
    };

    template <typename T>
    struct Argument<std::vector<T>> : Interface<std::vector<T>>
    {
        static constexpr bool custom_json_handle = true;

        Argument(json_handle handle) : handle(handle)
        {
        }

        json_handle handle;

        void recv(std::vector<T> &value) override
        {
            // Avoid using simple assignement to avoid useless reallocation.
            value.resize(handle.json->size());
            std::ranges::transform(handle.json->array_range(), value.begin(), [](const auto &json) { return json.template as<T>(); });
        }

        void send(const std::vector<T> &value) override
        {
            // Avoid using simple assignement to avoid useless reallocation.
            handle.json->resize(value.size());
            std::ranges::transform(value, handle.json->array_range().begin(), [&](const auto &v) {
                return jsoncons::json_type_traits<shm_json, T>::to_json(v, handle.alloc);
            });
        }
    };

    template <typename Span>
    requires std::is_base_of_v<std::span<typename Span::element_type>, Span>
    struct Argument<Span> : Interface<Span>
    {
        static constexpr bool custom_json_handle = true;
        using impl_type = std::vector<typename Span::value_type>;

        Argument(json_handle handle) : impl(handle)
        {}

        Argument<impl_type> impl;

        impl_type buffer;

        // value_type is the non const version of element_type.
        // std::vector<typename Span::value_type> buffer;

        void recv(Span &value) override
        {
            impl.recv(buffer);
            value = buffer;
        }

        void send(const Span &) override
        {
            impl.send(buffer);
        }
    };

    template<typename T>
    constexpr bool CustomJsonHandle = Argument<T>::custom_json_handle;

    json_handle from_url(const url &u);

    emu::optional_t<url> as_url(const shm_json &json);

    template <typename T>
    std::unique_ptr<Interface<T>> instance(const url &u, sardine::json patch)
    {
        auto handle = from_url(u);

        return as_url(*handle.json)     // try to extract url from json.
            .map([&](url new_u) { return argument::instance<T>(u, patch); } ) // if it's a url, parse it.
            .or_else([&] () -> emu::optional_t<std::unique_ptr<Interface<T>>> { // else,
                if (handle.json->is_object() and handle.json->contains("$url"))
                {
                    auto url = as_url((*handle.json)["$url"]);
                    if (url) {
                        if (handle.json->contains("parameter") and (*handle.json)["parameter"].is_object())
                        {
                            // TODO FIX, cannot copy parameter into j because not same type.
                            // Possible solution: decode + encode.
                            // Open a ticket on https://github.com/danielaparker/jsoncons/issues.
                            // auto range = (*handle.json)["parameter"].object_range();
                            sardine::json j; //(jsoncons::json_object_arg, range.begin(), range.end());
                            jsoncons::mergepatch::apply_merge_patch(j, patch);

                            return argument::instance<T>(*url, j);
                        }
                        else
                            return argument::instance<T>(*url, patch);
                    }
                }
                return emu::nullopt;
            })
            .or_else([&] {              // else, get the required value.
                if constexpr (JsonParsable<T> or CustomJsonHandle<T>)
                {
                    if (handle.json->is<typename Argument<T>::impl_type>())
                        return std::make_unique<Argument<T>>(handle);
                    else
                        throw std::runtime_error(fmt::format("{} from {} is not parsable as {}", *handle.json, u, type_name_v<T>));
                }
                else
                    throw std::runtime_error(fmt::format("Type {} not supported by json", type_name_v<T>));
            })
            .value();
    }

} // namespace sardine::argument::json
