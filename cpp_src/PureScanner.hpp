//
//  PureScanner.hpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureScanner_hpp
#define PureScanner_hpp

#include <string>
#include <optional>

enum PureScannerFlushMode {
    PureScannerFlushModeLast,
    PureScannerFlushModeForward
};

/*
 The scanner, internal tool
*/
class PureScanner {
public:
    PureScanner(std::string input);
    void reset(std::string input, std::string last_slice = std::string());

    bool canContinue() const;
    bool findAndSlice(std::string needle);
    bool extractWithin(std::string opener_token, std::string closer_token);
    void lookBy(size_t offset);
    void skipBy(size_t offset);
    std::string flush();

public:
    std::string input;
    std::string last_slice;
    std::string following_slice;

private:
    std::string::iterator _current_iter;
};

#endif /* PureScanner_hpp */
