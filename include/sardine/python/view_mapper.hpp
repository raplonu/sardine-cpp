#pragma once

#include <sardine/utility.hpp>
#include <sardine/view_mapper/base.hpp>
#include <sardine/buffer/view_mapper_base.hpp>
#include <sardine/buffer/base.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/eval.h>

#include <span>

namespace sardine
{

    namespace py = pybind11;

    using py_array = py::array;
    // using ret_py_array = py::ndarray<py::numpy>;

namespace detail
{

        template<>
        struct as_span_of_bytes<py_array&> {
            static span_b as_span(py_array& value) {
                return std::span{reinterpret_cast<std::byte*>(value.mutable_data()), value.nbytes()};
            }
        };

        template<>
        struct as_span_of_bytes<const py_array&> {
            static span_cb as_span(const py_array& value) {
                return std::span{reinterpret_cast<const std::byte*>(value.data()), value.nbytes()};
            }
        };

} // namespace detail

    inline result<span_b> bytes_from_url( url_view u, py::type type, py::dtype dtype) {
        // for now, only handle cpu buffer.
        constexpr auto requested_dt = emu::dlpack::device_type_t::kDLCPU; //emu::location_type_of<T>::device_type;

        //here handle cases where opening url need to also know the type
        // but the result is still bytes.
        auto scheme = u.scheme();

        result<bytes_and_device> bytes_and_device;

        //TODO: implement custom function to parse json url into numpy array.
        // if ( scheme == region::embedded::url_scheme )
        //     bytes_and_device = region::embedded::bytes_from_url<T>( u, requested_dt );
        // else
            bytes_and_device = detail::bytes_from_url( u );

        // Once we have the bytes, convert then if necessary.
        return bytes_and_device.and_then(detail::byte_converter_for(requested_dt));
    }

namespace buffer::detail
{

    template <>
    struct adaptor_type < py_array > {
        using interface_type = py_array&;
    };

} // namespace buffer::detail


    // This is a fake array pointer that will be used to compute change of the shape
    // of the input array.
    // When the value is 0 or NULL, py::array will reallocate the memory. that make
    // offset invalid. That is why we are adding this offset at the creation
    // and subtracting it afterward.
    constexpr static size_t fake_ptr = 1;

    template<>
    struct view_mapper< py_array >
    {
        using view_type = py_array;
        using convert_type = py_array;
        using container_type = py_array;

    private:
        py_array fake_array;

    public:
        static result< view_mapper > create(const interface::mapping_descriptor& f, py::dtype dtype) {
            auto extents = f.extents();

            std::vector<size_t> shape(extents.begin(), extents.end());

            std::vector<int64_t> strides;
            if (f.is_strided()) {
                auto f_strides = f.strides();
                strides.resize(f_strides.size());
                std::ranges::copy(f_strides, strides.begin());
            }

            py_array fake_array(
                dtype,
                move(shape),
                move(strides),
                reinterpret_cast<void*>(fake_ptr),
                py::str() // dummy parent class to avoid making a copy and reading the fake_ptr.
            );
            return view_mapper(std::move(fake_array));
        }

        static view_mapper from_view(const py_array& array) {
            const auto rank = array.ndim();

            std::vector<size_t> shape(rank), strides(rank);
            std::copy_n(array.shape(), rank, shape.begin());
            std::copy_n(array.strides(), rank, strides.begin());

            py_array fake_array(
                array.dtype(),
                move(shape), move(strides),
                reinterpret_cast<void*>(fake_ptr),
                py::str() // dummy parent class to avoid making a copy and reading the fake_ptr
            );

            return view_mapper(std::move(fake_array));
        }

        view_mapper( py_array fake_array )
            : fake_array(std::move(fake_array))
        {}

        view_mapper(const view_mapper& other) = default;

        size_t size() const { return required_span_size(); }
        size_t offset() const { return reinterpret_cast<size_t>(fake_array.data()) - fake_ptr; }
        size_t lead_stride() const { return fake_array.strides(0); } // what about layout_f ?

        size_t required_span_size() const noexcept {
            size_t span_size = 1;
            for(unsigned r = 0; r < fake_array.ndim(); r++) {
                // Return early if any of the extents are zero
                if(fake_array.shape(r)==0) return 0;
                //! stride is probably in bytes.
                span_size = std::max(span_size, static_cast<size_t>(fake_array.shape(r) * fake_array.strides(r)));
            }
            return span_size;
        }

        view_mapper close_lead_dim() const {
            return submdspan_view_mapper(py::make_tuple(0));
        }

        py_array convert(span_b buffer) const {
            const auto rank = fake_array.ndim();

            //TODO consider to use a small_vector with SBO.
            std::vector<ssize_t> shape(rank), strides(rank);
            std::copy_n(fake_array.shape(), rank, shape.begin());
            std::copy_n(fake_array.strides(), rank, strides.begin());

            return py_array(
                fake_array.dtype(),
                move(shape), move(strides),
                reinterpret_cast<void*>(buffer.data() + offset()),
                py::str()
            );
        }

        // span_b to_bytes(MdSpan value) const {
        //     return std::as_writable_bytes(value);
        // }

        // void copy(const py_array& src, py_array& dst) const {
        //     //TODO: implement copy that works for mdspan (with strides support)
        //     py::dict scope;
        //     scope["src"] = src; scope["dst"] = dst;

        //     py::exec("dst[()] = src", scope);
        // }

        // void update_json(json::object& jo) const {

        //     jo[extent_key] = json::value_from(mapping.extents()); // or use fmt::format("[{}]", emu::extent(value, ","))

        //     if constexpr (not value.is_always_exhaustive())
        //         if (not value.is_exhaustive())
        //             jo[stride_key] = json::value_from(mapping.strides()); // or use fmt::format("[{}]", emu::stride(value, ","))
        // }

        void update_url(url& u) const {
            auto params = u.params();

            auto ndim = fake_array.ndim();
            const auto* extent_ptr = fake_array.shape();
            const auto* stride_ptr = fake_array.strides();

            params.set(item_size_key, std::to_string(fake_array.itemsize()));

            params.set(extent_key,
                fmt::format("[{}]",
                    fmt::join(extent_ptr, extent_ptr + ndim, ",")
            ));

            params.set(stride_key,
                fmt::format("[{}]",
                    fmt::join(stride_ptr, stride_ptr + ndim, ",")
            ));

            params.set(offset_key, std::to_string(offset()));
        }

    protected:
        view_mapper submdspan_view_mapper(py::handle args) const
        {
            py::dict scope;
            scope["mapping"] = fake_array;
            scope["slices"] = args;

            auto result = py::cast<py_array>(py::eval("mapping[slices]", scope));

            // We have to create a copy of the result shape, result.shape_ptr() is int64_t* and we need size_t*.
            // std::vector<size_t> new_shape(result.ndim());
            // std::copy_n(result.shape_ptr(), result.ndim(), new_shape.begin());

            // auto offset = (size_t)res.data();

            // fmt::print("offset = {}\n", offset / a.itemsize());

            // auto ptr = ((uint8_t*)a.data()) + offset;


            return view_mapper{result};

            // fake_array was created with a fake pointer of 1. We need to remove this value.
            // auto offset = reinterpret_cast<size_t>(result.data()) - fake_ptr;

            // Create a fake mdspan from offset and size. Use deduction guide.
            // emu::mdspan fake_mdspan(reinterpret_cast< std::byte* >(offset_), this->mapping_);

            // let mdspan do the computation to get the new submdspan.
            // auto sv = emu::submdspan(fake_mdspan, specs...);

            // using new_mapping_t = typename decltype(sv)::mapping_type;
            // using new_mdspan_t = emu::mdspan<element_type, typename new_mapping_t::extents_type, typename new_mapping_t::layout_type>;

            // return sardine::view_mapper<new_mdspan_t>{reinterpret_cast<size_t>(sv.data_handle()), sv.mapping()};
        }
    };

namespace buffer
{
    template <typename Derived>
    struct interface_base< py_array, Derived > : sardine::view_mapper< py_array >
    {
        using view_mapper_t = sardine::view_mapper< py_array >;

        // using element_type = typename V::element_type;

        interface_base(const view_mapper_t & a) : view_mapper_t(a) {}
        interface_base(const interface_base &) = default;

        view_mapper_t       & view_mapper()       { return *this; }
        view_mapper_t const & view_mapper() const { return *this; }

        auto close_lead_dim() const {
            return submdspan(py::make_tuple(0));
        }

        auto submdspan(py::handle args) const {
            return self().clone_with_new_view_mapper(this->submdspan_view_mapper(args));
        }

    private:
        const Derived &self() const { return *static_cast<const Derived *>(this); }
    };
} // namespace buffer


} // namespace sardine
