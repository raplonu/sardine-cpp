#pragma once

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/string_generator.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>

#include <cstring>

PYBIND11_NAMESPACE_BEGIN(PYBIND11_NAMESPACE)

namespace detail
{

    template <>
    struct type_caster<boost::uuids::uuid> {
        PYBIND11_TYPE_CASTER(boost::uuids::uuid, _("uuid.UUID"));

        // Python -> C++: accept a `uuid.UUID` (via its .bytes attribute — a
        // 16-byte big-endian payload matching boost's in-memory layout) or a
        // canonical string form (parsed with boost::uuids::string_generator).
        bool load(handle src, bool) {
            if (hasattr(src, "bytes")) {
                object raw_obj = src.attr("bytes");
                if (!isinstance<bytes>(raw_obj))
                    return false;
                auto raw = reinterpret_borrow<bytes>(raw_obj);
                std::string_view view = raw;
                if (view.size() != value.size())
                    return false;
                std::memcpy(value.begin(), view.data(), value.size());
                return true;
            }
            if (isinstance<str>(src)) {
                try {
                    value = boost::uuids::string_generator{}(src.cast<std::string>());
                    return true;
                } catch (...) {
                    return false;
                }
            }
            return false;
        }

        // C++ -> Python: build a `uuid.UUID` from the raw 16-byte payload.
        static handle cast(const boost::uuids::uuid& src, return_value_policy, handle) {
            bytes raw(reinterpret_cast<const char*>(src.begin()), src.size());
            object uuid_mod = module_::import("uuid");
            return uuid_mod.attr("UUID")(arg("bytes") = std::move(raw)).release();
        }
    };

} // namespace detail

PYBIND11_NAMESPACE_END(PYBIND11_NAMESPACE)
