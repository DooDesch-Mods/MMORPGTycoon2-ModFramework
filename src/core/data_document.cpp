#include "data_document.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>

namespace mt2fw::data {
namespace {
constexpr int max_depth = 64;
bool space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

std::string unquote(const std::string& value) {
    if (value.size() < 2 || value.front() != '"' || value.back() != '"') return value;
    std::string result;
    for (size_t i = 1; i + 1 < value.size(); ++i) {
        if (value[i] == '\\' && i + 2 < value.size() && (value[i + 1] == '"' || value[i + 1] == '\\')) ++i;
        result += value[i];
    }
    return result;
}

std::string quote(const std::string& value) {
    std::string result = "\"";
    for (char c : value) {
        if (c == '"') result += '\\';
        result += c;
    }
    return result + '"';
}

std::string number(const Json& value) {
    if (value.is_number_integer()) return std::to_string(value.get<int64_t>());
    const double number = value.get<double>();
    if (!std::isfinite(number)) throw std::runtime_error("Game data numbers must be finite");
    char buffer[400];
    // Plain decimal digits: the game's reader does not promise exponents.
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), number, std::chars_format::fixed);
    if (result.ec != std::errc()) throw std::runtime_error("Game data number cannot be written");
    return {buffer, result.ptr};
}

Json typed(const std::string& raw) {
    if (raw == "true") return true;
    if (raw == "false") return false;
    if (raw.empty() || raw.front() == '"') return unquote(raw);
    const char* end = raw.data() + raw.size();
    int64_t integer = 0;
    if (auto result = std::from_chars(raw.data(), end, integer); result.ec == std::errc() && result.ptr == end) return integer;
    double real = 0;
    if (auto result = std::from_chars(raw.data(), end, real); result.ec == std::errc() && result.ptr == end && std::isfinite(real)) return real;
    return raw;
}

std::string encode(const Json& value, bool quoted) {
    std::string text;
    if (value.is_boolean()) text = value.get<bool>() ? "true" : "false";
    else if (value.is_number()) text = number(value);
    else if (value.is_string()) text = value.get<std::string>();
    else if (value.is_array() && !value.empty()) {
        for (const auto& part : value) {
            if (!part.is_number()) throw std::runtime_error("A game data list may hold numbers only");
            if (!text.empty()) text += ' ';
            text += number(part);
        }
    } else throw std::runtime_error("Game data values are numbers, booleans, strings or lists of numbers");
    if (text.find('\0') != std::string::npos) throw std::runtime_error("Game data values cannot contain NUL");
    if (quoted) return quote(text);
    if (text.empty() || text.find_first_of(";{}#\"\r\n") != std::string::npos)
        throw std::runtime_error("This game data value is written without quotes and cannot hold: " + text);
    return text;
}
}

Document::Document(std::string text) : text_(std::move(text)) {
    if (text_.find('\0') != std::string::npos) throw std::runtime_error("Not a text data file");
    parse();
}

void Document::parse() {
    size_t position = text_.starts_with("\xef\xbb\xbf") ? 3 : 0, body_end = 0;
    nodes_ = parse_list(position, body_end, 0);
}

size_t Document::skip_space(size_t position) const {
    while (position < text_.size()) {
        if (space(text_[position])) ++position;
        else if (text_[position] == '#') position = (std::min)(text_.find('\n', position), text_.size());
        else break;
    }
    return position;
}

std::vector<Document::Node> Document::parse_list(size_t& position, size_t& body_end, int depth) const {
    if (depth > max_depth) throw std::runtime_error("Game data file is nested too deeply");
    const auto string_end = [&](size_t at) {
        for (++at; at < text_.size() && text_[at] != '"'; ++at)
            if (text_[at] == '\\' && at + 1 < text_.size()) ++at;
        return (std::min)(at + 1, text_.size());
    };
    std::vector<Node> nodes;
    for (;;) {
        position = skip_space(position);
        if (position < text_.size() && text_[position] == ';') { ++position; continue; }
        if (position >= text_.size()) { body_end = position; return nodes; }
        if (text_[position] == '}') {
            // Some shipped files close one brace too many at the top level; the game accepts them.
            if (depth == 0) { ++position; continue; }
            body_end = position;
            return nodes;
        }
        Node node;
        node.begin = position;
        if (text_[position] == '"') position = string_end(position);
        else while (position < text_.size() && !space(text_[position]) && !std::strchr(";{}#\"", text_[position])) ++position;
        node.name = unquote(text_.substr(node.begin, position - node.begin));
        if (!node.name.empty() && node.name.back() == ':') node.name.pop_back();
        while (position < text_.size() && (text_[position] == ' ' || text_[position] == '\t')) ++position;
        node.value_begin = node.value_end = position;
        while (position < text_.size() && !std::strchr(";{}#\r\n", text_[position])) {
            if (text_[position] == '"') position = string_end(position);
            else ++position;
            if (!space(text_[position - 1])) node.value_end = position;
        }
        node.end = node.value_end;
        const auto next = skip_space(position);
        if (next < text_.size() && text_[next] == '{') {
            node.block = true;
            position = next + 1;
            node.children = parse_list(position, node.body_end, depth + 1);
            if (position < text_.size()) ++position;
            node.end = position;
        } else if (position < text_.size() && text_[position] == ';') node.end = ++position;
        nodes.push_back(std::move(node));
    }
}

std::vector<Document::Segment> Document::parse_selector(const std::string& selector) {
    std::vector<Segment> segments;
    size_t start = 0;
    while (start <= selector.size()) {
        size_t end = start;
        for (bool bracket = false; end < selector.size() && (bracket || selector[end] != '/'); ++end) {
            if (selector[end] == '[') bracket = true;
            else if (selector[end] == ']') bracket = false;
        }
        auto part = selector.substr(start, end - start);
        Segment segment;
        if (const auto open = part.find('['); open != std::string::npos) {
            if (!part.ends_with(']')) throw std::runtime_error("Selector bracket is not closed: " + selector);
            auto test = part.substr(open + 1, part.size() - open - 2);
            part.resize(open);
            if (const auto equal = test.find('='); equal != std::string::npos) {
                segment.key = test.substr(0, equal);
                segment.value = unquote(test.substr(equal + 1));
                if (segment.key.empty()) throw std::runtime_error("Selector needs a key before '=': " + selector);
            } else {
                const auto result = std::from_chars(test.data(), test.data() + test.size(), segment.index);
                if (result.ec != std::errc() || result.ptr != test.data() + test.size() || !segment.index)
                    throw std::runtime_error("Selector brackets take [key=value] or a number from 1: " + selector);
            }
        }
        if (part.empty()) throw std::runtime_error("Selector has an empty part: \"" + selector + "\"");
        segment.any_depth = part == "**";
        segment.name = part;
        segments.push_back(std::move(segment));
        start = end + 1;
    }
    if (segments.back().any_depth) throw std::runtime_error("Selector cannot end with **: " + selector);
    return segments;
}

void Document::match(const std::vector<Node>& nodes, const std::vector<Segment>& segments, size_t index, std::vector<const Node*>& found) const {
    const auto& segment = segments[index];
    if (segment.any_depth) {
        match(nodes, segments, index + 1, found);
        for (const auto& node : nodes) if (node.block) match(node.children, segments, index, found);
        return;
    }
    size_t position = 0;
    for (const auto& node : nodes) {
        if (segment.name != "*" && segment.name != node.name) continue;
        if (!segment.key.empty() && std::none_of(node.children.begin(), node.children.end(), [&](const Node& child) {
                return !child.block && child.name == segment.key && unquote(raw(child)) == segment.value; })) continue;
        ++position;
        if (segment.index && segment.index != position) continue;
        if (index + 1 == segments.size()) found.push_back(&node);
        else if (node.block) match(node.children, segments, index + 1, found);
    }
}

std::vector<const Document::Node*> Document::select(const std::string& selector) const {
    std::vector<const Node*> found;
    match(nodes_, parse_selector(selector), 0, found);
    std::sort(found.begin(), found.end(), [](const Node* a, const Node* b) { return a->begin < b->begin; });
    found.erase(std::unique(found.begin(), found.end()), found.end());
    return found;
}

Json Document::get(const std::string& selector) const {
    Json result = Json::array();
    for (const auto* node : select(selector)) if (!node->block) result.push_back(typed(raw(*node)));
    return result;
}

size_t Document::set(const std::string& selector, const Json& value) {
    return replace(selector, select(selector), [&](size_t) -> const Json& { return value; });
}

size_t Document::set_each(const std::string& selector, const Json& values) {
    const auto found = select(selector);
    if (values.size() != found.size()) throw std::runtime_error("Selector needs " + std::to_string(found.size()) + " values: " + selector);
    return replace(selector, found, [&](size_t index) -> const Json& { return values.at(index); });
}

size_t Document::replace(const std::string& selector, const std::vector<const Node*>& found, const std::function<const Json&(size_t)>& value) {
    if (found.empty()) throw std::runtime_error("Selector matched nothing: " + selector);
    const size_t count = found.size();
    auto text = text_;
    // Back to front, so earlier positions stay valid.
    for (size_t index = count; index-- > 0;) {
        const auto& node = *found[index];
        const auto& replacement = value(index);
        if (node.block) throw std::runtime_error("Selector names a block, not a value: " + selector);
        const auto old = raw(node);
        const bool missing = old.empty();
        auto encoded = encode(replacement, missing ? replacement.is_string() : old.front() == '"');
        if (missing && node.value_begin == node.begin + node.name.size()) encoded.insert(0, 1, ' ');
        text.replace(node.value_begin, node.value_end - node.value_begin, encoded);
    }
    text_ = std::move(text);
    parse();
    return count;
}

size_t Document::insert(const std::string& selector, const std::string& addition) {
    int depth = 0;
    bool quoted = false, comment = false;
    for (size_t i = 0; i < addition.size(); ++i) {
        const char c = addition[i];
        if (comment) { comment = c != '\n'; continue; }
        if (quoted) { if (c == '\\') ++i; else if (c == '"') quoted = false; continue; }
        if (c == '"') quoted = true;
        else if (c == '#') comment = true;
        else if (c == '{') ++depth;
        else if (c == '}' && --depth < 0) break;
    }
    if (depth || quoted) throw std::runtime_error("Inserted game data has unbalanced braces or quotes");
    if (addition.empty() || addition.find('\0') != std::string::npos) throw std::runtime_error("Inserted game data must be text");
    size_t count = 1;
    auto text = text_;
    if (selector.empty()) text += "\n" + addition + "\n";
    else {
        const auto found = select(selector);
        if (found.empty()) throw std::runtime_error("Selector matched nothing: " + selector);
        for (auto it = found.rbegin(); it != found.rend(); ++it) {
            if (!(*it)->block) throw std::runtime_error("Selector names a value, not a block: " + selector);
            text.insert((*it)->body_end, "\n" + addition + "\n");
        }
        count = found.size();
    }
    text_ = std::move(text);
    parse();
    return count;
}

size_t Document::remove(const std::string& selector) {
    const auto found = select(selector);
    if (found.empty()) throw std::runtime_error("Selector matched nothing: " + selector);
    auto text = text_;
    size_t kept_from = text.size() + 1;
    for (auto it = found.rbegin(); it != found.rend(); ++it) {
        // With ** a match can lie inside another match; erasing the outer block covers it.
        const bool inside = std::any_of(found.begin(), found.end(), [&](const Node* outer) {
            return outer != *it && outer->begin <= (*it)->begin && outer->end >= (*it)->end; });
        if (inside || (*it)->begin >= kept_from) continue;
        text.erase((*it)->begin, (*it)->end - (*it)->begin);
        kept_from = (*it)->begin;
    }
    text_ = std::move(text);
    parse();
    return found.size();
}
}
