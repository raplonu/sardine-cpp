#include <sardine/semaphore.hpp>
#include <sardine/python/managed_helper.hpp>
#include <sardine/python/url_helper.hpp>

#include <pybind11/pybind11.h>

namespace py = pybind11;

namespace sa = sardine;

void register_shm_semaphore(py::module m)
{
    py::class_<sa::semaphore_t> semaphore(m, "Semaphore");

    semaphore
        .def("release", [](sa::semaphore_t& sem, std::size_t count){
            for (std::size_t i = 0; i < count; ++i)
                sem.post();
        }, py::arg("count") = 1)
        .def("acquire", [](sa::semaphore_t& sem, bool blocking) -> bool {
            if (blocking) {
                sem.wait();
                return true;
            }
            else
                return sem.try_wait();
        }, py::arg("blocking") = true);

    auto initializer = [](sa::create_proxy proxy, std::size_t count) -> decltype(auto) {
        return proxy.create<sa::semaphore_t>(count);
    };

    sa::register_managed(semaphore, py::return_value_policy::reference, initializer);
    sa::register_url(semaphore);
}
