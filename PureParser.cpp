#include "PureParser.h"
#include <regex>
#include <iostream>

PureParser::PureParser(PureConfig config)
: _config(config) {
}

void PureParser::assignVariable(std::string name, std::string value) {
    _assigned_variables.insert_or_assign(name, value);
}

void PureParser::discardVariable(std::string name) {
    _assigned_variables.erase(name);
}

void PureParser::enableAlias(std::string name) {
    _enabled_aliases.insert(name);
}

void PureParser::disableAlias(std::string name) {
    _enabled_aliases.erase(name);
}

std::string PureParser::parse(std::string formula, bool collapse) {
    const auto frame = parseFrame(formula);
    if (!frame.replacement.has_value()) {
        return std::string();
    }

    if (collapse) {
        std::regex collapse_expr("\\s+(?:(\\s|[.?!;:,])|$)");
        std::smatch collapse_match;

        std::string collapsed = frame.replacement.value();
        while (true) {
            const std::string result = std::regex_replace(collapsed, collapse_expr, "$1");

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
    bool found_unknown = false;
    std::optional<bool> skip_alias;

    std::regex alias_expr("^\\s*(:[^:]+:)");
    std::smatch alias_match;
    if (std::regex_search(source, alias_match, alias_expr)) {
        const auto first_sub = alias_match.str(1);
        const auto alias = first_sub.substr(1, first_sub.length() - 2);
        skip_alias = (_enabled_aliases.find(alias) == _enabled_aliases.end());
        since = source.begin() + alias_match.position() + alias_match.length();
    }
    else {
        std::regex payload_expr("^\\s*\\S+");
        std::smatch payload_match;
        if (std::regex_search(since, till, payload_match, payload_expr)) {
            skip_alias = std::nullopt;
        }
        else {
            return PureElement(PureElementTypeFrame, source.length(), source);
        }
    }

    while (true) {
        const int since_index = since - source.begin();
        const int till_index = till - source.begin();

        const auto element_ptr = source.find(_config.element_token, since_index);
        const auto separator_ptr = source.find(_config.separator_token, since_index);

        if (element_ptr != std::string::npos && element_ptr < separator_ptr) {
            const auto prefix = substringInRange(source, since_index, element_ptr);
            output += prefix;

            const std::string slice = substringInRange(source, element_ptr, till_index);
            const auto element = parseElement(slice);

            if (element.replacement.has_value()) {
                output += element.replacement.value();
            }
            else {
                switch (element.type) {
                    case PureElementTypeFrame: break;
                    case PureElementTypeBlock: break;
                    case PureElementTypeVariable: found_unknown = true; break;
                    case PureElementTypeUnknown: break;
                }
            }

            since = source.begin() + element_ptr + element.length;
        }
        else if (separator_ptr != std::string::npos) {
            const auto prefix = substringInRange(source, since_index, separator_ptr);
            output += prefix;

            till = source.begin() + separator_ptr;

            break;
        }
        else {
            const auto rest = substringInRange(source, since_index, till_index);
            output += rest;

            break;
        }
    }

    const int till_index = till - source.begin();
    if (found_unknown || skip_alias == true) {
        return PureElement(PureElementTypeFrame, till_index, std::nullopt);
    }
    else {
        return PureElement(PureElementTypeFrame, till_index, output);
    }
}

PureElement PureParser::parseElement(std::string source) {
    const std::string token = _config.element_token;
    const int token_len = token.length();

    if (source.length() < token_len + 1) {
        return PureElement(PureElementTypeUnknown, 0, std::nullopt);
    }

    if (source.find(token) != 0) {
        return PureElement(PureElementTypeUnknown, token_len, std::nullopt);
    }

    const auto payload = source.substr(1);

    const auto block_element = parseBlockElement(payload);
    if (block_element.length > 0) {
        return block_element.withLengthEnlargedBy(token_len);
    }

    const auto variable_element = parseVariableElement(payload);
    if (variable_element.length > 0) {
        return variable_element.withLengthEnlargedBy(token_len);
    }

    return PureElement(PureElementTypeUnknown, token_len, std::nullopt);
}

PureElement PureParser::parseBlockElement(std::string source) {
    const std::string opener_token = _config.block_opener_token;
    const int opener_token_len = opener_token.length();

    const std::string closer_token = _config.block_closer_token;
    const int closer_token_len = closer_token.length();

    const std::string separator_token = _config.separator_token;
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
                const int separator_index = findSeparator(content);

                if (separator_index == std::string::npos) {
                    const auto frame = parseFrame(content);

                    if (frame.replacement.has_value()) {
                        return PureElement(PureElementTypeBlock, total_len, frame.replacement);
                    }
                }
                else {
                    const std::string frame_src = content.substr(0, separator_index);
                    const auto frame = parseFrame(frame_src);

                    content = content.substr(separator_index + separator_token_len);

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
    std::regex variable_expr("[^a-zA-Z0-9_]");
    std::smatch variable_match;

    if (!std::regex_search(source, variable_match, variable_expr)) {
        const auto length = source.length();
        const auto replacement = _assigned_variables[source];
        return PureElement(PureElementTypeVariable, length, replacement);
    }

    if (variable_match.position() == 0) {
        return PureElement(PureElementTypeVariable, 0, std::nullopt);
    }

    std::string key = variable_match.prefix();
    const uint32_t length = key.length();
    const auto replacement = _assigned_variables.find(key);

    if (replacement == _assigned_variables.end()) {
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
        if (*it == _config.block_opener_token.front()) {
            depth++;
        }
        else if (*it == _config.block_closer_token.front()) {
            depth--;
        }
        else if (depth == 0 && *it == _config.separator_token.front()) {
            const int since = it - string.begin();
            const int index = string.find(_config.separator_token, since);

            if (index == since) {
                return index;
            }
        }
    }

    return std::string::npos;
}

std::string PureParser::trim(std::string string) {
    auto front_ptr = std::find_if_not(string.begin(), string.end(), [](int c) { return std::isspace(c); });
    auto back_ptr = std::find_if_not(string.rbegin(), string.rend(), [](int c) { return std::isspace(c); }).base();
    return (back_ptr <= front_ptr ? std::string() : std::string(front_ptr, back_ptr));
}