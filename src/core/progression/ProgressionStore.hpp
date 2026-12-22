#pragma once

#include "../spells/SpellCollections.hpp"
#include <filesystem>

namespace Core
{
    enum class StoreStatus
    {
        Missing, Loaded, Saved, Invalid, UnsupportedVersion, CatalogMismatch,
        IoError, Protected, Conflict, Busy
    };

    struct LoadProgression
    {
        StoreStatus status;
        SpellDiscoveries discoveries;
        std::string message;
    };

    struct SaveProgression
    {
        StoreStatus status;
        std::string message;
    };

    [[nodiscard]] std::optional<std::filesystem::path> defaultProgressionPath();

    // Load before saving. Existing invalid/newer/unknown-catalog data is never
    // replaced. The catalog must outlive the store.
    class ProgressionStore
    {
        public:
            ProgressionStore(std::filesystem::path path, const SpellCatalog& catalog);
            [[nodiscard]] LoadProgression load();
            [[nodiscard]] SaveProgression save(const SpellDiscoveries& discoveries);
            [[nodiscard]] const auto& path() const { return m_path; }

        private:
            std::filesystem::path m_path;
            const SpellCatalog& m_catalog;
            std::optional<std::string> m_expected;
            bool m_writable = false;
    };
}
