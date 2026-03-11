#pragma once

#include <emu/cstring_view.hpp>

#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/interprocess/file_mapping.hpp>

namespace sardine_test
{
    using namespace boost::interprocess;

    struct shm_remover
    {
        emu::cstring_view shm_name;

        shm_remover(emu::cstring_view shm_name)
            :shm_name(shm_name)
        { shared_memory_object::remove(shm_name.c_str()); }

        ~shm_remover()
        { shared_memory_object::remove(shm_name.c_str()); }
    };

    struct file_remover
    {
        emu::cstring_view shm_name;

        file_remover(emu::cstring_view shm_name)
            :shm_name(shm_name)
        { file_mapping::remove(shm_name.c_str()); }

        ~file_remover()
        { file_mapping::remove(shm_name.c_str()); }
    };

} // namespace sardine_test