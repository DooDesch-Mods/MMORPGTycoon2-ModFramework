#pragma once
#include "mt2fw/core.h"

namespace mt2fw::data {
// Edits one of the game's text data files (.def, .win, .variant, .mat, .vrt, ...) in place.
// Everything outside the changed values, including comments and layout, stays byte for byte.
//
// The files hold statements ("cost 1000;") and named blocks ("services { ... }"). A selector
// names them from the top level down, separated by "/":
//   mmoBuildingDefinition/cost                       every matching statement
//   mmoNetworkNodeDefinition[name=Wan]/capacity      the block whose "name" is Wan
//   mmoPad[2]/name                                   the second mmoPad of its parent
//   */cost                                           any block, one level
//   **/maxValue                                      any depth
class Document {
public:
    explicit Document(std::string text);
    // Typed values: number, boolean, or string. Values with several parts stay one string.
    Json get(const std::string& selector) const;
    // Changes every match and returns how many; no match raises an error that names the selector.
    size_t set(const std::string& selector, const Json& value);
    // Like set, with one value per match in file order.
    size_t set_each(const std::string& selector, const Json& values);
    // Adds statements at the end of every matching block. An empty selector means the end of the file.
    size_t insert(const std::string& selector, const std::string& text);
    size_t remove(const std::string& selector);
    const std::string& text() const { return text_; }

private:
    struct Node {
        std::string name;
        size_t begin = 0, end = 0;              // the whole statement or block
        size_t value_begin = 0, value_end = 0;  // the text after the name
        bool block = false;
        size_t body_end = 0;                    // position of the closing brace
        std::vector<Node> children;
    };
    struct Segment {
        std::string name, key, value;
        size_t index = 0;
        bool any_depth = false;
    };
    std::string text_;
    std::vector<Node> nodes_;

    void parse();
    std::vector<Node> parse_list(size_t& position, size_t& body_end, int depth) const;
    size_t skip_space(size_t position) const;
    static std::vector<Segment> parse_selector(const std::string& selector);
    void match(const std::vector<Node>& nodes, const std::vector<Segment>& segments, size_t index, std::vector<const Node*>& found) const;
    std::vector<const Node*> select(const std::string& selector) const;
    size_t replace(const std::string& selector, const std::vector<const Node*>& found, const std::function<const Json&(size_t)>& value);
    std::string raw(const Node& node) const { return text_.substr(node.value_begin, node.value_end - node.value_begin); }
};
}
