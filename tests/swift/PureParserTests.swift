import XCTest
@testable import PureParser

final class PureParserTests: XCTestCase {
    func testRegressionPlain() {
        let parser = PureParser()
        XCTAssertEqual(parser.execute("Hello world", collapseSpaces: true, resetOnFinish: true), "Hello world")
    }

    func testRegressionVariable() {
        let parser = PureParser()
        parser.assign(variable: "name", value: "Stan")
        XCTAssertEqual(parser.execute("Hello, &name", collapseSpaces: true, resetOnFinish: true), "Hello, Stan")
    }

    func testExecuteExSuccess() {
        let parser = PureParser()
        parser.assign(variable: "name", value: "Stan")
        let result = parser.executeEx("Hello, &name", collapseSpaces: true, resetOnFinish: true)
        XCTAssertEqual(result.status, .success)
        XCTAssertEqual(result.output, "Hello, Stan")
        XCTAssertNil(result.errorOffset)
    }

    func testExecuteExResolveError() {
        let parser = PureParser()
        let result = parser.executeEx("&name", collapseSpaces: true, resetOnFinish: true)
        XCTAssertEqual(result.status, .resolveError)
        XCTAssertEqual(result.output, "")
    }

    func testExecuteExUnclosedBlockStillSucceeds() {
        let parser = PureParser()
        let result = parser.executeEx("ok &[unterminated", collapseSpaces: false, resetOnFinish: true)
        XCTAssertEqual(result.status, .success)
        XCTAssertEqual(result.output, "ok &[unterminated")
        XCTAssertNil(result.errorOffset)
    }

    func testInactiveBlock() {
        let parser = PureParser()
        let output = parser.execute("Congrats! You saved it &[in folder '&folder'].", collapseSpaces: true, resetOnFinish: true)
        XCTAssertEqual(output, "Congrats! You saved it.")
    }

    func testComplexAlias() {
        let parser = PureParser()
        let formula = "&[Agent &creatorName ## You] changed reminder &[«&comment»] &[:target: for &[&targetName ## you]] on &date at &time"
        parser.assign(variable: "comment", value: "Check his payment")
        parser.assign(variable: "date", value: "today")
        parser.assign(variable: "time", value: "11:30 AM")
        parser.activate(alias: "target", true)
        let output = parser.execute(formula, collapseSpaces: true, resetOnFinish: true)
        XCTAssertEqual(output, "You changed reminder «Check his payment» for you on today at 11:30 AM")
    }

    func testUnicodeValue() {
        let parser = PureParser()
        parser.assign(variable: "greeting", value: "Привет")
        XCTAssertEqual(parser.execute("&greeting, world", collapseSpaces: true, resetOnFinish: true), "Привет, world")
    }

    func testCollapseSpaces() {
        let parser = PureParser()
        XCTAssertEqual(parser.execute("  padded  text  ", collapseSpaces: true, resetOnFinish: true), "padded text")
        XCTAssertEqual(parser.execute("  padded  text  ", collapseSpaces: false, resetOnFinish: true), "  padded  text  ")
    }

    func testResetAfterResolveError() {
        let parser = PureParser()
        parser.assign(variable: "x", value: "1")
        let failed = parser.executeEx("&missing", collapseSpaces: true, resetOnFinish: true)
        XCTAssertEqual(failed.status, .resolveError)
        let afterReset = parser.executeEx("&x", collapseSpaces: true, resetOnFinish: false)
        XCTAssertEqual(afterReset.status, .resolveError)
    }

    func testNestedBlockUnclosedStillSucceeds() {
        let parser = PureParser()
        let result = parser.executeEx("ok &[&[unclosed", collapseSpaces: false, resetOnFinish: true)
        XCTAssertEqual(result.status, .success)
        XCTAssertNil(result.errorOffset)
    }

    func testDigitFirstNotVariable() {
        let parser = PureParser()
        XCTAssertEqual(parser.execute("&1name", collapseSpaces: true, resetOnFinish: true), "&1name")
        parser.assign(variable: "name1", value: "Ada")
        XCTAssertEqual(parser.execute("&name1", collapseSpaces: true, resetOnFinish: true), "Ada")
    }

    func testCustomTokens() {
        let config = PureParserConfig(
            elementToken: "@",
            blockOpenerToken: "{",
            blockCloserToken: "}",
            separatorToken: "|",
            aliasToken: "~"
        )

        let parser = PureParser(config: config)
        parser.assign(variable: "name", value: "Ada")
        XCTAssertEqual(
            parser.execute("Hello @name @[{formal: Ms. @name ## @name}]", collapseSpaces: true, resetOnFinish: true),
            "Hello Ada @[{formal: Ms. Ada ## Ada}]"
        )
    }

    func testEscapeToken() {
        let config = PureParserConfig(
            elementToken: "&",
            blockOpenerToken: "[",
            blockCloserToken: "]",
            separatorToken: "##",
            aliasToken: ":",
            escapeToken: "\\"
        )

        let parser = PureParser(config: config)
        XCTAssertEqual(
            parser.execute("Literal \\& sign", collapseSpaces: true, resetOnFinish: true),
            "Literal & sign"
        )
    }

    func testReadmeCouponAliases() {
        let parser = PureParser()
        let formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]"

        XCTAssertEqual(parser.execute(formula, collapseSpaces: true, resetOnFinish: true), "You have")

        parser.activate(alias: "none", true)
        XCTAssertEqual(parser.execute(formula, collapseSpaces: true, resetOnFinish: true), "You have no coupons")

        parser.activate(alias: "one", true)
        XCTAssertEqual(parser.execute(formula, collapseSpaces: true, resetOnFinish: true), "You have one coupon")

        parser.assign(variable: "number", value: "12")
        XCTAssertEqual(parser.execute(formula, collapseSpaces: true, resetOnFinish: true), "You have 12 coupons")
    }

    func testReset() {
        let parser = PureParser()
        parser.assign(variable: "x", value: "1")
        XCTAssertEqual(parser.execute("value=&x", collapseSpaces: true, resetOnFinish: true), "value=1")

        parser.assign(variable: "x", value: "2")
        XCTAssertEqual(parser.execute("value=&x", collapseSpaces: true, resetOnFinish: false), "value=2")

        parser.reset()
        XCTAssertEqual(parser.execute("&[fallback ## &x]", collapseSpaces: true, resetOnFinish: true), "fallback")
    }
}

#if !canImport(ObjectiveC)
extension PureParserTests {
    static var allTests = [
        ("testRegressionPlain", testRegressionPlain),
        ("testRegressionVariable", testRegressionVariable),
        ("testExecuteExSuccess", testExecuteExSuccess),
        ("testExecuteExResolveError", testExecuteExResolveError),
        ("testExecuteExUnclosedBlockStillSucceeds", testExecuteExUnclosedBlockStillSucceeds),
        ("testInactiveBlock", testInactiveBlock),
        ("testComplexAlias", testComplexAlias),
        ("testUnicodeValue", testUnicodeValue),
        ("testCollapseSpaces", testCollapseSpaces),
        ("testResetAfterResolveError", testResetAfterResolveError),
        ("testNestedBlockUnclosedStillSucceeds", testNestedBlockUnclosedStillSucceeds),
        ("testDigitFirstNotVariable", testDigitFirstNotVariable),
        ("testCustomTokens", testCustomTokens),
        ("testEscapeToken", testEscapeToken),
        ("testReadmeCouponAliases", testReadmeCouponAliases),
        ("testReset", testReset),
    ]
}
#endif
