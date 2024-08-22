#pragma once

#include <sardine/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/view_mapper/base.hpp>
#include <sardine/view_mapper/cuda/device.hpp>

namespace sardine
{

    template<typename T>
    auto make_view_mapper(urls::params_view param) -> result< view_mapper<T> > {
        return make_mapping_descriptor(param).and_then(view_mapper<T>::create);
        // return make_mapping_descriptor(param).and_then([](auto md){
        //     return view_mapper<T>::create(md);
        // });
    }

    template<typename T>
    auto view_mapper_from_view(T && view) -> view_mapper< emu::decay<T> > {
        return view_mapper<emu::decay<T>>::from_view(EMU_FWD(view));
    }

    template<typename T>
    void update_url(url& u, const T& value) {
        view_mapper_from_view(value).update_url(u);
    }

} // namespace sardine
