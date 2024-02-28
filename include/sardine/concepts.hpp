#pragma once

#include <sardine/fwd.hpp>

#include <emu/concepts.hpp>

namespace sardine::cpts
{

    template<typename T>
    concept url = std::same_as<T, sardine::url>
               or std::same_as<T, sardine::url_view>;

    template<typename T>
    concept url_params = std::same_as<T, sardine::urls::params_ref>
                      or std::same_as<T, sardine::urls::params_view>;

    template<typename T>
    concept url_aware = requires(const T t) {
        { t.url() } -> url;
    };

    template<typename T>
    concept view = emu::cpts::span<T>
                or emu::cpts::mdspan<T>
                or emu::cuda::cpts::span<T>
                or emu::cuda::cpts::mdspan<T>;

    template<typename T>
    concept mdview = emu::cpts::mdspan<T>
                  or emu::cuda::cpts::mdspan<T>;

} // namespace sardine::cpts
