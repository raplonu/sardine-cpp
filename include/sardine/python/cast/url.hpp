#pragma once

#include <sardine/type/url.hpp>

#include <emu/nanobind.hpp>
#include <emu/nanobind/format.hpp>
#include <emu/optional.hpp>

#include <nanobind/nanobind.h>

namespace nb = nanobind;

namespace sardine::cast::url
{

    inline nb::module_ parse_module() {
        return nb::module_::import_("urllib.parse");
    }

    inline nb::handle to_handle(sardine::url_view u) {
        return parse_module().attr("urlparse")(u.buffer()).inc_ref();
    }

    inline emu::optional<sardine::url> from_handle(nb::handle h) {
        if (not h.is_none()) {
            nb::str s;

            if      (emu::nanobind::isinstance(h, parse_module().attr("ParseResult")) )
                s = nb::str(h.attr("geturl")());
            else if (nb::isinstance<nb::str>(h))
                s = nb::str(h);
            else
                return emu::nullopt;


            auto result = boost::urls::parse_uri(s.c_str());


            if (result.has_value()) {
                return sardine::url(result.value());
            }
        }
        return emu::nullopt;
    }

} // namespace sardine::cast::url

template<>
struct nanobind::detail::type_caster< sardine::url >
{
    NB_TYPE_CASTER(sardine::url, const_name("url"));

    bool from_python(handle src, uint8_t flags, cleanup_list *cleanup) {
        return sardine::cast::url::from_handle(src)
            .map([&](auto new_value) -> bool {
                value = std::move(new_value);
                return true;
            })
            .value_or(false);
    }

    static handle from_cpp(sardine::url value, rv_policy policy, cleanup_list *cleanup) {
        return sardine::cast::url::to_handle(value);
    }
};

template<>
struct nanobind::detail::type_caster< sardine::url_view >
{
    NB_TYPE_CASTER(sardine::url_view, const_name("url_view"));

    bool from_python(handle src, uint8_t flags, cleanup_list *cleanup) {
        // return sardine::cast::url::from_handle(src)
        //     .map([&](auto new_value) -> bool {
        //         value = std::move(new_value);
        //         return true;
        //     })
        //     .value_or(false);
        return false; // cannot convert from handle to url_view
    }

    static handle from_cpp(sardine::url_view value, rv_policy policy, cleanup_list *cleanup) {
        return sardine::cast::url::to_handle(value);
    }
};
