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
        while (true) {
            const std::string result = std::regex_replace(collapsed, collapseExpr, "$1");

            if (result == collapsed) {
                break;
            }
            else {
                collapsed = result;
            }
        }

        return trim(collapsed);
    }
    else {
        return frame.replacement.value();
    }
}

PureElement PureParser::parseFrame(const std::string source) {
    auto since = source.begin();
    auto till = source.end();

    std::string output;
    bool foundUnknown = false;
    std::optional<bool> skipAlias;

    std::regex aliasExpr("^\\s*(:[^:]+:)");
    std::smatch aliasMatch;
    if (std::regex_search(source, aliasMatch, aliasExpr)) {
        const auto firstSub = aliasMatch.str(1);
        const auto alias = firstSub.substr(1, firstSub.length() - 2);
        skipAlias = (_enabledAliases.find(alias) == _enabledAliases.end());
        since = source.begin() + aliasMatch.position() + aliasMatch.length();
    }
    else {
        std::regex payloadExpr("^\\s*\\S+");
        std::smatch payloadMatch;
        if (std::regex_search(since, till, payloadMatch, payloadExpr)) {
            skipAlias = std::nullopt;
        }
        else {
            return PureElement(PureElementTypeFrame, source.length(), source);
        }
    }

    while (true) {
        const int sinceIndex = since - source.begin();
        const int tillIndex = till - source.begin();

        const auto elementPointer = source.find(cfg_element_token, sinceIndex);
        const auto separatorPointer = source.find(cfg_separator_token, sinceIndex);

        if (elementPointer != std::string::npos && elementPointer < separatorPointer) {
            const auto prefix = substringInRange(source, sinceIndex, elementPointer);
            output += prefix;

            const std::string slice = substringInRange(source, elementPointer, tillIndex);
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

            since = source.begin() + elementPointer + element.length;
        }
        else if (separatorPointer != std::string::npos) {
            const auto prefix = substringInRange(source, sinceIndex, separatorPointer);
            output += prefix;

            till = source.begin() + separatorPointer;

            break;
        }
        else {
            const auto rest = substringInRange(source, sinceIndex, tillIndex);
            output += rest;

            break;
        }
    }

    const int tillIndex = till - source.begin();
    if (foundUnknown || skipAlias == true) {
        return PureElement(PureElementTypeFrame, tillIndex, std::nullopt);
    }
    else {
        return PureElement(PureElementTypeFrame, tillIndex, output);
    }
}

PureElement PureParser::parseElement(std::string source) {
    const std::string token = cfg_element_token;
    const int token_len = token.length();

    if (source.length() < token_len + 1) {
        return PureElement(PureElementTypeUnknown, 0, std::nullopt);
    }

    if (source.find(token) != 0) {
        return PureElement(PureElementTypeUnknown, token_len, std::nullopt);
    }

    const auto payload = source.substr(1);

    const auto blockElement = parseBlockElement(payload);
    if (blockElement.length > 0) {
        return blockElement.withLengthEnlargedBy(token_len);
    }

    const auto variableElement = parseVariableElement(payload);
    if (variableElement.length > 0) {
        return variableElement.withLengthEnlargedBy(token_len);
    }

    return PureElement(PureElementTypeUnknown, token_len, std::nullopt);
}

PureElement PureParser::parseBlockElement(std::string source) {
    const std::string opener_token = cfg_block_opener_token;
    const int opener_token_len = opener_token.length();

    const std::string closer_token = cfg_block_closer_token;
    const int closer_token_len = closer_token.length();

    const std::string separator_token = cfg_separator_token;
    const int separator_token_len = separator_token.length();

    if (source.find(opener_token) != 0) {
        return PureElement(PureElementTypeBlock, 0, std::nullopt);
    }

    uint16_t depth = 0;
    std::optional<std::string> result;

    for (auto it = source.begin(), end = source.end(); it < end; it++) {
        if (*it == opener_token.front()) {
            depth++;
        }
        else if (*it == closer_token.front() && --depth == 0) {
            const uint32_t content_len = it - source.begin() - opener_token_len;
            const uint32_t total_len = opener_token_len + content_len + closer_token_len;
            auto content = source.substr(opener_token_len, content_len);

            std::string last_content = content;
            while (content.length() > 0) {
                const int separatorIndex = findSeparator(content);

                if (separatorIndex == std::string::npos) {
                    const auto frame = parseFrame(content);

                    if (frame.replacement.has_value()) {
                        return PureElement(PureElementTypeBlock, total_len, frame.replacement);
                    }
                }
                else {
                    const std::string frame_src = content.substr(0, separatorIndex);
                    const auto frame = parseFrame(frame_src);

                    content = content.substr(separatorIndex + separator_token_len);

                    if (frame.replacement.has_value()) {
                        return PureElement(PureElementTypeBlock, total_len, frame.replacement);
                    }
                }

                if (content == last_content) {
                    return PureElement(PureElementTypeBlock, total_len, std::nullopt);
                }
            }
        }
    }

    return PureElement(PureElementTypeBlock, 0, std::nullopt);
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

long long PureParser::findSeparator(std::string string) {
    int depth = 0;

    for (auto it = string.begin(), end = string.end(); it < end; it++) {
        if (*it == cfg_block_opener_token.front()) {
            depth++;
        }
        else if (*it == cfg_block_closer_token.front()) {
            depth--;
        }
        else if (depth == 0 && *it == cfg_separator_token.front()) {
            const int since = it - string.begin();
            const int index = string.find(cfg_separator_token, since);

            if (index == since) {
                return index;
            }
        }
    }

    return std::string::npos;
}

std::string PureParser::trim(std::string string) {
    auto frontPointer = std::find_if_not(string.begin(), string.end(), [](int c) { return std::isspace(c); });
    auto backPointer = std::find_if_not(string.rbegin(), string.rend(), [](int c) { return std::isspace(c); }).base();
    return (backPointer <= frontPointer ? std::string() : std::string(frontPointer, backPointer));
}