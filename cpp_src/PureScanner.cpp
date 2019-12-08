//
//  PureScanner.cpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#include "PureScanner.hpp"
#include <string>
#include <optional>

PureScanner::PureScanner(std::string input) {
	reset(input);
}

void PureScanner::reset(std::string input, std::string last_slice) {
    this->input = input;
	this->last_slice = last_slice;
	this->following_slice = input;
	this->_current_iter = this->input.begin();
}

bool PureScanner::canContinue() const {
	return (_current_iter < input.end());
}

bool PureScanner::detectAndSlice(std::string needle) {
    const size_t offset = _current_iter - input.begin();
    if (input.find(needle, offset) == offset) {
        const std::string found_data = input.substr(0, offset);
        const std::string following_data = input.substr(offset + needle.length());
        reset(following_data, found_data);
	    return true;
    }
    else {
    	this->last_slice = std::string();
	    return false;
    }
}

bool PureScanner::detectAndExtract(std::string opener_token, std::string closer_token) {
	const size_t base_index = _current_iter - input.begin();
	size_t since_index = base_index;
	size_t depth = 0;

	for (size_t index = since_index, len = input.length(); index < len; index++) {
		if (input.find(closer_token, index) == index) {
			if (depth == 0) {
				this->last_slice = std::string();
				return false;
			}
			else if (--depth == 0) {
			    const std::string found_data = input.substr(since_index, index - since_index);
			    const std::string following_data = input.substr(index + closer_token.length());
			    reset(following_data, found_data);
				return true;
			}
		}
		else if (input.find(opener_token, index) == index) {
			if (depth == 0) {
				since_index = index + opener_token.length();
			}

			depth++;
		}
	}

	this->last_slice = std::string();
	return false;
}

void PureScanner::lookBy(size_t offset) {
    _current_iter += offset;
}

void PureScanner::skipBy(size_t offset) {
    const size_t index = _current_iter - this->input.begin() + offset;
    const std::string found_data = this->input.substr(0, index);
    const std::string following_data = this->input.substr(index);
    reset(following_data, found_data);
}
