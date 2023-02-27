#include <sardine/type/json.hpp>

#include <pybind11/pybind11.h>

#include <iterator>

namespace py = pybind11;

namespace sa = sardine;

sa::shm_json as_json(py::handle obj, sa::shm_allocator allocator);

sa::shm_json as_json_list(py::list list, sa::shm_allocator allocator)
{
    sa::shm_json json(jsoncons::json_array_arg, jsoncons::semantic_tag::none, allocator);
    for (auto item : list)
        json.push_back(as_json(item, allocator));

    return json;
}

sa::shm_json as_json_dict(py::dict dict, sa::shm_allocator allocator)
{
    sa::shm_json json(jsoncons::json_object_arg, jsoncons::semantic_tag::none, allocator);
    for (auto item : dict)
        json.insert_or_assign(item.first.cast<std::string>(), as_json(item.second, allocator));

    return json;
}


sa::shm_json as_json(py::handle obj, sa::shm_allocator allocator)
{
    if      (py::isinstance<py::str>(obj))
        return sa::shm_json(obj.cast<std::string>(), allocator);
    else if (py::isinstance<py::int_>(obj))
        return sa::shm_json(obj.cast<int>(), allocator);
    else if (py::isinstance<py::float_>(obj))
        return sa::shm_json(obj.cast<double>(), allocator);
    else if (py::isinstance<py::bool_>(obj))
        return sa::shm_json(obj.cast<bool>(), allocator);
    else if (py::isinstance<py::dict>(obj))
        return as_json_dict(obj.cast<py::dict>(), allocator);
    else if (py::isinstance<py::list>(obj))
        return as_json_list(obj.cast<py::list>(), allocator);
    else
        throw std::runtime_error("Unknown type");
}

py::object as_pyobject(sa::shm_json& json, sa::shm_allocator allocator)
{
    if (json.is_string())
        return py::cast(json.as_string());
    else if (json.is_number())
        return py::cast(json.as_double());
    else if (json.is_bool())
        return py::cast(json.as_bool());
    else if (json.is_null())
        return py::none();
    else if (json.is_array() or json.is_object())
        return py::cast(sardine::json_handle{&json, allocator});
    else
        throw std::runtime_error("Unknown type");
}

void register_json_shm(py::module& m)
{
    py::class_<sardine::json_handle>(m, "json_shm")
        .def("__getitem__", [](const sardine::json_handle& j, const std::string& key) -> py::object {
            auto& obj = j.json->at(key);
            return as_pyobject(obj, j.alloc);
        })
        .def("__getitem__", [](const sardine::json_handle& j, const std::size_t& index) -> py::object {
            auto& obj = j.json->at(index);
            return as_pyobject(obj, j.alloc);
        })
        .def("__setitem__", [](sardine::json_handle& j, const std::string& key, const sardine::json_handle& value) {
            j.json->insert_or_assign(key, *value.json);
        })
        .def("__setitem__", [](sardine::json_handle& j, const std::string& key, py::object value) {
            auto json = as_json(value, j.alloc);
            j.json->insert_or_assign(key, json);
        })
        .def("__setitem__", [](sardine::json_handle& j, const std::size_t& index, const sardine::json_handle& value) {
            j.json->at(index) = *value.json;
        })
        .def("__setitem__", [](sardine::json_handle& j, const std::size_t& index, py::object value) {
            auto json = as_json(value, j.alloc);
            j.json->at(index) = json;
        })
        .def("__delitem__", [](sardine::json_handle& j, const std::string& key) {
            j.json->erase(key);
        })
        .def("__delitem__", [](sardine::json_handle& j, const std::size_t& index) {
            auto it = j.json->array_range().begin();
            std::advance(it, index);
            // auto it = j.json->find(index);
            j.json->erase(it);
        })
        .def("append", [](sardine::json_handle& j, const sardine::json_handle& value) {
            j.json->push_back(*value.json);
        })
        .def("append", [](sardine::json_handle& j, py::object value) {
            auto json = as_json(value, j.alloc);
            j.json->push_back(json);
        })
        .def("__len__", [](const sardine::json_handle& j) {
            return j.json->size();
        })
        .def("__repr__", [](const sardine::json_handle& j) {
            return fmt::format("json_shm({})", *j.json);
        });
        // .def_readwrite("json", &sardine::json_handle::json)
        // .def_readwrite("alloc", &sardine::json_handle::alloc);

}