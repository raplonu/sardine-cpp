#pragma once

// Reusable "manifest-aware" test types: each exposes a static from_manifest, so
// memory::context::from_manifest routes them through the manifest_aware
// default_claim_mapper and the claim_converter. Together they exercise every
// branch of claim_converter::operator():
//
//   RequestField   -> claim_request      (memory::request<int>) + claim_value (bool)
//   ClaimField     -> claim_claim        (memory::claim<int>)
//   ManagedFnField -> claim_managed_fn   (memory::managed_request_fn<F>)
//   EmplaceField   -> claim_managed_emplace (memory::managed_request_emplace<int,int>)
//   PlainValues    -> claim_value        (int, std::string, bool; no memory backing)
//   MultiBranch    -> two request<int> + a plain bool, in one manifest array

#include <sardine/memory.hpp>
#include <sardine/region/managed.hpp>
#include <sardine/memory/pointer.hpp>

#include <span>
#include <string>
#include <utility>
#include <vector>

namespace sardine_test
{
    namespace memory = sardine::memory;
    namespace region = sardine::region;
    namespace json   = sardine::json;
    using sardine::make_mapping_descriptor;

    // claim_request + claim_value -----------------------------------------
    struct RequestField
    {
        int& value;
        bool flag;

        static json::array make_manifest(const memory::issuer& issuer, bool flag) {
            return json::array{ issuer.make_manifest(make_mapping_descriptor<int>()), flag };
        }

        static RequestField from_manifest(memory::request<int&> req, bool flag) {
            return RequestField{ req.value, flag };
        }
    };

    //TODO: remove related tests
    // // claim_claim ----------------------------------------------------------
    // // Stores the whole owning claim (value + package) to demonstrate that the
    // // claim<T> branch hands ownership of the backing package to the caller.
    // // The branch returns claim_from_manifest<access_type_of<U>>, so the request
    // // must name claim<int&> (access_type_of<int&> == int&) for the types to line up.
    // struct ClaimField
    // {
    //     int& value;

    //     static json::array make_manifest(const memory::issuer& issuer) {
    //         return json::array{ issuer.make_manifest(make_mapping_descriptor<int>()) };
    //     }

    //     static ClaimField from_manifest(int& value) {
    //         return ClaimField{ value };
    //     }

    //     int& ref() { return value; }
    // };

    // claim_managed_fn -----------------------------------------------------
    struct Widget { int i; char c; bool b; };

    struct ManagedFnField
    {
        Widget& widget;

        static constexpr auto make_widget = [](int i, char c, bool b) {
            return Widget{ i, c, b };
        };

        static json::array make_manifest(const region::managed::pointer_issuer& issuer,
                                         int i, char c, bool b) {
            return json::array{ issuer.make_pointer(i, c, b) };
        }

        static ManagedFnField from_manifest(memory::managed_request_fn<decltype(make_widget)> req) {
            return ManagedFnField{ req.value };
        }
    };

    // claim_managed_emplace ------------------------------------------------
    struct EmplaceField
    {
        int& value;

        static json::array make_manifest(const region::managed::pointer_issuer& issuer, int init) {
            return json::array{ issuer.make_pointer(init) };
        }

        static EmplaceField from_manifest(memory::managed_request_emplace<int, int> req) {
            return EmplaceField{ req.value };
        }
    };

    // claim_value (pure JSON values, no memory backing) --------------------
    struct PlainValues
    {
        int n;
        std::string label;
        bool on;

        static json::array make_manifest(int n, std::string label, bool on) {
            return json::array{ json::value(n), json::value(std::move(label)), json::value(on) };
        }

        static PlainValues from_manifest(int n, std::string label, bool on) {
            return PlainValues{ n, std::move(label), on };
        }
    };

    // claim_request for a view type: request<std::span<float>> ------------
    // Exercises the manifest-aware claim_request branch with a non-scalar
    // access_type (the span aliases the package bytes).
    struct SpanRequestField
    {
        std::span<float> values;

        static json::array make_manifest(const memory::issuer& issuer, size_t n) {
            return json::array{ issuer.make_manifest(
                make_mapping_descriptor<float>(std::vector<size_t>{n})) };
        }

        static SpanRequestField from_manifest(memory::request<std::span<float>> req) {
            return SpanRequestField{ req.value };
        }
    };

    // Recursive: a manifest-aware type whose from_manifest requests another
    // manifest-aware type. Exercises the mapper's recursive resolution — the
    // outer converter calls ctx.from_manifest<RequestField>(...), which itself
    // re-enters the manifest-aware mapper to resolve its memory-backed input.
    struct NestedField
    {
        RequestField inner;
        int scale;

        static json::array make_manifest(const memory::issuer& issuer, bool flag, int scale) {
            return json::array{ RequestField::make_manifest(issuer, flag), scale };
        }

        static NestedField from_manifest(RequestField inner, int scale) {
            return NestedField{ inner, scale };
        }
    };

    // Multiple memory-backed elements + a plain value in one manifest ------
    struct MultiBranch
    {
        int& a;
        int& b;
        bool flag;

        static json::array make_manifest(const memory::issuer& ia,
                                         const memory::issuer& ib, bool flag) {
            return json::array{
                ia.make_manifest(make_mapping_descriptor<int>()),
                ib.make_manifest(make_mapping_descriptor<int>()),
                flag
            };
        }

        static MultiBranch from_manifest(memory::request<int&> ra, memory::request<int&> rb, bool flag) {
            return MultiBranch{ ra.value, rb.value, flag };
        }
    };

} // namespace sardine_test
