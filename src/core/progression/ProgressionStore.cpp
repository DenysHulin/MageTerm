#include "ProgressionStore.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>

#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace Core
{
    namespace
    {
        constexpr std::size_t maxBytes = 256 * 1024;
        constexpr std::size_t maxEntries = 10000;

        // nullopt means missing, errors throw. Never follow a save-file symlink.
        std::optional<std::string> readFile(const std::filesystem::path& path)
        {
            std::error_code error;
            const auto status = std::filesystem::symlink_status(path, error);
            if (error == std::errc::no_such_file_or_directory)
                return std::nullopt;
            if (error)
                throw std::runtime_error("Cannot inspect save path: " + error.message());
            if (status.type() == std::filesystem::file_type::not_found)
                return std::nullopt;
            if (!std::filesystem::is_regular_file(status))
                throw std::runtime_error("Save path is not a readable regular file");
            const auto size = std::filesystem::file_size(path, error);
            if (error || size > maxBytes)
                throw std::runtime_error("Save file is unreadable or exceeds the size limit");
            std::ifstream input(path, std::ios::binary);
            if (!input)
                throw std::runtime_error("Cannot open save file");
            std::string text;
            char ch;
            while (input.get(ch))
            {
                if (text.size() >= maxBytes)
                    throw std::runtime_error("Save file exceeds the size limit");
                text += ch;
            }
            if (!input.eof())
                throw std::runtime_error("Cannot read save file");
            return text;
        }

        LoadProgression parse(const std::string& text, const SpellCatalog& catalog)
        {
            std::istringstream input(text);
            std::string marker;
            unsigned version = 0;
            if (!(input >> marker >> version) || marker != "MAGETERM_PROGRESS")
                return {StoreStatus::Invalid, {}, "Invalid save header"};
            if (version != 1)
                return {StoreStatus::UnsupportedVersion, {}, "Unsupported save version"};
            SpellDiscoveries result;
            const auto readEntries = [&](const char* section, bool recipes)
            {
                std::size_t count = 0;
                if (!(input >> marker >> count) || marker != section || count > maxEntries)
                    throw std::runtime_error("Invalid save section or entry count");
                for (std::size_t i = 0; i < count; ++i)
                {
                    input >> std::ws;
                    std::string id;
                    if (input.peek() != '"' || !(input >> std::quoted(id)))
                        throw std::runtime_error("Invalid or truncated saved identifier");
                    const bool added = recipes ? result.discoverRecipe(catalog, id) : result.discoverSpell(catalog, id);
                    if (!added)
                        throw std::runtime_error("Duplicate saved identifier");
                }
            };
            try
            {
                readEntries("SPELLS", false);
                readEntries("RECIPES", true);
                if (!(input >> marker) || marker != "END")
                    throw std::runtime_error("Missing save terminator");
                input >> std::ws;
                if (!input.eof())
                    throw std::runtime_error("Unexpected trailing save data");
            }
            catch (const std::invalid_argument& error)
            {
                return {StoreStatus::CatalogMismatch, {}, error.what()};
            }
            catch (const std::runtime_error& error)
            {
                return {StoreStatus::Invalid, {}, error.what()};
            }
            return {StoreStatus::Loaded, std::move(result), {}};
        }

        std::string serialize(const SpellDiscoveries& discoveries)
        {
            std::ostringstream output;
            output << "MAGETERM_PROGRESS 1\n";
            const auto writeEntries = [&](const char* name, const auto& entries)
            {
                std::vector<std::string> sorted(entries.begin(), entries.end());
                std::sort(sorted.begin(), sorted.end());
                output << name << ' ' << sorted.size() << '\n';
                for (const auto& id : sorted)
                    output << std::quoted(id) << '\n';
            };
            writeEntries("SPELLS", discoveries.spells());
            writeEntries("RECIPES", discoveries.recipes());
            output << "END\n";
            return output.str();
        }

#if defined(__unix__) || defined(__APPLE__)
        class FileLock
        {
            public:
                explicit FileLock(const std::filesystem::path& path)
                {
                    m_fd = open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
                    if (m_fd < 0)
                        throw std::runtime_error("Cannot open save lock");
                }
                ~FileLock() { close(m_fd); }
                bool acquire() { return flock(m_fd, LOCK_EX | LOCK_NB) == 0; }
                FileLock(const FileLock&) = delete;
                FileLock& operator=(const FileLock&) = delete;
            private:
                int m_fd;
        };

        void atomicWrite(const std::filesystem::path& destination, const std::string& text)
        {
            std::string pattern = destination.string() + ".tmp.XXXXXX";
            std::vector<char> name(pattern.begin(), pattern.end());
            name.push_back('\0');
            int fd = mkstemp(name.data());
            if (fd < 0)
                throw std::runtime_error("Cannot create temporary save file");
            try
            {
                std::size_t offset = 0;
                while (offset < text.size())
                {
                    const auto written = write(fd, text.data() + offset, text.size() - offset);
                    if (written < 0 && errno == EINTR)
                        continue;
                    if (written <= 0)
                        throw std::runtime_error("Cannot write temporary save file");
                    offset += std::size_t(written);
                }
                if (fsync(fd) != 0)
                    throw std::runtime_error("Cannot flush temporary save file");
                if (close(fd) != 0)
                {
                    fd = -1;
                    throw std::runtime_error("Cannot close temporary save file");
                }
                fd = -1;
                std::filesystem::rename(name.data(), destination);
                const int directory = open(destination.parent_path().c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
                if (directory >= 0)
                {
                    fsync(directory);
                    close(directory);
                }
            }
            catch (...)
            {
                if (fd >= 0)
                    close(fd);
                std::error_code ignored;
                std::filesystem::remove(name.data(), ignored);
                throw;
            }
        }
#endif
    }

    std::optional<std::filesystem::path> defaultProgressionPath()
    {
        if (const auto* data = std::getenv("XDG_DATA_HOME"); data && std::filesystem::path(data).is_absolute())
            return std::filesystem::path(data) / "mageterm" / "progression.save";
        if (const auto* home = std::getenv("HOME"); home && std::filesystem::path(home).is_absolute())
            return std::filesystem::path(home) / ".local/share/mageterm/progression.save";
        return std::nullopt;
    }

    ProgressionStore::ProgressionStore(std::filesystem::path path, const SpellCatalog& catalog)
        : m_path(std::move(path)), m_catalog(catalog) {}

    LoadProgression ProgressionStore::load()
    {
        m_writable = false;
        try
        {
            m_expected = readFile(m_path);
            if (!m_expected)
            {
                m_writable = true;
                return {StoreStatus::Missing, {}, {}};
            }
            auto result = parse(*m_expected, m_catalog);
            m_writable = result.status == StoreStatus::Loaded;
            return result;
        }
        catch (const std::exception& error)
        {
            return {StoreStatus::IoError, {}, error.what()};
        }
    }

    SaveProgression ProgressionStore::save(const SpellDiscoveries& discoveries)
    {
        if (!m_writable)
            return {StoreStatus::Protected, "Load a valid or missing save before writing"};
        const auto text = serialize(discoveries);
        if (text.size() > maxBytes || parse(text, m_catalog).status != StoreStatus::Loaded)
            return {StoreStatus::Invalid, "Progression cannot be represented by this catalog"};
        try
        {
            if (!m_path.parent_path().empty())
                std::filesystem::create_directories(m_path.parent_path());
#if defined(__unix__) || defined(__APPLE__)
            FileLock lock(m_path.string() + ".lock");
            if (!lock.acquire())
                return {StoreStatus::Busy, "Another save writer holds the lock"};
            if (readFile(m_path) != m_expected)
            {
                m_writable = false;
                return {StoreStatus::Conflict, "Save changed since loading; original preserved"};
            }
            atomicWrite(m_path, text);
            m_expected = text;
            return {StoreStatus::Saved, {}};
#else
            return {StoreStatus::IoError, "Atomic progression storage requires a POSIX platform"};
#endif
        }
        catch (const std::exception& error)
        {
            return {StoreStatus::IoError, error.what()};
        }
    }
}
