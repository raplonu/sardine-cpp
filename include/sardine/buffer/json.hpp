#pragma once

#include <sardine/view.hpp>
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/json.hpp>

namespace sardine::json
{

    template<typename T>
    struct storage {
        static constexpr bool default_ = true;

        using impl_type = T;

        json_t json;
        impl_type local_value;

        storage(json_t j)
            : json(std::move(j))
            , local_value(json.as<T>())
        {}

        span_b view() {
            return std::as_writable_bytes(std::span{&local_value, 1});
        }

        void send() { json = local_value; }
        void recv() { local_value = json.as<T>(); }
    };

    template<sardine::cpts::view View>
    struct storage< View > {

        using value_type = typename View::value_type;

        using impl_type = std::vector<value_type>;

        json_t json;
        impl_type local_value;

        storage(json_t j)
            : json(std::move(j))
            , local_value(json.template as<impl_type>())
        {}

        span_b view() {
            return std::as_writable_bytes(std::span{local_value});
        }

        void send() {
            std::ranges::transform(local_value, json->array_range().begin(), [alloc = json.alloc](const auto &v) {
                return jsoncons::json_type_traits<sardine::json::impl_t, value_type>::to_json(v, alloc);
            });
        }
        void recv() {
            std::ranges::transform(json->array_range(), local_value.begin(), [](const auto& j){
                return j.template as<value_type>(); // TODO: try to perform the operation using static_cast instead.
            });
        }
    };

    template<typename T>
    struct producer_consumer
    {
        storage<T> s;

        producer_consumer(storage<T> s)
            : s(s)
        {}

        span_b view() {
            return s.view();
        }

        void recv(host_ctx&) { s.recv(); }
        void send(host_ctx&) { s.send(); }
        void revert() {}
    };

namespace cpts
{

    template<typename T>
    concept is_default = storage<T>::default_ == true;

    template<typename T>
    concept is_custom = not is_default<T>; // TODO check if could be done inline (without is_default)

    // Check if T is handle by json either by providing a custom value class or by being json parsable.
    template<typename T>
    concept value_parsable = is_custom<T> or sardine::cpts::json_parsable<T>;

} // namespace cpts

    emu::optional<url> as_url(json_t json);

    template<typename T, typename Ctx>
    struct factory : sardine::buffer::interface::factory<Ctx>
    {
        using storage_t = json::storage<T>;

        storage_t storage;
        map_t parameters;
        md_descriptor_impl md_descriptor;

        factory(json_t json, map_t parameters, md_descriptor_impl md_descriptor)
            : storage(std::move(json))
            , parameters(std::move(parameters))
            , md_descriptor(std::move(md_descriptor))
        {}

        std::span<const std::size_t> extents() const override { return md_descriptor.extents(); }
        bool is_strided() const override { return md_descriptor.is_strided(); }
        std::span<const std::size_t> strides() const override { return md_descriptor.strides(); }

        result< s_producer<Ctx> > create_producer() override {
            auto prod = producer_consumer<T>{storage};
            if (parameters->contains("buffer")) {
                auto buffer_prod = buffer::circular_producer<Ctx, producer_consumer<T> >{std::move(prod), parameters["buffer"]};

                return buffer::make_s_producer<Ctx>(std::move(buffer_prod));
            }
            return buffer::make_s_producer<Ctx>(std::move(prod));
        }

        result< s_consumer<Ctx> > create_consumer() override {
            auto cons = producer_consumer<T>{storage};
            if (parameters->contains("buffer")) {
                auto buffer_cons = buffer::circular_consumer<Ctx, producer_consumer<T> >{std::move(cons), parameters["buffer"]};

                return buffer::make_s_consumer<Ctx>(std::move(buffer_cons));
            }
            return buffer::make_s_consumer<Ctx>(std::move(cons));
        }

        using factory_t = sardine::factory<T, Ctx>;

        static result< s_factory<Ctx> > create(json_t j, map_t parameters) {
            if constexpr (std::is_same_v<T, url>) {
                // if T is url, then just wrap json.
                return std::make_shared<factory>(std::move(j), parameters);
            } else {
                // if T is not url, then try to open url.
                return as_url(j) // try to cast to url
                    // Returns second function return type. Here result<factory_t>.
                    .map_or_else( // if we managed to parse an url, give it to factory_t::create.
                        [&](url u) -> result< s_factory<Ctx> > {
                            // open it with current parameters.
                            return factory_t::create_impl(u, parameters);
                        },
                        [&] () -> result< s_factory<Ctx> > {
                            // if json is an object and contains "_url" key, then open it with current parameters.
                            if (j->is_object() and j->contains("_url")) {
                                return as_url(j.at("_url"))
                                    .map_or(
                                        [&](url u) {
                                            // Check if json contains parameters key.
                                            if (j->contains("parameters") and j.at("parameters")->is_object()) {

                                                map_t p = apply_patch(j.at("parameters"), parameters);
                                                return factory_t::create_impl(u, p);
                                            }
                                            else
                                                return factory_t::create_impl(u, parameters);
                                        },
                                        result< s_factory<Ctx> >(emu::unexpect, fmt::format("Could not parse \"_url\" as an url from {}", j))
                                    );
                            } else if constexpr (cpts::value_parsable<T>) {
                                //TODO for new API, T is always a scalar type. The url specifies if it is a scalar or a view.
                                if (j->template is<typename storage_t::impl_type>()) {
                                    auto md = make_md_descriptor(parameters);

                                    return std::make_shared<factory>(std::move(j), std::move(parameters), *std::move(md));
                                }
                                else
                                    return emu::unexpected(fmt::format("{} is not parsable as {}", *j, emu::type_name<T>));
                            } else
                                return emu::unexpected(fmt::format("Type {} not supported by json", emu::type_name<T>));
                        }
                    );
            }
        }

        static result< s_factory<Ctx> > create(url_view u, map_t parameters) {
            auto json = sardine::json::from_url<json_t>(u);
            if (not json) return emu::unexpected(json.error());

            return create(std::move(json.value()), parameters);
        }
    };

} // namespace sardine::json
