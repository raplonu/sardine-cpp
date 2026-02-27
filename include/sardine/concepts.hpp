#pragma once

#include <emu/concepts.hpp>
#include <emu/span.hpp>
#include <emu/mdspan.hpp>
#include <emu/cstring_view.hpp>

namespace sardine::cpts
{

    template<typename T>
    concept view = emu::cpts::span<T>;

    template<typename T>
    concept mdview = emu::cpts::mdspan<T>;

    template<typename T>
    concept all_view = emu::ref<T> or std::is_pointer_v<T> or view<T> or mdview<T> or emu::cpts::any_string_view<T>;

    // template<typename T>
    // concept closable_lead_dim = requires(const T& t) {
    //     { t.close_lead_dim() };
    // };

} // namespace sardine::cpts
