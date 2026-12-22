#include <WordPlay/WordFile.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>

namespace WordPlay {

    namespace {

        bool isDigit(const char c) {
            return std::isdigit(static_cast<unsigned char>(c)) != 0;
        }

    }

    std::string trim(const std::string_view text) {
        constexpr std::string_view whitespace = " \t\r\n";
        const Size begin = text.find_first_not_of(whitespace);
        if (begin == std::string_view::npos) {
            return {};
        }
        const Size end = text.find_last_not_of(whitespace);
        return std::string(text.substr(begin, end - begin + 1));
    }

    std::optional<WordEntry> parseWordLine(const std::string_view line) {
        const Size separator = line.find('=');
        if (separator == std::string_view::npos) {
            return std::nullopt;
        }
        WordEntry entry{trim(line.substr(0, separator)), trim(line.substr(separator + 1))};
        if (entry.spanish.empty() || entry.english.empty()) {
            return std::nullopt;
        }
        return entry;
    }

    WordFile parseWordFile(std::istream& stream, std::string name) {
        WordFile file;
        file.name = std::move(name);

        std::string line;
        bool firstLine = true;
        while (std::getline(stream, line)) {
            if (firstLine) {
                firstLine = false;
                if (line.starts_with("\xEF\xBB\xBF")) {
                    line.erase(0, 3); // UTF-8 byte order mark
                }
            }
            const std::string trimmed = trim(line);
            if (trimmed.empty() || trimmed.front() == '#') {
                continue;
            }
            if (std::optional<WordEntry> entry = parseWordLine(trimmed)) {
                file.entries.push_back(std::move(*entry));
            }
            else {
                ++file.skippedLines;
            }
        }
        return file;
    }

    std::optional<WordFile> loadWordFile(const fs::path& path) {
        std::ifstream stream(path);
        if (!stream) {
            return std::nullopt;
        }
        return parseWordFile(stream, path.stem().string());
    }

    bool saveWordFile(const fs::path& path, const std::vector<WordEntry>& entries) {
        std::ofstream stream(path, std::ios::trunc);
        if (!stream) {
            return false;
        }
        for (const WordEntry& entry: entries) {
            stream << entry.spanish << " = " << entry.english << '\n';
        }
        return static_cast<bool>(stream);
    }

    std::vector<fs::path> findWordFiles(const fs::path& folder) {
        std::vector<fs::path> files;
        std::error_code ec;
        for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
            if (it->is_regular_file(ec) && it->path().extension() == ".txt") {
                files.push_back(it->path());
            }
        }
        std::ranges::sort(files, [](const fs::path& a, const fs::path& b) {
            return naturalLess(a.filename().string(), b.filename().string());
        });
        return files;
    }

    bool naturalLess(const std::string& a, const std::string& b) {
        Size i = 0;
        Size j = 0;
        while (i < a.size() && j < b.size()) {
            if (isDigit(a[i]) && isDigit(b[j])) {
                Size iEnd = i;
                Size jEnd = j;
                while (iEnd < a.size() && isDigit(a[iEnd])) ++iEnd;
                while (jEnd < b.size() && isDigit(b[jEnd])) ++jEnd;
                // Skip leading zeros but keep at least one digit
                while (i + 1 < iEnd && a[i] == '0') ++i;
                while (j + 1 < jEnd && b[j] == '0') ++j;
                const Size lenA = iEnd - i;
                const Size lenB = jEnd - j;
                if (lenA != lenB) {
                    return lenA < lenB;
                }
                if (const int cmp = a.compare(i, lenA, b, j, lenB); cmp != 0) {
                    return cmp < 0;
                }
                i = iEnd;
                j = jEnd;
            }
            else {
                const int ca = std::tolower(static_cast<unsigned char>(a[i]));
                const int cb = std::tolower(static_cast<unsigned char>(b[j]));
                if (ca != cb) {
                    return ca < cb;
                }
                ++i;
                ++j;
            }
        }
        return (a.size() - i) < (b.size() - j);
    }

}
