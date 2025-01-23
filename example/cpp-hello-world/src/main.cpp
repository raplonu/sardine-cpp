#include <sardine/sardine.hpp>

#include <iostream>

namespace sa = sardine;
namespace sas = sardine::sync;

int main() {

    std::cout << "Hello, World!" << std::endl;

    std::cout << "Creating a spin lock ..." << std::endl;

    sas::lock_state& state = sa::cache::request<sas::lock_state>(sas::LockState::Locked);

    sa::sync::SpinLock lock(&state, /* sleep = */ true);

    auto url = sa::url_of_or_throw(lock);

    std::cout << "The url of the lock state is: " << url << std::endl;

    std::cout << "locking the lock, please unlock me!" << std::endl;

    lock.lock();

}
