#include <sardine/sardine.h>
#include <sardine/registry.hpp>
#include <sardine/module.hpp>

#include <source_location>

namespace cuda
{

    struct Context
    {

        void log(std::string message, const std::source_location location =
                                      std::source_location::current())
        {
            fmt::print("file: {}({}:{}) `{}`: {}\n",
                       location.file_name(),
                       location.line(),
                       location.column(),
                       location.function_name(),
                       message);
        }
    };

} // namespace cuda

struct Centroider
{
    int nvalid;

    marlin::Value<float> scale;
    marlin::Value<float> offset;

    Centroider(cuda::Context ctx, int nvalid) : nvalid(nvalid)
    {
        ctx.log("toto");
    }

    ~Centroider() = default;

    void process(cuda::Context ctx, const float* input, float* output, const float* aux)
    {
        ctx.log(fmt::format("toto: {}\n", scale));
    }
    void process(cuda::Context ctx, const float* input, float* output)
    {
        ctx.log(fmt::format("toto: {}\n", scale));
    }
    // or
    void process(cuda::Context ctx, const float* input, float* output, std::optional<const float*> aux)
    {
        ctx.log(fmt::format("toto: {}\n", scale));
    }
};

// void add(Context ctx, std::span<const int> input, std::span<int> output)
// {
//     // copy input into output
// }

// void add2(Context ctx, std::span<const int> input, std::span<int> output)
// {
//     // copy input into output
// }

namespace sa = sardine;

SARDINE_REGISTER(m)
{
    // m.def("add", &add);

    // Register function only for ipc interface.
    m.ipc_only([](ipc::Module &m)
               {
                    (void)m;
                //    m.def("add2", &add2);
               });

    // Register class for both ipc and python.
    marlin::Class<Centroider>(m, "Centroider")
        // .def(sa::init<int>())
        .def("process", &Centroider::process)
        .def_factory("process", [](cuda::Context ctx, Map &map) {
            if (map.contains("aux"))
                return [ // create a persistent state for the task.
                        i   = marlin::Input(map["input"], ctx)
                      , o   = marlin::Output(map["output"], ctx)
                      , aux = marlin::Input(map["aux"], ctx)
                ](Centroider &c, cuda::Context ctx) {
                    i.recv(ctx);
                    o.recv(ctx); // check if output point to the last version of the data.
                    aux.recv();
                    c.process(ctx, i.data(), o.data(), aux.data());
                    o.send(ctx);
                };
            else
                return [ // create a persistent state for the task.
                        i   = marlin::Input(map["input"], ctx)
                      , o   = marlin::Output(map["output"], ctx)
                ](Centroider &c, cuda::Context ctx) {
                    i.recv(ctx);
                    o.recv(ctx); // check if output point to the last version of the data.
                    c.process(ctx, i.data(), o.data());
                    o.send(ctx );
                };
        })
        .def_readwrite("nvalid", &Centroider::nvalid);
}

// MARLIN_REGISTER_CUDA(hello, ctx, parameter, fps, {
//     Arg{"tata", fps::type_t::i32, "a low value"},
//     Arg{"toto", fps::type_t::f32} = 4.2,
//     Arg{"titi", fps::type_t::i32, "the true bool"} = 0
// }) {

//     fmt::print("Trying to create Hello task!\n");

//     return Task{std::make_unique<Hello>(ctx, parameter, fps)};

// }