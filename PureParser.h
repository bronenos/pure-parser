#ifndef PUREPARSER_PUREPARSER_H
#define PUREPARSER_PUREPARSER_H

#include <string>
#include <map>
#include <set>
#include <utility>
#include <optional>

struct PureConfig {
    std::string element_token = "$";
    std::string block_opener_token = "[";
    std::string block_closer_token = "]";
    std::string separator_token = "##";
    std::string alias_token = ":";
};

enum PureElementType {
    PureElementTypeFrame,
    PureElementTypeBlock,
    PureElementTypeVariable,
    PureElementTypeUnknown
};

struct PureElement {
    PureElementType type;
    uint32_t length;
    std::optional<std::string> replacement;

    PureElement(PureElementType type, uint32_t length, std::optional<std::string> replacement)
    : type(type)
    , length(length)
    , replacement(replacement) { }

    PureElement withLength(int len) const {
        return PureElement(type, len, replacement);
    }

    PureElement withLengthEnlargedBy(int len) const {
        return withLength(length + len);
    }
};

class PureParser {
public:
    PureParser(PureConfig config = {});

    void assignVariable(std::string name, std::string value);
    void discardVariable(std::string name);

    void enableAlias(std::string name);
    void disableAlias(std::string name);

    std::string parse(std::string formula, bool collapse);

private:
    PureElement parseFrame(std::string source);
    PureElement parseElement(std::string source);
    PureElement parseBlockElement(std::string source);
    PureElement parseVariableElement(std::string source);

    std::string substringInRange(std::string string, int since, int till);
    long long findSeparator(std::string string);
    std::string trim(std::string string);

private:
    PureConfig _config;
    std::map<std::string, std::string> _assigned_variables;
    std::set<std::string> _enabled_aliases;
};

#endif //PUREPARSER_PUREPARSER_H
