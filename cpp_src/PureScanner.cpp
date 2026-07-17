//
//  PureScanner.cpp
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#include "PureScanner.hpp"

PureScanner::PureScanner(std::string input, std::string escape_token)
    : _escape_token(std::move(escape_token))
    , _consumed_before_current_input(0) {
    // Store parameters and position the iterator at the start of the input.
    reset(std::move(input));
}

void PureScanner::reset(std::string input, std::string last_slice) {
    // Rebind scanner state to a new input buffer.
    this->input = std::move(input);
    this->last_slice = std::move(last_slice);
    this->following_slice = this->input;
    this->pending_prefix.clear();
    this->_current_iter = this->input.begin();
}

void PureScanner::resetInnerContent(std::string inner) {
    this->input = std::move(inner);
    this->last_slice.clear();
    this->following_slice = this->input;
    this->pending_prefix.clear();
    this->_current_iter = this->input.begin();
    this->_consumed_before_current_input = 0;
}

void PureScanner::setEscapeToken(std::string escape_token) {
    _escape_token = std::move(escape_token);
}

bool PureScanner::canContinue() const {
    // True while the iterator has not reached the end of the input.
    return _current_iter < input.end();
}

bool PureScanner::detectAndSlice(const std::string &needle) {
    const size_t offset = static_cast<size_t>(_current_iter - input.begin());
    if (needle.empty() || input.find(needle, offset) != offset) {
        // No match at the cursor: discard any tentative slice.
        last_slice.clear();
        return false;
    }

    // Split the input at the needle: prefix -> last_slice, suffix -> new input.
    const std::string found_data = input.substr(0, offset);
    const std::string next_input = input.substr(offset + needle.length());
    _consumed_before_current_input += offset + needle.length();
    reset(next_input, found_data);
    return true;
}

bool PureScanner::detectAndExtract(const std::string &opener_token, const std::string &closer_token) {
    // Find and extract the balanced payload between opener and closer tokens.
    const size_t base_index = static_cast<size_t>(_current_iter - input.begin());
    size_t since_index = base_index;
    size_t depth = 0;

    for (size_t index = base_index, len = input.length(); index < len; index++) {
        if (isEscapedAt(index)) {
            continue;
        }

        if (input.find(closer_token, index) == index) {
            // (0) Closer at depth 0 is invalid for a balanced extract.
            if (depth == 0) {
                last_slice.clear();
                return false;
            }

            // (2) Closer returning to depth 0 ends the payload.
            if (--depth == 0) {
                const std::string found_data = input.substr(since_index, index - since_index);
                const std::string next_data = input.substr(index + closer_token.length());
                _consumed_before_current_input += index + closer_token.length();
                reset(next_data, found_data);
                return true;
            }

            index += closer_token.length() - 1;
        }
        else if (input.find(opener_token, index) == index) {
            // (1) Opener at depth 0 marks the start of the payload; then go deeper.
            if (depth == 0) {
                since_index = index + opener_token.length();
            }
            depth++;
            index += opener_token.length() - 1;
        }
    }

    // No balanced region found.
    last_slice.clear();
    return false;
}

bool PureScanner::detectWithCallback(bool(*callback)(char)) {
    if (!canContinue()) {
        return false;
    }

    return callback(*_current_iter);
}

bool PureScanner::detectWithCallback(bool(*callback)(const std::string &)) {
    const size_t index = static_cast<size_t>(_current_iter - input.begin());
    return callback(input.substr(index));
}

void PureScanner::lookBy(size_t offset) {
    // Move the cursor without modifying the stored input slices.
    _current_iter += static_cast<std::string::difference_type>(offset);
}

void PureScanner::skipBy(size_t offset) {
    // Split the input at cursor + offset and advance the absolute consumed counter.
    const size_t index = static_cast<size_t>(_current_iter - input.begin()) + offset;
    const std::string found_data = input.substr(0, index);
    const std::string next_data = input.substr(index);
    _consumed_before_current_input += index;
    reset(next_data, found_data);
}

bool PureScanner::consumeEscapePlusToken(const std::string &escape, const std::string &literal_token) {
    // Consume escape + DSL token and expose the literal token text in last_slice.
    if (escape.empty() || literal_token.empty()) {
        return false;
    }

    const size_t offset = static_cast<size_t>(_current_iter - input.begin());
    if (input.find(escape, offset) != offset) {
        return false;
    }

    const size_t literal_index = offset + escape.length();
    if (input.compare(literal_index, literal_token.length(), literal_token) != 0) {
        return false;
    }

    const std::string prefix = input.substr(0, offset);
    const std::string literal = literal_token;

    const size_t consumed = literal_index + literal_token.length();
    _consumed_before_current_input += consumed;
    reset(input.substr(consumed));
    pending_prefix = prefix;
    last_slice = literal;
    return true;
}

size_t PureScanner::position() const {
    return _consumed_before_current_input + static_cast<size_t>(_current_iter - input.begin());
}

std::string PureScanner::remainingFromCursor() const {
    const size_t offset = static_cast<size_t>(_current_iter - input.begin());
    return input.substr(offset);
}

bool PureScanner::isCurrentTokenEscaped() const {
    const size_t offset = static_cast<size_t>(_current_iter - input.begin());
    return isEscapedAt(offset);
}

bool PureScanner::isEscapedAt(size_t index) const {
    // True when an escape prefix immediately precedes the character at index.
    if (_escape_token.empty() || index < _escape_token.length()) {
        return false;
    }

    return input.compare(index - _escape_token.length(), _escape_token.length(), _escape_token) == 0;
}

bool PureScanner::matchesAtCursor(const std::string &needle) const {
    const size_t offset = static_cast<size_t>(_current_iter - input.begin());
    if (needle.empty() || input.find(needle, offset) != offset) {
        return false;
    }

    return true;
}

void PureScanner::consumeLiteralToken(const std::string &token) {
    last_slice = token;
    lookBy(_escape_token.length() + token.length());
}
