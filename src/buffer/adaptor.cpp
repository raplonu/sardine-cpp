#include <sardine/buffer/adaptor.hpp>

#include <sardine/buffer.hpp>

namespace sardine::buffer
{

    index::index(map_t parameter, usage u)
        : global_index(sardine::box<std::size_t>::open(parameter.at("index")).value())
        , local_index(global_index.value)
        , buffer_nb(parameter.at<std::size_t>("nb"))
        , size  (parameter.opt<std::size_t>("size").value_or(1))
        , offset(parameter.opt<std::size_t>("offset").value_or(size))
        , policy(parameter.opt<next_policy>("policy").value_or(next_policy::last))
        , save_index()
    {
        // move the index to the first next element
        if (u == usage::producer)
            local_index = (local_index + 1) % buffer_nb;
    }

    bool index::has_next() {
        global_index.recv();
        return global_index.value != local_index;
    }

    void index::send() {
        save_index = global_index.value;
        global_index.value = local_index;
        global_index.send();

        local_index = (local_index + 1) % buffer_nb;
    }

    void index::recv() {
        // Always recv just in case.
        save_index = global_index.value;
        global_index.recv();
        if (policy == next_policy::next) {
            local_index = (local_index + 1) % buffer_nb;
        } else { // policy == next_policy::last
            local_index = global_index.value;
        }

    }

    void index::revert_send() {
        global_index.value = save_index;
        global_index.send();

        local_index = (local_index == 0 ? buffer_nb : local_index) - 1;
    }

    void index::revert_recv() {
        if (policy == next_policy::next) {
            local_index = (local_index == 0 ? buffer_nb : local_index) - 1;
        } else { // policy == next_policy::last
            local_index = save_index;
        }
    }

} // namespace sardine::buffer
