#pragma once

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace TestSupport
{
    // Unique directory under std::filesystem::temp_directory_path() (TMPDIR),
    // removed with its contents when the object goes out of scope.
    class TemporaryDirectory
    {
        public:
            explicit TemporaryDirectory(std::string_view prefix)
            {
                const auto base = std::filesystem::temp_directory_path();
                const auto pattern = (base / (std::string(prefix) + "XXXXXX")).string();
                std::vector<char> buffer(pattern.begin(), pattern.end());
                buffer.push_back('\0');
                if (!mkdtemp(buffer.data()))
                    throw std::runtime_error("test setup: cannot create a temporary directory in '"
                                             + base.string() + "': " + std::strerror(errno));
                directory = buffer.data();
            }
            ~TemporaryDirectory()
            {
                std::error_code ignored;
                std::filesystem::remove_all(directory, ignored);
            }
            TemporaryDirectory(const TemporaryDirectory&) = delete;
            TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

            const std::filesystem::path& path() const { return directory; }

        private:
            std::filesystem::path directory;
    };

    // Writes a setup file and reports any open, write or close failure with its path.
    inline void writeFile(const std::filesystem::path& file, std::string_view text)
    {
        std::ofstream output(file, std::ios::binary);
        if (!output)
            throw std::runtime_error("test setup: cannot open '" + file.string() + "' for writing");
        output.write(text.data(), static_cast<std::streamsize>(text.size()));
        output.close();
        if (!output)
            throw std::runtime_error("test setup: cannot write '" + file.string() + "'");
    }
}
