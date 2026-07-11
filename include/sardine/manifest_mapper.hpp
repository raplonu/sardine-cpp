// #pragma once

// namespace sardine
// {

// namespace spe
// {

//     template<typename T>
//     struct default_manifest_mapper
//     {
//         using result_type = result< access_type_of<T> >;

//         template<cpts::context Ctx>
//         static auto from_manifest(Ctx& ctx, const json::value& manifest) -> result_type
//         {
//             auto [value, pkg] = EMU_UNWRAP(claim_from_manifest<T>(manifest, ctx));
//             ctx.keep_alive(std::move(pkg));
//             return value;
//         }
//     };

// } // namespace spe

// } // namespace sardine