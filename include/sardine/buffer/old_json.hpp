#pragma once

#include <sardine/view.hpp>
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/json.hpp>

namespace sardine::json
{

namespace storage
{

    template<typename T>
    struct adaptor {
        static constexpr bool default_ = true;

        using impl_type = T;

        json_t json;
        impl_type local_value;

        adaptor(json_t j)
            : json(std::move(j))
            , local_value(json.as<T>())
        {}

        auto view() {
            return std::as_writable_bytes(std::span{&local_value, 1});
        }

        void send(host_ctx&) { json = local_value; }
        void recv(host_ctx&) { local_value = json.as<T>(); }
        void revert() {}
    };

    template<sardine::cpts::view View>
    struct adaptor< View > {

        using value_type = typename View::value_type;

        using impl_type = std::vector<value_type>;

        json_t json;
        impl_type local_value;

        adaptor(json_t j)
            : json(std::move(j))
            , local_value(json.template as<impl_type>())
        {}

        auto view() {
            return std::as_writable_bytes(std::span{local_value});
        }

        void send(host_ctx&) {
            std::ranges::transform(local_value, json->array_range().begin(), [alloc = json.alloc](const auto &v) {
                return jsoncons::json_type_traits<sardine::json::impl_t, value_type>::to_json(v, alloc);
            });
        }
        void recv(host_ctx&) {
            std::ranges::transform(json->array_range(), local_value.begin(), [](const auto& j){
                return j.template as<value_type>(); // TODO: try to perform the operation using static_cast instead.
            });
        }
        void revert() {}
    };

} // namespace storage

namespace cpts
{

    template<typename T>
    concept is_default = storage::adaptor<T>::default_ == true;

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
        using storage_t = storage::adaptor<T>;
        using accessor_t = view_converter<T>;
        using element_type = typename accessor_t::element_type;

        // json_t json;
        storage_t storage;
        accessor_t accessor;
        map_t parameter; // try to avoid copy

        factory(json_t json, accessor_t accessor, map_t parameter)
            : storage(std::move(json))
            , accessor(accessor)
            , parameter(parameter)
        {}

        using box_t = sardine::box<T>;

        result<box_t> create_box() override {
            auto impl = box_impl<T, storage_t, accessor_t>(std::move(storage), accessor);

            return box_t::create(std::move(impl));
        }

        using producer_t = sardine::producer<T, host_ctx>;

        result<producer_t> create_producer() override {
            if (parameter->contains("buffer")) {
                auto buffer_storage = buffer_producer_adaptor<element_type, host_ctx, decltype(storage)>{std::move(storage), parameter["buffer"]};

                return producer_t::create(producer{std::move(buffer_storage), accessor});
            } else
                return producer_t::create(producer{std::move(storage), accessor});
        }

        using consumer_t = sardine::consumer<T, host_ctx>;

        result<consumer_t> create_consumer() override {
            if (parameter->contains("buffer")) {
                auto buffer_storage = buffer_consumer_adaptor<element_type, host_ctx, decltype(storage)>{std::move(storage), parameter["buffer"]};

                return consumer_t::create(consumer{std::move(buffer_storage), accessor});
            } else
                return consumer_t::create(consumer{std::move(storage), accessor});
        }

        using factory_t = sardine::factory<T>;

        static result<factory_t> instantiate(json_t m, map_t parameter) {
            return view_converter<T>::create(parameter).map([&](auto accessor) {
                return factory_t{std::make_shared<factory>(m, accessor, parameter)};
            });
        }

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
                            } else if constexpr (cpts::value_parsable<T>) {
                                //TODO for new API, T is always a scalar type. The url specifies if it is a scalar or a view.
                                if (m->template is<typename storage_t::impl_type>())
                                    return instantiate(m, parameter);
                                else
                                    return emu::unexpected(fmt::format("{} is not parsable as {}", *m, emu::type_name<T>));
                            } else
                                return emu::unexpected(fmt::format("Type {} not supported by json", emu::type_name<T>));
                        }
                    );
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