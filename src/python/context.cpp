#include <sardine/package/sequenced.hpp>

#include <emu/pybind11.hpp>

namespace py = pybind11;

namespace sardine
{


    void register_context(py::module_ m) {

        py::class_<sardine::sequenced>(m, "SequencedContext")
            .def(py::init<>())
        ;

    }

} // namespace sardine
