#include "PureParser.h"
#include <regex>
#include <iostream>

static std::string cfg_element_token = "$";
static std::string cfg_block_opener_token = "[";
static std::string cfg_block_closer_token = "]";
static std::string cfg_separator_token = "##";
static std::string cfg_alias_token = ":";

/*
 *
    private struct Element {
        let type: ElementType
        let length: Int
        let result: String?
    }
 *
 */

void PureParser::check() {
    PureParser parser;
    std::cout << "PureParser tests:" << std::endl;
    std::cout << parser.parse("Hello World", true) << std::endl;
}

PureParser::PureParser() {
}

void PureParser::assignVariable(std::string name, std::string value) {
    _assignedVariables.insert_or_assign(name, value);
}

void PureParser::discardVariable(std::string name) {
    _assignedVariables.erase(name);
}

void PureParser::enableAlias(std::string name) {
    _enabledAliases.insert(name);
}

void PureParser::disableAlias(std::string name) {
    _enabledAliases.erase(name);
}

std::string PureParser::parse(std::string formula, bool collapse) {
    const auto frame = parseFrame(formula);
    if (!frame.replacement.has_value()) {
        return std::string();
    }

    if (collapse) {
        std::regex collapseExpr("\\s+(?:(\\s|[.?!;:,])|$)");
        std::smatch collapseMatch;

        std::string collapsed = frame.replacement.value();
        return collapsed;

        while (true) {
            const std::string result = std::regex_replace(collapsed, collapseExpr, "$1", std::regex_constants::format_no_copy);

            if (result == collapsed) {
                break;
            }
            else {
                collapsed = result;
            }
        }

        return collapsed;

        return trim(collapsed);
    }
    else {
        return frame.replacement.value();
    }
}

PureElement PureParser::parseFrame(std::string source) {
    std::pair<uint32_t, uint32_t> range = std::make_pair(0, source.length());
    std::string output;
    bool foundUnknown = false;

    std::optional<bool> skipAlias;
    bool shouldHandle = false;

    std::regex aliasExpr("^\\s*(:[^:]+:)");
    std::smatch aliasMatch;

    if (std::regex_search(source, aliasMatch, aliasExpr)) {
        const auto firstSub = aliasMatch.str(1);
        const auto alias = firstSub.substr(1, firstSub.length() - 2);
        skipAlias = (_enabledAliases.find(alias) == _enabledAliases.end());
        range.first = aliasMatch.position() + aliasMatch.size();
        shouldHandle = true;
    }

    std::regex payloadExpr("^\\s*(\\S+)");
    std::smatch payloadMatch;

    if (std::regex_search(source, payloadMatch, payloadExpr)) {
        skipAlias = std::nullopt;
        shouldHandle = true;
    }

    if (!shouldHandle) {
        return PureElement(PureElementTypeFrame, source.length(), source);
    }

    while (true) {
        const auto elementPointer = source.find(cfg_element_token, range.first);
        const auto separatorPointer = source.find(cfg_separator_token, range.first);

        if (elementPointer != std::string::npos && elementPointer < separatorPointer) {
            const auto prefix = substringInRange(source, range.first, elementPointer);
            output += prefix;

            const std::string slice = substringInRange(source, elementPointer + cfg_element_token.length(), range.second);
            const auto element = parseElement(slice);

            if (element.replacement.has_value()) {
                output += element.replacement.value();
            }
            else {
                switch (element.type) {
                    case PureElementTypeFrame: break;
                    case PureElementTypeBlock: break;
                    case PureElementTypeVariable: foundUnknown = true; break;
                    case PureElementTypeUnknown: break;
                }
            }

            range.first = elementPointer + + cfg_element_token.length() + element.length;
        }
        else if (separatorPointer != std::string::npos) {
            const auto prefix = substringInRange(source, range.first, separatorPointer);
            output += prefix;

            range = std::make_pair(range.first, separatorPointer);

            break;
        }
        else {
            const auto rest = substringInRange(source, range.first, range.second);
            output += rest;

            break;
        }
    }

    if (foundUnknown || skipAlias == true) {
        return PureElement(PureElementTypeFrame, range.second, std::nullopt);
    }
    else {
        return PureElement(PureElementTypeFrame, range.second, output);
    }
}

PureElement PureParser::parseElement(std::string source) {
    const auto blockElement = parseBlockElement(source);
    if (blockElement.length > 0) {
        return blockElement;
    }

    const auto variableElement = parseVariableElement(source);
    return variableElement;
}

PureElement PureParser::parseBlockElement(std::string source) {
    if (source.find(cfg_block_opener_token) != 0) {
        return PureElement(PureElementTypeBlock, 0, std::nullopt);
    }

    uint16_t depth = 0;
    std::optional<std::string> result;

    for (auto it = source.begin(), end = source.end(); it < end; it++) {
        if (*it == cfg_block_opener_token.front()) {
            depth++;
        }
        else if (*it == cfg_block_closer_token.front() && --depth == 0) {
            const uint32_t index = it - source.begin();
            auto content = source.substr(1, index - 1);

            while (content.length() > 0) {
                const auto element = parseElement(content);

                result = result.has_value() ? result : element.replacement;
                content = content.substr(element.length);

                if (content.find(cfg_separator_token) == 0) {
                    content = content.substr(cfg_separator_token.length());
                }
            }

            return PureElement(PureElementTypeBlock, index + 1, result);
        }
    }

    return PureElement(PureElementTypeBlock, source.length(), std::nullopt);
}

PureElement PureParser::parseVariableElement(std::string source) {
    std::regex variableExpr("[^a-zA-Z0-9_]");
    std::smatch variableMatch;

    if (!std::regex_search(source, variableMatch, variableExpr)) {
        const auto length = source.length();
        const auto replacement = _assignedVariables[source];
        return PureElement(PureElementTypeVariable, length, replacement);
    }

    if (variableMatch.position() == 0) {
        return PureElement(PureElementTypeVariable, 0, std::nullopt);
    }

    std::string key = variableMatch.prefix();
    const uint32_t length = key.length();
    const auto replacement = _assignedVariables.find(key);

    if (replacement == _assignedVariables.end()) {
        return PureElement(PureElementTypeVariable, length, std::nullopt);
    }
    else {
        return PureElement(PureElementTypeVariable, length, replacement->second);
    }
}

std::string PureParser::substringInRange(std::string string, int since, int till) {
    return string.substr(since, till - since);
}

std::string PureParser::trim(std::string string) {
    auto frontPointer = std::find_if_not(string.begin(), string.end(), [](int c) { return std::isspace(c); });
    auto backPointer = std::find_if_not(string.rbegin(), string.rend(), [](int c) { return std::isspace(c); }).base();
    return (backPointer <= frontPointer ? std::string() : std::string(frontPointer, backPointer));
}