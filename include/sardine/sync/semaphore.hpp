#pragma once

#include <boost/interprocess/sync/named_semaphore.hpp>
#include <boost/interprocess/sync/interprocess_semaphore.hpp>

namespace sardine::sync
{

    struct Semaphorable : te::poly<Semaphorable, te::sbo_storage<16>> {

        using te::poly<Semaphorable>::poly;

        void notify() const {
            te::call([](auto const &self) { self.post(); }, *this);
        }

        void wait() const {
            te::call([](auto const &self) { self.wait(); }, *this);
        }

        bool try_wait() const {
            return te::call([](auto const &self) { return self.try_wait(); }, *this);
        }
    };



} // namespace sardine::sync
