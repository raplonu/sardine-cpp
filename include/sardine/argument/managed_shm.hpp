#pragma once

#include <sardine/argument/base.hpp>

#include <sardine/ipc/managed_shm.hpp>

namespace sardine::argument::shm
{

    template<typename T>
    struct Argument : Interface<T>
    {
        Argument(T* ptr):ptr(ptr) {}

        T* ptr;

        void recv(T& t) override {
            t = *ptr;
        }

        void send(const T& t) override {
            *ptr = t;
        }

    };

    template <typename T>
    std::unique_ptr<Interface<T>> instance(const url &u, sardine::json)
    {
        auto& segment = ipc::ManagedSHMManager::instance().at(u.path());

        T* ptr = segment.find_or_construct<T>(u.fragment().c_str())();


        return std::make_unique<Argument<T>>(ptr);
    }

} // namespace sardine::argument::shm
