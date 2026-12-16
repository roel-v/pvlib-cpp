#include "json.hpp"
#include <charconv>
#include <cmath>
namespace pvlib::iotools::records {
namespace {
struct Parser {
    std::string_view text;
    size_t pos = 0;
    [[noreturn]] void error() const {
        throw std::invalid_argument("Invalid JSON at " + std::to_string(pos));
    }
    char next() {
        if (pos >= text.size())
            error();
        return text[pos++];
    }
    bool eat(char c) {
        while (pos < text.size() && std::string_view(" \r\n\t").find(text[pos]) != text.npos)
            ++pos;
        if (pos >= text.size() || text[pos] != c)
            return false;
        ++pos;
        return true;
    }
    unsigned hex() {
        unsigned x = 0;
        for (int i = 0; i < 4; ++i) {
            char c = next();
            x *= 16;
            if (c >= '0' && c <= '9')
                x += c - '0';
            else if (c >= 'a' && c <= 'f')
                x += c - 'a' + 10;
            else if (c >= 'A' && c <= 'F')
                x += c - 'A' + 10;
            else
                error();
        }
        return x;
    }
    std::string string() {
        if (!eat('"'))
            error();
        std::string s;
        for (;;) {
            char c = next();
            if (c == '"')
                return s;
            if (static_cast<unsigned char>(c) < 32)
                error();
            if (c != '\\') {
                s += c;
                continue;
            }
            char code = next();
            if (code == 'u') {
                unsigned x = hex();
                if (x >= 0xd800 && x < 0xdc00) {
                    if (next() != '\\' || next() != 'u')
                        error();
                    unsigned y = hex();
                    if (y < 0xdc00 || y > 0xdfff)
                        error();
                    x = 0x10000 + ((x - 0xd800) << 10) + (y - 0xdc00);
                } else if (x >= 0xdc00 && x <= 0xdfff)
                    error();
                if (x < 128)
                    s += char(x);
                else {
                    int shift = x < 2048 ? 6 : x < 65536 ? 12 : 18;
                    s += char((shift == 6 ? 192 : shift == 12 ? 224 : 240) | (x >> shift));
                    while (shift) {
                        shift -= 6;
                        s += char(128 | ((x >> shift) & 63));
                    }
                }
            } else {
                auto i = std::string_view("\"\\/bfnrt").find(code);
                if (i == text.npos)
                    error();
                s += "\"\\/\b\f\n\r\t"[i];
            }
        }
    }
    bool digit() const { return pos < text.size() && text[pos] >= '0' && text[pos] <= '9'; }
    void digits() {
        if (!digit())
            error();
        while (digit())
            ++pos;
    }
    Json parse(int depth = 0) {
        if (depth > 128)
            error();
        Json out;
        bool object = eat('{');
        if (object || eat('[')) {
            char end = object ? '}' : ']';
            if (!eat(end)) {
                do {
                    if (object) {
                        out.keys.push_back(string());
                        if (!eat(':'))
                            error();
                    }
                    out.items.push_back(parse(depth + 1));
                } while (eat(','));
                if (!eat(end))
                    error();
            }
        } else if (pos >= text.size())
            error();
        else if (text[pos] == '"')
            out.value = string();
        else if (text.substr(pos, 4) == "null")
            pos += 4;
        else if (text.substr(pos, 4) == "true") {
            pos += 4;
            out.value = 1LL;
        } else if (text.substr(pos, 5) == "false") {
            pos += 5;
            out.value = 0LL;
        } else {
            auto start = pos;
            if (text[pos] == '-')
                ++pos;
            if (digit() && text[pos] == '0')
                ++pos;
            else
                digits();
            if (pos < text.size() && text[pos] == '.') {
                ++pos;
                digits();
            }
            if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
                ++pos;
                if (pos < text.size() && (text[pos] == '+' || text[pos] == '-'))
                    ++pos;
                digits();
            }
            out.value = scalar(std::string(text.substr(start, pos - start)));
            if (std::holds_alternative<std::string>(out.value))
                error();
        }
        return out;
    }
};
} // namespace
Json parse_json(std::string_view text) {
    Parser p{text};
    auto value = p.parse();
    if (text.find_first_not_of(" \n\r\t", p.pos) != text.npos)
        p.error();
    return value;
}
} // namespace pvlib::iotools::records
