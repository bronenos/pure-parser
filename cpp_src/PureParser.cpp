//
//  PureParser.cpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#include "PureParser.hpp"
#include "PureScanner.hpp"
#include <regex>
#include <iostream>
#include <optional>
#include <list>

const char * const kPureParserDefaultElementToken = "$";
const char * const kPureParserDefaultBlockOpenerToken = "[";
const char * const kPureParserDefaultBlockCloserToken = "]";
const char * const kPureParserDefaultSeparatorToken = "##";
const char * const kPureParserDefaultAliasToken = ":";

PureParser::PureParser(PureConfig config) {
    this->_config = config;
}

void PureParser::reset() {
    _assigned_variables.clear();
    _enabled_aliases.clear();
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

std::string PureParser::execute(std::string formula, bool collapse_spaces, bool reset_on_finish) {
    // parse the entire formula like a root frame
    size_t frame_len = 0;
    const std::optional<PureElement> frame = recognizeFrame(formula, &frame_len);

    std::string result = frame.has_value()
        ? resolveFrame(*frame).value_or(std::string())
        : std::string();

    if (reset_on_finish) {
        reset();
    }

    if (collapse_spaces) {
        return removeExtraSpaces(result);
    }
    else {
        return result;
    }
}

std::optional<PureElement> PureParser::recognizeFrame(std::string source, size_t *scanned_len) {
    PureScanner scanner(source);
    std::list<PureElement> parsed_elements;
    std::optional<std::string> alias_name;
    bool skip_frame = false;

    *scanned_len = 0;
    while (scanner.canContinue()) {
        if (alias_name.has_value() && alias_name->length() == 0) {
            if (scanner.detectAndSlice(_config.alias_token)) {
                alias_name = scanner.last_slice;
                skip_frame = (_enabled_aliases.find(*alias_name) == _enabled_aliases.end());
                *scanned_len += scanner.last_slice.length();
            }
            else {
                scanner.lookBy(1);
                continue;
            }
        }
        else {
            if (not alias_name.has_value() && parsed_elements.empty() && scanner.detectAndSlice(_config.alias_token)) {
                alias_name = std::string();
                parsed_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                *scanned_len += scanner.last_slice.length();
            }
            else if (scanner.detectAndSlice(_config.element_token)) {
                parsed_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                *scanned_len += scanner.last_slice.length() + _config.element_token.length();

                size_t element_len = 0;
                const auto element = recognizeElement(scanner.following_slice, &element_len);

                if (element.has_value()) {
                    parsed_elements.push_back(*element);
                    scanner.skipBy(element_len);
                    *scanned_len += element_len;
                }
                else {
                    parsed_elements.emplace_back(PureElementTypeSlice, _config.element_token);
                }
            }
            else if (scanner.detectAndSlice(_config.separator_token)) {
                if (skip_frame) {
                    return std::nullopt;
                }
                else {
                    parsed_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                    *scanned_len += scanner.last_slice.length();

                    return PureElement(PureElementTypeFrame, parsed_elements);
                }
            }
            else {
                scanner.lookBy(1);
                continue;
            }
        }
    }

    if (skip_frame) {
        return std::nullopt;
    }
    else {
        parsed_elements.emplace_back(PureElementTypeSlice, scanner.following_slice);
        *scanned_len += scanner.following_slice.length();

        return PureElement(PureElementTypeFrame, parsed_elements);
    }
}

std::optional<PureElement> PureParser::recognizeElement(std::string source, size_t *scanned_len) {
    std::optional<PureElement> element = recognizeBlockElement(source, scanned_len);
    if (element.has_value()) {
        return element;
    }

    element = recognizeVariableElement(source, scanned_len);
    if (element.has_value()) {
        return element;
    }

    return std::nullopt;
}

std::optional<PureElement> PureParser::recognizeBlockElement(std::string source, size_t *scanned_len) {
    if (source.find(_config.block_opener_token) != 0) {
        return std::nullopt;
    }

    PureScanner scanner(source);
    std::list<PureElement> block_frames;

    if (scanner.detectAndExtract(_config.block_opener_token, _config.block_closer_token)) {
        *scanned_len = _config.block_opener_token.length() + scanner.last_slice.length() + _config.block_closer_token.length();
        scanner.reset(scanner.last_slice);
    }
    else {
        return std::nullopt;
    }

    while (scanner.canContinue()) {
        size_t frame_len;
        std::optional<PureElement> frame = recognizeFrame(scanner.input, &frame_len);

        if (frame.has_value() && frame_len > 0) {
            block_frames.push_back(*frame);
            scanner.skipBy(frame_len);
        }

        if (scanner.detectAndSlice(_config.separator_token)) {
            continue;
        }
        else {
            break;
        }
    }

    return PureElement(PureElementTypeBlock, block_frames);
}

std::optional<PureElement> PureParser::recognizeVariableElement(std::string source, size_t *scanned_len) {
    const auto isAllowedSymbol = [](char symbol) -> bool {
        return (isalpha(symbol) || isdigit(symbol) || (symbol == '_'));
    };

    const auto begin = source.begin();
    if (!isAllowedSymbol(*begin)) {
        return std::nullopt;
    }

    auto iter = begin;
    while (iter < source.end()) {
        if (isAllowedSymbol(*iter)) {
            iter++;
            continue;
        }

        const size_t variable_len = iter - begin;
        const std::string variable = source.substr(0, variable_len);

        *scanned_len = variable_len;
        return PureElement(PureElementTypeVariable, variable);
    }

    *scanned_len = source.length();
    return PureElement(PureElementTypeVariable, source);
}

std::optional<std::string> PureParser::resolveFrame(const PureElement &frame) {
    const auto frame_elements = std::get<std::list<PureElement>>(frame.payload);
    std::string output;

    for (const auto &element : frame_elements) {
        const std::optional<std::string> element_output = resolveElement(element);
        if (element_output.has_value()) {
            output += *element_output;
        }
        else {
            return std::nullopt;
        }
    }

    return output;
}

std::optional<std::string> PureParser::resolveElement(const PureElement &element) {
    switch (element.type) {
        case PureElementTypeFrame: return resolveFrame(element);
        case PureElementTypeBlock: return resolveBlockElement(element);
        case PureElementTypeVariable: return resolveVariableElement(element);
        case PureElementTypeSlice: return std::get<std::string>(element.payload);
    }
}

std::optional<std::string> PureParser::resolveBlockElement(const PureElement &block) {
    const auto block_elements = std::get<std::list<PureElement>>(block.payload);

    for (const auto &element : block_elements) {
        const std::optional<std::string> element_output = resolveElement(element);
        if (element_output.has_value()) {
            return *element_output;
        }
    }

    return std::string();
}

std::optional<std::string> PureParser::resolveVariableElement(const PureElement &variable) {
    const std::string variable_name = std::get<std::string>(variable.payload);
    const auto variable_iter = _assigned_variables.find(variable_name);

    if (variable_iter == _assigned_variables.end()) {
        return std::nullopt;
    }
    else {
        return variable_iter->second;
    }
}

std::string PureParser::removeExtraSpaces(std::string string) {
    // remove any double spaces in the middle
    const std::regex collapse_expr("\\s+(?:(\\s|[.?!;:,])|$)");
    std::smatch collapse_match;

    std::string collapsed = string;
    while (true) {
        const std::string result = std::regex_replace(collapsed, collapse_expr, "$1");

        if (result == collapsed) {
            break;
        }
        else {
            collapsed = result;
        }
    }

    auto front_ptr = std::find_if_not(collapsed.begin(), collapsed.end(), [](int c) { return std::isspace(c); });
    auto back_ptr = std::find_if_not(collapsed.rbegin(), collapsed.rend(), [](int c) { return std::isspace(c); }).base();
    return (back_ptr <= front_ptr ? std::string() : std::string(front_ptr, back_ptr));
}
