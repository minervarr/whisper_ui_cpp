#include "core/output_paths.h"

#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace inference {

namespace {

struct PathParts {
    std::string dir;   // includes the trailing separator, empty for a bare name
    std::string stem;
    std::string ext;   // without the dot
};

PathParts split_path(const std::string & path)
{
    PathParts parts;
    const size_t slash = path.find_last_of("/\\");
    const size_t start = (slash == std::string::npos) ? 0 : slash + 1;
    parts.dir = (slash == std::string::npos) ? std::string() : path.substr(0, slash + 1);

    const std::string name = path.substr(start);
    const size_t dot = name.find_last_of('.');
    if (dot != std::string::npos && dot > 0) {
        parts.stem = name.substr(0, dot);
        parts.ext  = name.substr(dot + 1);
    } else {
        parts.stem = name;   // no extension (or a dotfile such as ".wav")
    }
    return parts;
}

// Minimal UTF-8 decoder: enough to fold accented Latin names. Invalid or
// truncated sequences become U+FFFD and act as word separators.
std::vector<uint32_t> decode_utf8(const std::string & s)
{
    std::vector<uint32_t> out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char) s[i];
        uint32_t cp = 0xFFFD;
        size_t len  = 1;
        if (c < 0x80) {
            cp = c;
        } else if ((c >> 5) == 0x06 && i + 1 < s.size()) {
            cp  = ((uint32_t)(c & 0x1F) << 6) | ((unsigned char) s[i + 1] & 0x3F);
            len = 2;
        } else if ((c >> 4) == 0x0E && i + 2 < s.size()) {
            cp  = ((uint32_t)(c & 0x0F) << 12) |
                  ((uint32_t)((unsigned char) s[i + 1] & 0x3F) << 6) |
                  ((unsigned char) s[i + 2] & 0x3F);
            len = 3;
        } else if ((c >> 3) == 0x1E && i + 3 < s.size()) {
            cp  = ((uint32_t)(c & 0x07) << 18) |
                  ((uint32_t)((unsigned char) s[i + 1] & 0x3F) << 12) |
                  ((uint32_t)((unsigned char) s[i + 2] & 0x3F) << 6) |
                  ((unsigned char) s[i + 3] & 0x3F);
            len = 4;
        }
        out.push_back(cp);
        i += len;
    }
    return out;
}

// Folds one code point to ASCII letters/digits. Empty means "separator".
std::string fold_codepoint(uint32_t cp)
{
    if (cp < 0x80) {
        const char c = (char) cp;
        if (std::isalnum((unsigned char) c)) return std::string(1, c);
        return std::string();
    }

    // Latin-1 Supplement.
    if (cp >= 0x00C0 && cp <= 0x00C5) return "A";
    if (cp >= 0x00E0 && cp <= 0x00E5) return "a";
    if (cp == 0x00C6) return "AE";
    if (cp == 0x00E6) return "ae";
    if (cp == 0x00C7) return "C";
    if (cp == 0x00E7) return "c";
    if (cp >= 0x00C8 && cp <= 0x00CB) return "E";
    if (cp >= 0x00E8 && cp <= 0x00EB) return "e";
    if (cp >= 0x00CC && cp <= 0x00CF) return "I";
    if (cp >= 0x00EC && cp <= 0x00EF) return "i";
    if (cp == 0x00D0 || cp == 0x00F0) return (cp == 0x00D0) ? "D" : "d";
    if (cp == 0x00D1) return "N";
    if (cp == 0x00F1) return "n";
    if (cp >= 0x00D2 && cp <= 0x00D6) return "O";
    if (cp >= 0x00F2 && cp <= 0x00F6) return "o";
    if (cp == 0x00D8) return "O";
    if (cp == 0x00F8) return "o";
    if (cp >= 0x00D9 && cp <= 0x00DC) return "U";
    if (cp >= 0x00F9 && cp <= 0x00FC) return "u";
    if (cp == 0x00DD) return "Y";
    if (cp == 0x00FD || cp == 0x00FF) return "y";
    if (cp == 0x00DE) return "TH";
    if (cp == 0x00FE) return "th";
    if (cp == 0x00DF) return "ss";
    if (cp == 0x00D7 || cp == 0x00F7) return std::string();   // ×, ÷

    // Latin Extended-A, mostly alternating upper/lower pairs.
    auto pair = [cp](uint32_t first, uint32_t last, char upper, char lower) -> std::string {
        if (cp < first || cp > last) return std::string();
        return std::string(1, ((cp - first) % 2 == 0) ? upper : lower);
    };
    std::string folded;
    if (!(folded = pair(0x0100, 0x0105, 'A', 'a')).empty()) return folded;
    if (!(folded = pair(0x0106, 0x010D, 'C', 'c')).empty()) return folded;
    if (!(folded = pair(0x010E, 0x0111, 'D', 'd')).empty()) return folded;
    if (!(folded = pair(0x0112, 0x011B, 'E', 'e')).empty()) return folded;
    if (!(folded = pair(0x011C, 0x0123, 'G', 'g')).empty()) return folded;
    if (!(folded = pair(0x0124, 0x0127, 'H', 'h')).empty()) return folded;
    if (!(folded = pair(0x0128, 0x0131, 'I', 'i')).empty()) return folded;
    if (cp == 0x0132) return "IJ";
    if (cp == 0x0133) return "ij";
    if (!(folded = pair(0x0134, 0x0135, 'J', 'j')).empty()) return folded;
    if (!(folded = pair(0x0136, 0x0138, 'K', 'k')).empty()) return folded;
    if (!(folded = pair(0x0139, 0x0142, 'L', 'l')).empty()) return folded;
    if (!(folded = pair(0x0143, 0x0148, 'N', 'n')).empty()) return folded;
    if (cp == 0x0149) return "n";
    if (!(folded = pair(0x014A, 0x014B, 'N', 'n')).empty()) return folded;
    if (!(folded = pair(0x014C, 0x0151, 'O', 'o')).empty()) return folded;
    if (cp == 0x0152) return "OE";
    if (cp == 0x0153) return "oe";
    if (!(folded = pair(0x0154, 0x0159, 'R', 'r')).empty()) return folded;
    if (!(folded = pair(0x015A, 0x0161, 'S', 's')).empty()) return folded;
    if (!(folded = pair(0x0162, 0x0167, 'T', 't')).empty()) return folded;
    if (!(folded = pair(0x0168, 0x0173, 'U', 'u')).empty()) return folded;
    if (!(folded = pair(0x0174, 0x0175, 'W', 'w')).empty()) return folded;
    if (!(folded = pair(0x0176, 0x0178, 'Y', 'y')).empty()) return folded;
    if (!(folded = pair(0x0179, 0x017E, 'Z', 'z')).empty()) return folded;
    if (cp == 0x017F) return "s";
    return std::string();
}

bool has_alpha(const std::string & word)
{
    for (unsigned char c : word)
        if (std::isalpha(c)) return true;
    return false;
}

bool all_upper(const std::string & word)
{
    bool any = false;
    for (unsigned char c : word) {
        if (std::islower(c)) return false;
        if (std::isalpha(c)) any = true;
    }
    return any;
}

void lowercase_all(std::string & word)
{
    for (char & c : word) {
        const unsigned char u = (unsigned char) c;
        if (std::isalpha(u)) c = (char) std::tolower(u);
    }
}

void uppercase_first_alpha(std::string & word)
{
    for (char & c : word) {
        const unsigned char u = (unsigned char) c;
        if (std::isalpha(u)) {
            c = (char) std::toupper(u);
            return;
        }
    }
}

void lowercase_first_alpha(std::string & word)
{
    for (char & c : word) {
        const unsigned char u = (unsigned char) c;
        if (std::isalpha(u)) {
            c = (char) std::tolower(u);
            return;
        }
    }
}

std::string camelize(const std::string & stem)
{
    std::vector<std::string> words;
    std::string current;
    for (uint32_t cp : decode_utf8(stem)) {
        // Apostrophes are dropped without breaking the word: "don't" -> "dont".
        if (cp == '\'' || cp == 0x2019 || cp == 0x02BC) continue;
        std::string folded = fold_codepoint(cp);
        if (folded.empty()) {
            if (!current.empty()) {
                words.push_back(current);
                current.clear();
            }
        } else {
            current += folded;
        }
    }
    if (!current.empty()) words.push_back(current);
    if (words.empty()) return "audio";

    for (size_t i = 0; i < words.size(); ++i) {
        std::string & w = words[i];
        if (all_upper(w)) {
            lowercase_all(w);
            if (i > 0) uppercase_first_alpha(w);
        } else if (i == 0) {
            lowercase_first_alpha(w);
        } else {
            uppercase_first_alpha(w);
        }
    }

    std::string out;
    for (const auto & w : words) out += w;
    return out.empty() ? "audio" : out;
}

std::string upper_extension(const std::string & ext)
{
    std::string out;
    out.reserve(ext.size());
    for (unsigned char c : ext) {
        if (std::isalnum(c)) out += (char) std::toupper(c);
    }
    return out;
}

std::string join_path(const std::string & dir, const std::string & name)
{
    if (dir.empty()) return name;
    if (dir.back() == '/' || dir.back() == '\\') return dir + name;
    // Keep the separator style of the original path: Windows inputs get a
    // backslash, POSIX inputs a slash.
    const char sep = (dir.find('\\') != std::string::npos &&
                      dir.find('/') == std::string::npos) ? '\\' : '/';
    return dir + sep + name;
}

} // namespace

std::string output_folder_name(const std::string & audio_path)
{
    const PathParts parts = split_path(audio_path);
    return camelize(parts.stem) + upper_extension(parts.ext);
}

std::string output_folder_path(const std::string & audio_path)
{
    const PathParts parts = split_path(audio_path);
    return parts.dir + output_folder_name(audio_path);
}

std::string output_file_path(const std::string & audio_path, const std::string & fmt)
{
    const std::string folder = output_folder_path(audio_path);
    const std::string name   = output_folder_name(audio_path) + "." + fmt;
    return join_path(folder, name);
}

} // namespace inference
