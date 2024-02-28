#include <sardine/ring.hpp>

#include <sardine/buffer.hpp>

namespace sardine::ring
{

    index::index(box<std::size_t> global_index, std::size_t buffer_nb, next_policy policy)
        : global_index(std::move(global_index))
        , local_index(global_index.value)
        , buffer_nb(buffer_nb)
        , policy(policy)
    {}

    result<intdex> open(sardine::url url, std::size_t buffer_nb, next_policy policy) {
        auto global_index = box<std::size_t>::open(url);
        if (not global_index)
            return unexpected(global_index.error());

        return index(*global_index, buffer_nb, policy);
    }


    void incr_local() {
        local_index = (local_index + 1) % buffer_nb;
    }

    void decr_local() {
        local_index = (local_index == 0 ? buffer_nb : local_index) - 1;
    }

    bool index::has_next() {
        global_index.recv();
        return global_index.value != local_index;
    }

    void index::send() {
        save_index = global_index.value;
        global_index.value = local_index;
        global_index.send();

        increment_local();
    }

    void index::recv() {
        // Always recv just in case.
        save_index = global_index.value;
        global_index.recv();
        if (policy == next_policy::next) {
            increment_local();
        } else { // policy == next_policy::last
            local_index = global_index.value;
        }

    }

    void index::revert_send() {
        global_index.value = save_index;
        global_index.send();

        //TODO: check correctness
        decr_local();
    }

    void index::revert_recv() {
        if (policy == next_policy::next) {
            decr_local();
        } else { // policy == next_policy::last
            local_index = save_index;
        }
    }

} // namespace sardine::ring
