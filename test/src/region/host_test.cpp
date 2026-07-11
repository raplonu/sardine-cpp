#include <gtest/gtest.h>
#include <config.hpp>

#include <sardine/sardine.hpp>
#include <sardine/region/host.hpp>
#include <sardine/memory.hpp>
#include <sardine/utility.hpp>

#include <filesystem>

using namespace sardine;
namespace host = sardine::region::host;

namespace
{

    std::filesystem::path temp_file(std::string_view name) {
        return std::filesystem::temp_directory_path() / name;
    }

    // ---------------------------------------------------------------------
    // Direct open/create API
    // ---------------------------------------------------------------------

    TEST(HostShm, OpenOrCreateRoundTrip)
    {
        constexpr auto shm_name = "HostShm.OpenOrCreateRoundTrip";
        auto _ = sardine_test::shm_remover(shm_name);

        auto data = host::open_or_create_shm<int>(shm_name, 4);
        ASSERT_EQ(data.size(), 4u);

        data[0] = 42;
        data[3] = 7;

        // Reopening the same shm must alias the same memory.
        auto reopened = host::open_shm<int>(shm_name);
        EXPECT_EQ(reopened.data(), data.data());
        EXPECT_EQ(reopened[0], 42);
        EXPECT_EQ(reopened[3], 7);
    }

    TEST(HostFile, OpenOrCreateRoundTrip)
    {
        auto path = temp_file("HostFile.OpenOrCreateRoundTrip");
        auto _ = sardine_test::file_remover(path.c_str());

        auto data = host::open_or_create_file<int>(path, 4);
        ASSERT_EQ(data.size(), 4u);

        data[1] = 99;

        auto reopened = host::open_file<int>(path);
        EXPECT_EQ(reopened.data(), data.data());
        EXPECT_EQ(reopened[1], 99);
    }

    TEST(HostLocal, SameTagAliasesMemory)
    {
        auto tag = generate_uuid();

        auto a = host::open_or_create_local<int>(tag, 4);
        a[0] = 123;

        // Local memory is a process-wide singleton keyed by the uuid.
        auto b = host::open_or_create_local<int>(tag, 4);
        EXPECT_EQ(a.data(), b.data());
        EXPECT_EQ(b[0], 123);
    }

    TEST(HostLocal, DifferentTagsAreDistinct)
    {
        auto a = host::open_or_create_local<int>(generate_uuid(), 4);
        auto b = host::open_or_create_local<int>(generate_uuid(), 4);

        EXPECT_NE(a.data(), b.data());
    }

    // ---------------------------------------------------------------------
    // Issuers: manifest shape
    // ---------------------------------------------------------------------

    TEST(HostIssuer, SchemeIsHost)
    {
        EXPECT_EQ(host::shm_issuer{"x"}.scheme(), host::manifest_scheme);
        EXPECT_EQ(host::file_issuer{"x"}.scheme(), host::manifest_scheme);
        EXPECT_EQ(host::local_issuer{}.scheme(), host::manifest_scheme);
    }

    TEST(HostIssuer, ShmDataManifestUsesMaxSize)
    {
        auto size_of = [](const host::shm_issuer& issuer, size_t byte_size) {
            return issuer.make_data_manifest(byte_size).at(host::size_key).to_number<size_t>();
        };

        // When no explicit size is given, the entity byte size is used.
        EXPECT_EQ(size_of(host::shm_issuer{"x"}, 8), 8u);

        // An explicit size that is larger wins; a smaller one is clamped up to
        // the entity byte size so the region is always big enough.
        EXPECT_EQ(size_of(host::shm_issuer{"x", 128}, 8), 128u);
        EXPECT_EQ(size_of(host::shm_issuer{"x", 2}, 8), 8u);
    }

    TEST(HostIssuer, FullManifestHasSchemeDataMapping)
    {
        auto manifest = host::shm_issuer{"x"}.make_manifest(make_mapping_descriptor<int>());

        EXPECT_TRUE(manifest.contains(scheme_key));
        EXPECT_TRUE(manifest.contains(data_key));
        EXPECT_TRUE(manifest.contains(mapping_key));
        EXPECT_EQ(manifest.at(scheme_key).as_string(), host::manifest_scheme);
    }

    // ---------------------------------------------------------------------
    // Issuers: round-trip back to memory via claim_from_manifest
    // ---------------------------------------------------------------------

    TEST(HostIssuer, ShmScalarClaimRoundTrip)
    {
        auto ctx = sardine::context{};

        constexpr auto shm_name = "HostIssuer.ShmScalarClaimRoundTrip";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

        auto claim = ctx.from_manifest<memory::request<int&>>(manifest);
        ASSERT_TRUE(claim) << "claim failed: " << fmt::to_string(emu::pretty(claim.error()));

        int& value = claim.value().value;

        // The claimed reference must point at the underlying shm.
        auto shm = host::open_shm<int>(shm_name);
        EXPECT_EQ(&value, shm.data());

        value = 55;
        EXPECT_EQ(shm[0], 55);
    }

    TEST(HostIssuer, FileScalarClaimRoundTrip)
    {
        auto ctx = sardine::context{};

        auto path = temp_file("HostIssuer.FileScalarClaimRoundTrip");
        auto _ = sardine_test::file_remover(path.c_str());

        auto manifest = sardine::make_manifest<memory::request<int&>>(host::file_issuer{path});

        auto claim = ctx.from_manifest<memory::request<int&>>(manifest);
        ASSERT_TRUE(claim) << "claim failed: " << fmt::to_string(emu::pretty(claim.error()));

        int& value = claim.value().value;

        value = 88;

        auto file = host::open_file<int>(path);
        EXPECT_EQ(file.data(), &value);
        EXPECT_EQ(file[0], 88);
    }

    TEST(HostIssuer, LocalScalarClaimRoundTrip)
    {
        auto ctx = sardine::context{};

        auto tag = generate_uuid();

        auto manifest = sardine::make_manifest<memory::request<int&>>(host::local_issuer{tag});

        auto claim = ctx.from_manifest<memory::request<int&>>(manifest);
        ASSERT_TRUE(claim) << "claim failed: " << fmt::to_string(emu::pretty(claim.error()));

        int& value = claim.value().value;
        value = 64;

        // Resolving the manifest must reuse the singleton keyed by the tag.
        auto local = host::open_or_create_local<int>(tag, 1);
        EXPECT_EQ(local.data(), &value);
        EXPECT_EQ(local[0], 64);
    }

} // namespace
