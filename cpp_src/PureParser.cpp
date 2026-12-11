//
//  PureParser.cpp
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#include "PureParser.hpp"
#include "PureScanner.hpp"
#include <algorithm>
#include <cctype>
#include <limits>
#include <list>
#include <optional>

const char * const kPureParserDefaultElementToken = "&";
const char * const kPureParserDefaultBlockOpenerToken = "[";
const char * const kPureParserDefaultBlockCloserToken = "]";
const char * const kPureParserDefaultSeparatorToken = "##";
const char * const kPureParserDefaultAliasToken = ":";

static bool is_space(char symbol);
static bool is_punctuation(char symbol);

PureParser::PureParser(PureParserConfig config)
    : _config(std::move(config)) {}

void PureParser::reset() {
    _assigned_variables.clear();
    _enabled_aliases.clear();
}

void PureParser::assignVariable(const std::string &name, const std::string &value) {
    _assigned_variables.insert_or_assign(name, value);
}

void PureParser::discardVariable(const std::string &name) {
    _assigned_variables.erase(name);
}

void PureParser::enableAlias(const std::string &name) {
    _enabled_aliases.insert(name);
}

void PureParser::disableAlias(const std::string &name) {
    _enabled_aliases.erase(name);
}

std::string PureParser::execute(const std::string &formula, bool collapse_spaces, bool reset_on_finish) {
    return executeEx(formula, collapse_spaces, reset_on_finish).output;
}

PureResult PureParser::executeEx(const std::string &formula, bool collapse_spaces, bool reset_on_finish) {
    return executeInternal(formula, collapse_spaces, reset_on_finish);
}

PureResult PureParser::executeInternal(const std::string &formula, bool collapse_spaces, bool reset_on_finish) {
    // Parse the entire formula as a root frame.
    size_t frame_len = 0;
    const std::optional<PureElement> frame = recognizeFrame(formula, &frame_len, 0);

    PureResult result;
    if (!frame.has_value()) {
        result.status = PureParserStatus::ParseError;
        result.output.clear();
        result.error_offset = 0;
    }
    else {
        // Resolve the parse tree into output, or report a resolve error.
        const std::optional<std::string> resolved = resolveFrame(*frame, 0);
        if (!resolved.has_value()) {
            result.status = PureParserStatus::ResolveError;
            result.output.clear();
            result.error_offset = locateResolveError(*frame);
        }
        else {
            result.status = PureParserStatus::Success;
            result.output = collapse_spaces ? removeExtraSpaces(*resolved) : *resolved;
            result.error_offset = 0;
        }
    }

    // Optionally clear variables and aliases after execution.
    if (reset_on_finish) {
        reset();
    }

    return result;
}

bool PureParser::consumeEscapeIfNeeded(PureScanner &scanner) {
    // Escaping is disabled unless an escape token is configured.
    if (_config.escape_token.empty()) {
        return false;
    }

    if (!scanner.matchesAtCursor(_config.escape_token)) {
        return false;
    }

    const std::string remaining = scanner.remainingFromCursor();
    const std::string after_escape = remaining.substr(_config.escape_token.length());

    const std::string dsl_tokens[] = {
        _config.separator_token,
        _config.element_token,
        _config.block_opener_token,
        _config.block_closer_token,
        _config.alias_token
    };

    std::string matched_token;
    for (const auto &token : dsl_tokens) {
        if (token.empty()) {
            continue;
        }

        if (after_escape.compare(0, token.length(), token) == 0 && token.length() > matched_token.length()) {
            matched_token = token;
        }
    }

    if (matched_token.empty()) {
        return false;
    }
    else {
        return scanner.consumeEscapePlusToken(_config.escape_token, matched_token);
    }
}

std::optional<PureElement> PureParser::recognizeFrame(const std::string &input, size_t *scanned_len, size_t base_offset) {
    PureScanner scanner(input, _config.escape_token);
    std::list<PureElement> children_elements;
    std::optional<std::string> alias_name;
    bool any_symbol_scanned = false;

    *scanned_len = 0;

    // Main scanning loop (see branches below):
    while (scanner.canContinue()) {
        // Emit an escaped literal DSL token as plain text.
        if (consumeEscapeIfNeeded(scanner)) {
            if (!scanner.pending_prefix.empty()) {
                children_elements.emplace_back(PureElementTypeSlice, scanner.pending_prefix);
                *scanned_len += scanner.pending_prefix.length();
                scanner.pending_prefix.clear();
            }

            children_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
            *scanned_len += _config.escape_token.length() + scanner.last_slice.length();

            continue;
        }

        if (alias_name.has_value() && alias_name->empty()) {
            // (1) While the alias name is incomplete, advance one character at a time.
            if (scanner.detectAndSlice(_config.alias_token)) {
                // (2) Closing alias token finalizes the alias name.
                alias_name = scanner.last_slice;
                *scanned_len += scanner.last_slice.length() + _config.alias_token.length();
            }
            else {
                scanner.lookBy(1);
                continue;
            }
        }
        else {
            // (0) Leading alias token starts alias-name capture.
            if (not alias_name.has_value() && children_elements.empty() && not any_symbol_scanned && scanner.detectAndSlice(_config.alias_token)) {
                // Use an empty string (not null) to mark alias-name scanning in progress.
                alias_name = std::string();
                children_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                *scanned_len += scanner.last_slice.length() + _config.alias_token.length();
            }
            else if (scanner.matchesAtCursor(_config.element_token)) {
                // Escaped element token is literal text, not the start of a variable/block.
                if (scanner.isCurrentTokenEscaped()) {
                    scanner.consumeLiteralToken(_config.element_token);
                    children_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                    *scanned_len += _config.escape_token.length() + _config.element_token.length();
                    continue;
                }

                if (scanner.detectAndSlice(_config.element_token)) {
                    // (2) Element token: capture the prefix slice, then recognize block/variable.
                    children_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                    *scanned_len += scanner.last_slice.length();
                    *scanned_len += _config.element_token.length();

                    size_t element_len = 0;
                    const auto element = recognizeElement(scanner.following_slice, &element_len, base_offset + scanner.position());
                    *scanned_len += element_len;

                    if (element.has_value()) {
                        children_elements.push_back(*element);
                        scanner.skipBy(element_len);
                    }
                    else {
                        // Unrecognized suffix: keep the element token itself as literal text.
                        children_elements.emplace_back(PureElementTypeSlice, _config.element_token);
                    }
                }
            }
            else if (scanner.detectAndSlice(_config.separator_token)) {
                // (3) Separator token: finalize and return the frame.
                const std::string payload = alias_name.value_or(std::string());
                children_elements.emplace_back(PureElementTypeSlice, scanner.last_slice);
                *scanned_len += scanner.last_slice.length() + _config.separator_token.length();

                return PureElement(PureElementTypeFrame, payload, children_elements, base_offset);
            }
            else {
                // No special token found: continue scanning one character at a time.
                if (not any_symbol_scanned) {
                    any_symbol_scanned = scanner.detectWithCallback(is_space);
                }

                scanner.lookBy(1);
                continue;
            }
        }
    }

    // End of input: append the trailing slice and return the frame.
    const std::string payload = alias_name.value_or(std::string());
    children_elements.emplace_back(PureElementTypeSlice, scanner.following_slice);
    *scanned_len += scanner.following_slice.length();

    return PureElement(PureElementTypeFrame, payload, children_elements, base_offset);
}

std::optional<PureElement> PureParser::recognizeElement(const std::string &input, size_t *scanned_len, size_t base_offset) {
    // First, try to recognize the element as a block.
    std::optional<PureElement> element = recognizeBlockElement(input, scanned_len, base_offset);
    if (element.has_value()) {
        return element;
    }

    // If not, try to recognize it as a variable.
    element = recognizeVariableElement(input, scanned_len, base_offset);
    if (element.has_value()) {
        return element;
    }

    // Otherwise, indicate failure.
    return std::nullopt;
}

std::optional<PureElement> PureParser::recognizeBlockElement(const std::string &input, size_t *scanned_len, size_t base_offset) {
    // Input must start with the block opener token.
    if (input.find(_config.block_opener_token) != 0) {
        return std::nullopt;
    }

    PureScanner scanner(input, _config.escape_token);
    std::list<PureElement> block_frames;

    if (scanner.detectAndExtract(_config.block_opener_token, _config.block_closer_token)) {
        // Extract the balanced block payload and scan frames inside it.
        *scanned_len = _config.block_opener_token.length() + scanner.last_slice.length() + _config.block_closer_token.length();
        const size_t content_base = base_offset + _config.block_opener_token.length();
        scanner.resetInnerContent(scanner.last_slice);
        base_offset = content_base;
    }
    else {
        // Unclosed block: recognition fails and the caller treats it as literal text.
        return std::nullopt;
    }

    // Scan frames separated by the separator token.
    while (scanner.canContinue()) {
        size_t frame_len = 0;
        std::optional<PureElement> frame = recognizeFrame(scanner.remainingFromCursor(), &frame_len, base_offset + scanner.position());

        if (frame.has_value() && frame_len > 0) {
            block_frames.push_back(*frame);
            scanner.skipBy(frame_len);

            while (scanner.canContinue() && scanner.detectWithCallback(is_space)) {
                scanner.skipBy(1);
            }
        }
        else {
            break;
        }
    }

    return PureElement(PureElementTypeBlock, std::string(), block_frames);
}

std::optional<PureElement> PureParser::recognizeVariableElement(const std::string &input, size_t *scanned_len, size_t base_offset) {
    // Identifiers follow the ASCII grammar regardless of the process locale.
    const auto isIdentifierStart = [](char symbol) -> bool {
        return (symbol >= 'A' && symbol <= 'Z') || (symbol >= 'a' && symbol <= 'z') || symbol == '_';
    };

    const auto isIdentifierContinue = [isIdentifierStart](char symbol) -> bool {
        return isIdentifierStart(symbol) || (symbol >= '0' && symbol <= '9');
    };

    if (input.empty() || !isIdentifierStart(input.front())) {
        // Input does not start with a valid identifier character.
        return std::nullopt;
    }

    auto iter = input.begin() + 1;
    const auto begin = input.begin();
    while (iter < input.end()) {
        if (isIdentifierContinue(*iter)) {
            iter++;
            continue;
        }

        // Stop at the first non-identifier character and use the captured prefix as the name.
        const size_t variable_len = static_cast<size_t>(iter - begin);
        *scanned_len = variable_len;
        return PureElement(PureElementTypeVariable, input.substr(0, variable_len), {}, base_offset);
    }

    // The entire input is a valid variable name.
    *scanned_len = input.length();
    return PureElement(PureElementTypeVariable, input, {}, base_offset);
}

size_t PureParser::locateResolveError(const PureElement &frame) const {
    // Inactive alias frames are invalid at resolve time.
    const std::string &alias = frame.payload;
    if (!alias.empty() && _enabled_aliases.find(alias) == _enabled_aliases.end()) {
        return frame.offset;
    }

    for (const auto &element : frame.children) {
        if (element.type == PureElementTypeVariable) {
            if (_assigned_variables.find(element.payload) == _assigned_variables.end()) {
                return element.offset;
            }
        }
    }

    return frame.offset;
}

std::optional<std::string> PureParser::resolveFrame(const PureElement &frame, std::uint8_t depth) {
    // A frame with an inactive alias is invalid.
    const std::string alias = frame.payload;
    if (not alias.empty() && _enabled_aliases.find(alias) == _enabled_aliases.end()) {
        return std::nullopt;
    }

    std::string output;
    for (const auto &element : frame.children) {
        const std::optional<std::string> element_output = resolveElement(element, depth);
        if (element_output.has_value()) {
            if (depth > 0 && element.type == PureElementTypeVariable && element_output->empty()) {
                return std::nullopt;
            }
            output += *element_output;
        }
        else {
            // Any invalid child makes the entire frame invalid.
            return std::nullopt;
        }
    }

    return output;
}

std::optional<std::string> PureParser::resolveSlice(const PureElement &slice) {
    // A slice resolves to its literal payload.
    return slice.payload;
}

std::optional<std::string> PureParser::resolveElement(const PureElement &element, std::uint8_t depth) {
    // Resolve the element according to its type.
    switch (element.type) {
        case PureElementTypeFrame: return resolveFrame(element, depth);
        case PureElementTypeBlock: return resolveBlockElement(element, depth);
        case PureElementTypeVariable: return resolveVariableElement(element);
        case PureElementTypeSlice: return resolveSlice(element);
        default: return std::nullopt;
    }
}

std::optional<std::string> PureParser::resolveBlockElement(const PureElement &block, std::uint8_t depth) {
    // Saturate so deep nesting never wraps to the root depth (0).
    if (depth < std::numeric_limits<std::uint8_t>::max()) {
        ++depth;
    }
    // A block resolves to the first valid child frame.
    for (const auto &element : block.children) {
        const std::optional<std::string> element_output = resolveElement(element, depth);
        if (element_output.has_value()) {
            return *element_output;
        }
    }

    return std::string();
}

std::optional<std::string> PureParser::resolveVariableElement(const PureElement &variable) {
    // A variable resolves to its assigned value, if any.
    const std::string variable_name = variable.payload;
    const auto variable_iter = _assigned_variables.find(variable_name);

    if (variable_iter == _assigned_variables.end()) {
        return std::nullopt;
    }
    else {
        return variable_iter->second;
    }
}

std::string PureParser::removeExtraSpaces(const std::string &input) {
    std::string collapsed = input;

    while (true) {
        std::string next;
        next.reserve(collapsed.size());

        bool changed = false;
        size_t index = 0;
        while (index < collapsed.size()) {
            const unsigned char current = static_cast<unsigned char>(collapsed[index]);
            if (std::isspace(current)) {
                const size_t whitespace_start = index;
                while (index < collapsed.size() && std::isspace(static_cast<unsigned char>(collapsed[index]))) {
                    index++;
                }

                if (index >= collapsed.size()) {
                    changed = changed || (index - whitespace_start > 0);
                    break;
                }

                const unsigned char next_char = static_cast<unsigned char>(collapsed[index]);
                if (std::isspace(next_char) || is_punctuation(static_cast<char>(next_char))) {
                    next.push_back(static_cast<char>(next_char));
                    if (index - whitespace_start > 1 || (index - whitespace_start == 1 && next_char != collapsed[whitespace_start])) {
                        changed = true;
                    }

                    index++;
                    continue;
                }

                if (!next.empty() && !std::isspace(static_cast<unsigned char>(next.back()))) {
                    next.push_back(' ');
                }

                if (index - whitespace_start > 1) {
                    changed = true;
                }
            }
            else {
                next.push_back(collapsed[index]);
                index++;
            }
        }

        if (!changed || next == collapsed) {
            collapsed = next;
            break;
        }

        collapsed = next;
    }

    const auto space_detector = [](unsigned char symbol) -> bool {
        return std::isspace(symbol) != 0;
    };

    const auto front_begin = collapsed.cbegin();
    const auto front_end = collapsed.cend();
    const auto front_iter = std::find_if_not(front_begin, front_end, space_detector);

    const auto back_begin = collapsed.crbegin();
    const auto back_end = collapsed.crend();
    const auto back_iter = std::find_if_not(back_begin, back_end, space_detector).base();

    if (front_iter < back_iter) {
        return std::string(front_iter, back_iter);
    }

    return std::string();
}

static bool is_space(char symbol) {
    return std::isspace(static_cast<unsigned char>(symbol)) != 0;
}

static bool is_punctuation(char symbol) {
    return symbol == '.' || symbol == '!' || symbol == '?' || symbol == ';' || symbol == ':' || symbol == ',';
}
