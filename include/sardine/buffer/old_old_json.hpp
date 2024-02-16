#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

namespace sardine::json
{

namespace detail
{

    template<typename T>
    struct adaptor {

        using impl_type = T;

        impl_type local_value;

        adaptor(json_t& json)
            : local_value( json.as<T>() )
        {}

        void send(json_t& json) {
            json = local_value;
        }

        void recv(const json_t& json) {
            local_value = json.as<T>();
        }

        std::span<T> view() const {
            return std::span{&local_value, 1};
        }
    };

    template<typename T>
    struct adaptor< std::span<T> > {

        using value_type = typename std::span<T>::value_type;
        using impl_type = std::vector<value_type>;

        impl_type local_value;

        adaptor(json_t& json)
            : local_value(json->size())
        {
            recv(json);
        }

        void send(json_t& json) {
            // Avoid using simple assignment to avoid useless reallocation.
            std::ranges::transform(local_value, json->array_range().begin(), [alloc = json.alloc](const auto &v) {
                return jsoncons::json_type_traits<sardine::json::impl_t, value_type>::to_json(v, alloc);
            });
        }

        void recv(json_t& json) {
            std::ranges::transform(json->array_range(), local_value.begin(), [](const auto& j){
                return j.template as<value_type>(); // TODO: try to perform the operation using static_cast instead.
            });
        }

        std::span<T> view() const {
            return local_value;
        }
    };

} // namespace detail

    template<typename T>
    struct value {
        // Flag to let the type system know that this implementation use the json parser.
        // Other implementations don't need to define this flag.
        static constexpr bool default_ = true;

        using impl_type = typename detail::adaptor<T>::impl_type;

        json_t json;
        detail::adaptor<T> local_value;

        value(json_t j, map_t parameter)
            : json(std::move(j))
            , local_value(json)
        {}

        auto init() { return local_value.view(); }
        void send() { local_value.send(this->json); }
        void recv() { local_value.recv(this->json); }
    };

    template<typename T>
    struct producer_consumer {
        json::value<T> value;

        producer_consumer(json_t json, map_t parameter)
            : value(json, parameter)
        {}

        auto view()          { value.view(); }
        void send(host_ctx&) { value.send(); }
        void recv(host_ctx&) { value.recv(); }
        void revert()        { }
    };

    namespace cpts
    {

        template<typename T>
        concept is_default = value<T>::default_ == true;

        template<typename T>
        concept is_custom = not is_default<T>; // TODO check if could be done inline (without is_default)

        // Check if T is handle by json either by providing a custom value class or by being json parsable.
        template<typename T>
        concept value_parsable = is_custom<T> or sardine::cpts::json_parsable<T>;

    } // namespace cpts

    emu::optional<url> as_url(json_t json);

    template<typename T>
    struct factory : sardine::factory<T>::interface
    {
        using view_type   = sardine::view_type<T>;

        json_t json;
        map_t parameter; // try to avoid copy

        factory(json_t json, map_t parameter)
            : json(std::move(json))
            , parameter(parameter)
        {}

        using value_t = sardine::value<T>;

        result<value_t> create_value() override {
            if constexpr (cpts::value_parsable<view_type>) {
                return value_t::create(value<view_type>(json), parameter);

            } else
                return emu::unexpected(fmt::format("Type {} not supported by json", type_name_v<T>));
        }

        using producer_t = sardine::producer<T, host_ctx>;

        result<producer_t> create_producer() override {
            if constexpr (cpts::value_parsable<view_type>) {
                auto impl = producer_consumer<view_type>{json, parameter};

                return producer_t::create(std::move(impl), parameter);
            } else
                return emu::unexpected(fmt::format("Type {} not supported by json", type_name_v<T>));
        }

        using consumer_t = sardine::consumer<T, host_ctx>;

        result<consumer_t> create_consumer() override {
            if constexpr (cpts::value_parsable<view_type>) {
                auto impl = producer_consumer<view_type>{json, parameter};

                return consumer_t::create(std::move(impl), parameter);
            } else
                return emu::unexpected(fmt::format("Type {} not supported by json", type_name_v<T>));
        }

        using factory_t = sardine::factory<T>;

        static result<factory_t> create(json_t m, map_t parameter) {
            if constexpr (std::is_same_v<T, url>) {
                // if T is url, then just wrap json.
                return factory_t{std::make_shared<factory>(std::move(m), parameter)};
            } else {
                // if T is not url, then try to open url.
                return as_url(m) // try to cast to url
                    // Returns second function return type. Here result<factory_t>.
                    .map_or_else( // if we managed to parse an url, give it to factory_t::create.
                        [&](url u) -> result<factory_t> {
                            // open it with current parameter.
                            return factory_t::create(u, parameter);
                        },
                        [&] () -> result<factory_t> {
                            // if json is an object and contains "_url" key, then open it with current parameter.
                            if (m->is_object() and m->contains("_url")) {
                                return as_url(m.at("_url"))
                                    .map_or(
                                        [&](url u) {
                                            // Check if json contains parameter key.
                                            if (m->contains("parameter") and m.at("parameter")->is_object()) {

                                                map_t p = apply_patch(m.at("parameter"), parameter);
                                                return factory_t::create(u, p);
                                            }
                                            else
                                                return factory_t::create(u, parameter);
                                        },
                                        result<factory_t>(emu::unexpect, fmt::format("Could not parse \"_url\" as an url from {}", m))
                                    );
                            } else if constexpr (cpts::value_parsable<view_type>) {
                                if (m->template is<typename value<view_type>::impl_type>())
                                    return factory_t{std::make_shared<factory>(std::move(m), parameter)};
                                else
                                    return emu::unexpected(fmt::format("{} is not parsable as {}", *m, type_name_v<T>));
                            } else
                                return emu::unexpected(fmt::format("Type {} not supported by json", type_name_v<T>));
                        }
                    )
                    .value();
            }
        }

        static result<factory_t> create(url_view u, map_t parameter) {

            return sardine::json::from_url<json_t>(u)
                .and_then([&](json_t json) {
                    return create(std::move(json), parameter);
                }
            );
        }
    };

} // namespace sardine::json
