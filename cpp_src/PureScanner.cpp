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

void PureScanner::reset(std::string input) {
	this->last_slice = std::string();
	this->following_slice = input;
	this->input = input;

	this->_last_iter = input.begin();
	this->_current_iter = input.begin();
}

bool PureScanner::canContinue() const {
	return (_current_iter < input.end());
}

bool PureScanner::findAndSlice(std::string needle) {
    const size_t offset = _current_iter - input.begin();
    if (input.find(needle, offset) == offset) {
	    this->last_slice = input.substr(_last_iter - input.begin(), _current_iter - _last_iter);
	    adjustBy(needle.length());
	    return true;
    }
    else {
    	this->last_slice = std::string();
	    return false;
    }
}

bool PureScanner::extractWithin(std::string opener_token, std::string closer_token) {
	const size_t base_index = _current_iter - input.begin();
	size_t since_index = base_index;
	size_t index = base_index;
	size_t depth = 0;

	while (index < input.length()) {
		if (input.find(closer_token, index) == index) {
			if (depth == 0) {
				this->last_slice = std::string();
				return false;
			}
			else if (--depth == 0) {
				this->last_slice = input.substr(since_index, index - since_index);
				this->following_slice = input.substr(index + closer_token.length());
				_last_iter = input.begin() + index;
				_current_iter = _last_iter;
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

void PureScanner::adjustBy(size_t offset) {
    _last_iter = _current_iter + offset;
    _current_iter = _last_iter;
    this->following_slice = input.substr(_current_iter - input.begin());
}

void PureScanner::insetBy(size_t leading, size_t trailing) {
	const std::string payload = input.substr(leading, input.length() - leading - trailing);
	reset(payload);
}
