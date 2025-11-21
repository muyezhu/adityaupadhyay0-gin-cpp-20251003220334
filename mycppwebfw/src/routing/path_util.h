#pragma once
#include <string>
#include <string_view>

namespace mycppwebfw::routing::detail {

inline std::string normalize_join(std::string_view a, std::string_view b) {
    auto trim_trailing = [](std::string_view s) {
        while (s.size() > 1 && s.back() == '/') s.remove_suffix(1);
        return s;
    };
    auto trim_leading = [](std::string_view s) {
        while (!s.empty() && s.front() == '/') s.remove_prefix(1);
        return s;
    };

    a = trim_trailing(a);
    b = trim_leading(b);

    std::string out;
    if (a.empty()) {
        out.push_back('/');
    } else {
        out.assign(a.begin(), a.end());
        if (out.back() != '/') out.push_back('/');
    }
    out.append(b.begin(), b.end());

    // Collapse accidental double slashes (belt-and-suspenders).
    std::string collapsed;
    collapsed.reserve(out.size());
    bool prev = false;
    for (char c : out) {
        if (c == '/') {
            if (!prev) collapsed.push_back(c);
            prev = true;
        } else {
            collapsed.push_back(c);
            prev = false;
        }
    }
    return collapsed;
}

} // namespace mycppwebfw::routing::detail
