#include <sardine/context.hpp>
#include <sardine/sequenced.hpp>

#include <emu/pybind11.hpp>

namespace py = pybind11;

namespace sardine
{


    void register_context(py::module_ m) {

        py::class_<sardine::context>(m, "Context")
            .def(py::init<>())
        ;

        auto sequenced = m.def_submodule("sequenced", "sequenced submodule");

        py::class_<sardine::sequenced::context, sardine::context>(sequenced, "Context")
            .def(py::init<>())
        ;
    }

} // namespace sardine
