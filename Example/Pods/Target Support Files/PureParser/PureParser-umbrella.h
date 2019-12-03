#ifdef __OBJC__
#import <UIKit/UIKit.h>
#else
#ifndef FOUNDATION_EXPORT
#if defined(__cplusplus)
#define FOUNDATION_EXPORT extern "C"
#else
#define FOUNDATION_EXPORT extern
#endif
#endif
#endif

#import "PureElement.hpp"
#import "PureParser.hpp"
#import "pure_parser.h"

FOUNDATION_EXPORT double PureParserVersionNumber;
FOUNDATION_EXPORT const unsigned char PureParserVersionString[];

