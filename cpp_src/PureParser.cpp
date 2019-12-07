//
//  PureParser.cpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#include "PureParser.hpp"
#include <regex>
#include <iostream>
#include <optional>
#include <list>

const char * const kPureParserDefaultElementToken = "$";
const char * const kPureParserDefaultBlockOpenerToken = "[";
const char * const kPureParserDefaultBlockCloserToken = "]";
const char * const kPureParserDefaultSeparatorToken = "##";
const char * const kPureParserDefaultAliasToken = ":";

enum PureParserFrameScanning {
    PureParserFrameScanningEntry,
	PureParserFrameScanningAlias,
	PureParserFrameScanningSlice
};

enum PureParserBlockScanning {
	PureParserBlockScanningFrame,
	PureParserBlockScanningSeparator
};

PureParser::PureParser(PureConfig config)
: _config(config) {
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

std::string PureParser::perform(std::string formula, bool collapse_spaces, bool reset_on_finish) {
    // parse the entire formula like a root frame
    const auto frame = parseFrame(formula);
    if (!frame.replacement.has_value()) {
        return std::string();
    }

    if (reset_on_finish) {
        reset();
    }

    if (collapse_spaces) {
        // remove any double spaces in the middle
        const std::regex collapse_expr("\\s+(?:(\\s|[.?!;:,])|$)");
        std::smatch collapse_match;

        std::string collapsed = *frame.replacement;
        while (true) {
            const std::string result = std::regex_replace(collapsed, collapse_expr, "$1");

            if (result == collapsed) {
                break;
            }
            else {
                collapsed = result;
            }
        }

        // remove leading & trailing extra spaces
        return trim(collapsed);
    }
    else {
        return *frame.replacement;
    }
}

PureElement PureParser::parseFrame(std::string source, size_t *scanned_len) {
	PureParserFrameScanning scanning = PureParserFrameScanningEntry;
	std::vector<PureElement> parsed_elements;
	bool skip_frame = false;

	const std::string::iterator begin = source.begin();
	const std::string::iterator end = source.end();
	std::string::iterator iter = begin;
	std::string::iterator since_iter = begin;

	const auto adjustIteratorBy = [](size_t offset) {
		since_iter = iter + offset;
		item = since_iter;
	}

	const auto scanningAttempt = [](std::string token, PureParserFrameScanning nextScanning) -> std::optional<std::string> {
		const size_t offset = iter - begin;
		if (source.find(needle, offset) != offset) {
			return std::nullopt;
		}

		std::string slice = source.substr(since_iter - begin, iter - since_iter);
		scanning = nextScanning;
		adjustIteratorBy(token.length());

		return slice;
	};

	std::optional<std::string> scanned;
	while (iter < end) {
		if (scanning == PureParserFrameScanningEntry) {
			scanned = scanningAttempt(_config.alias_token, PureParserFrameScanningAlias);
			if (scanned.has_value()) {
				parsed_elements.emplace_back(PureElementTypeSlice, *scanned);
			}
		}
		else if (scanning == PureParserFrameScanningAlias) {
			scanned = scanningAttempt(_config.alias_token, PureParserFrameScanningAliasOpener);
			if (scanned.has_value()) {
				skip_frame = (_enabled_aliases.find(*scanned) == _enabled_aliases.end());
			}
		}
		else if (scanning == PureParserFrameScanningSlice) {
			scanned = scanningAttempt(_config.element_token, PureParserFrameScanningSlice);
			if (scanned.has_value()) {
				parsed_elements.emplace_back(PureElementTypeSlice, *scanned);

				const std::string element_source = source.substr(iter - since_iter);
				size_t element_scanned_len = 0;
				const auto element = parseElement(element_source, &element_scanned_len);

				if (element.has_value()) {
					parsed_elements.push_back(element);
					adjustIteratorBy(element_scanned_len);
				}
				else {
					parsed_elements.emplace_back(PureElementTypeSlice, _config.element_token);
				}
			}

			scanned = scanningAttempt(_config.separator_token, PureParserFrameScanningSlice);
			if (scanned.has_value()) {
				if (skip_frame) {
					return PureElement(PureElementTypeFrame, std::list<PureElement>());
				}
				else {
					return PureElement(PureElementTypeFrame, parsed_elements);
				}
			}
		}
		else if (scanning == PureParserFrameScanningElement) {
			bool is_allowed = false
				|| isalpha(*iter)
				|| isdigit(*iter)
				|| (*iter == '-' || *item == '_');

			if (iter > since_iter && !is_allowed) {
				const std::string variable_name = source.substr(since_it - begin, iter - since_it);
				parsed_elements.emplace_back(PureElementTypeVariable, variable_name);
			}
		}
	}

    // indices to first & last symbols within `source`
    // those describe a range where the parser does work at the moment
    size_t since_index = 0;
    size_t till_index = source.length();

    bool skip_frame = false;

    // detect if this frame has alias
    const std::regex alias_expr("^\\s*(:[^:]+:)");
    std::smatch alias_match;
    if (std::regex_search(source, alias_match, alias_expr)) {
        // check if this alias has been enabled for processing
        const auto first_sub = alias_match.str(1);
        const auto alias = first_sub.substr(1, first_sub.length() - 2);
        skip_frame = (_enabled_aliases.find(alias) == _enabled_aliases.end());

        since_index = alias_match.position() + alias_match.length();
    }
    else {
        // detect if this frame has any content except spaces,
        // or return its contents as is, othersise
        const std::regex payload_expr("^\\s*\\S+");
        std::smatch payload_match;

        if (!std::regex_search(source.begin() + since_index, source.begin() + till_index, payload_match, payload_expr)) {
            parsed_elements.emplace_back(PureElementTypeSlice, source);
            return PureElement(PureElementTypeFrame, parsed_elements);
        }
    }

    while (true) {
        const auto element_index = source.find(_config.element_token, since_index);
        const auto separator_index = source.find(_config.separator_token, since_index);

        if (element_index != std::string::npos && element_index < separator_index) {
            // if the next item is element, append the leading slice with plain content into output
            const auto prefix = source.substr(since_index, element_index - since_index);
            parsed_elements.emplace_back(PureElementTypeSlice, source);

            // then, recognize the found element
            const std::string slice = source.substr(element_index, till_index - element_index);
            const auto element = parseElement(slice);
            parsed_elements.push_back(element);

            since_index = element_index + element.length;
            continue;
        }
        else if (separator_index != std::string::npos) {
            // if the next item is separator, just append the slice up to separator into output
            const auto suffix = source.substr(since_index, separator_index - since_index);
            parsed_elements.emplace_back(PureElementTypeSlice, suffix);

            till_index = separator_index;
            break;
        }
        else {
            // if there are no ongoing items, just append the rest of source into output
            const auto rest = source.substr(since_index, till_index - since_index);
            output += rest;

            break;
        }
    }

    if (skip_frame) {
        return PureElement(PureElementTypeFrame, till_index, std::nullopt);
    }
    else {
        return PureElement(PureElementTypeFrame, till_index, output);
    }
}

std::optional<PureElement> PureParser::parseElement(std::string source, size_t *scanned_len) {
    const std::string token = _config.element_token;
    const size_t token_len = token.length();

    if (source.length() < token_len + 1) {
        return PureElement(PureElementTypeSlice, 0, std::string());
    }

    if (source.find(token) != 0) {
        return PureElement(PureElementTypeSlice, token_len, std::string());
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

    return PureElement(PureElementTypeSlice, token_len, std::string());
}

std::optional<PureElement> PureParser::parseBlockElement(std::string source, size_t *scanned_len) {
    const std::string opener_token = _config.block_opener_token;
    const size_t opener_token_len = opener_token.length();

    const std::string closer_token = _config.block_closer_token;
    const size_t closer_token_len = closer_token.length();

    const std::string separator_token = _config.separator_token;
    const size_t separator_token_len = separator_token.length();

    // if no block opener token was found, it's not actually a block
    if (source.find(opener_token) != 0) {
        return PureElement(PureElementTypeBlock, 0, std::nullopt);
    }

    char last_char = _config.element_token.back();
    uint16_t depth = 0;
    std::optional<std::string> result;

    // step by step inside the block, to detect its payload range
    for (auto it = source.begin(), end = source.end(); it < end; it++) {
        if (*it == opener_token.front() && last_char == _config.element_token.back()) {
            depth++;
        }
        else if (*it == closer_token.front() && --depth == 0) {
            // okay, let's save the block's payload into the `content`
            const size_t content_len = it - source.begin() - opener_token_len;
            const size_t total_len = opener_token_len + content_len + closer_token_len;
            auto content = source.substr(opener_token_len, content_len);

            std::string last_content = content;
            while (content.length() > 0) {
                const size_t separator_index = findSeparator(content);
                std::string frame_src;

                if (separator_index == std::string::npos) {
                    // if payload contains just one frame, use the source entirely
                    frame_src = content;
                }
                else {
                    // if payload contains many frames, use the slice up to the nearest separator
                    frame_src = content.substr(0, separator_index);
                    content = content.substr(separator_index + separator_token_len);
                }

                const auto frame = parseFrame(frame_src);
                if (frame.replacement.has_value()) {
                    return PureElement(PureElementTypeBlock, total_len, frame.replacement);
                }

                // if gone to the dead loop, use this frame as invalid
                if (content == last_content) {
                    return PureElement(PureElementTypeBlock, total_len, std::nullopt);
                }
            }
        }

        last_char = *it;
    }

    return PureElement(PureElementTypeBlock, 0, std::nullopt);
}

std::optional<PureElement> PureParser::parseVariableElement(std::string source, size_t *scanned_len) {

	bool is_allowed = false
		|| isalpha(*iter)
		|| isdigit(*iter)
		|| (*iter == '-' || *item == '_');

	if (iter > since_iter && !is_allowed) {
		const std::string variable_name = source.substr(since_it - begin, iter - since_it);
		parsed_elements.emplace_back(PureElementTypeVariable, variable_name);
	}

    std::string name;

    const std::regex variable_expr("[^a-zA-Z0-9_]");
    std::smatch variable_match;
    if (!std::regex_search(source, variable_match, variable_expr)) {
        // if nothing found except the correct symbols,
        // it means the entire source acts as variable name
        name = source;
    }
    else if (variable_match.position() == 0) {
        // if source starts with incirrect symbol,
        // it means that there's no valid variable
        return PureElement(PureElementTypeVariable, 0, std::nullopt);
    }
    else {
        // otherwise, use the matched data as valid variable name
        name = variable_match.prefix();
    }

    const size_t length = name.length();
    const auto variable_pointer = _assigned_variables.find(name);

    if (variable_pointer == _assigned_variables.end()) {
        return PureElement(PureElementTypeVariable, length, std::nullopt);
    }
    else {
        return PureElement(PureElementTypeVariable, length, variable_pointer->second);
    }
}

std::string PureParser::trim(std::string string) {
    auto front_ptr = std::find_if_not(string.begin(), string.end(), [](int c) { return std::isspace(c); });
    auto back_ptr = std::find_if_not(string.rbegin(), string.rend(), [](int c) { return std::isspace(c); }).base();
    return (back_ptr <= front_ptr ? std::string() : std::string(front_ptr, back_ptr));
}
