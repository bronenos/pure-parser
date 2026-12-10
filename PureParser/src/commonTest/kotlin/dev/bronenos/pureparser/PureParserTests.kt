package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * Cross-platform behavioral contract ported from [tests/swift/PureParserTests.swift].
 *
 * Formulas use [PureParserConfig.kotlin] (`&` element token) unless a test needs custom tokens.
 */
class PureParserTests {
    @Test
    fun regressionPlain() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        assertEquals(
            "Hello world",
            parser.execute("Hello world", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun regressionVariable() = runParserTest {
        assertEquals(PureParserConfig.standard, PureParserConfig.kotlin)
        val parser = PureParser()
        parser.assign(variable = "name", value = "Stan")
        assertEquals(
            "Hello, Stan",
            parser.execute("Hello, &name", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun executeExSuccess() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        parser.assign(variable = "name", value = "Stan")
        val result = parser.executeEx("Hello, &name", collapseSpaces = true, resetOnFinish = true)
        assertEquals(PureParserStatus.Success, result.status)
        assertEquals("Hello, Stan", result.output)
        assertNull(result.errorOffset)
    }

    @Test
    fun executeExResolveError() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val result = parser.executeEx("&name", collapseSpaces = true, resetOnFinish = true)
        assertEquals(PureParserStatus.ResolveError, result.status)
        assertEquals("", result.output)
    }

    @Test
    fun executeExUnclosedBlockStillSucceeds() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val result = parser.executeEx("ok &[unterminated", collapseSpaces = false, resetOnFinish = true)
        assertEquals(PureParserStatus.Success, result.status)
        assertEquals("ok &[unterminated", result.output)
        assertNull(result.errorOffset)
    }

    @Test
    fun inactiveBlock() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val output = parser.execute(
            "Congrats! You saved it &[in folder '&folder'].",
            collapseSpaces = true,
            resetOnFinish = true,
        )
        assertEquals("Congrats! You saved it.", output)
    }

    @Test
    fun complexAlias() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula =
            "&[Agent &creatorName ## You] changed reminder &comment &[:target: for &[&targetName ## you]] on &date at &time"
        parser.assign(variable = "comment", value = "Check his payment")
        parser.assign(variable = "date", value = "today")
        parser.assign(variable = "time", value = "11:30 AM")
        parser.activate(alias = "target", enabled = true)
        val output = parser.execute(formula, collapseSpaces = true, resetOnFinish = true)
        assertEquals(
            "You changed reminder Check his payment for you on today at 11:30 AM",
            output,
        )
    }

    @Test
    fun unicodeValue() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        parser.assign(variable = "greeting", value = "Привет")
        assertEquals(
            "Привет, world",
            parser.execute("&greeting, world", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun collapseSpaces() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        assertEquals(
            "padded text",
            parser.execute("  padded  text  ", collapseSpaces = true, resetOnFinish = true),
        )
        assertEquals(
            "  padded  text  ",
            parser.execute("  padded  text  ", collapseSpaces = false, resetOnFinish = true),
        )
    }

    @Test
    fun resetAfterResolveError() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        parser.assign(variable = "x", value = "1")
        val failed = parser.executeEx("&missing", collapseSpaces = true, resetOnFinish = true)
        assertEquals(PureParserStatus.ResolveError, failed.status)
        val afterReset = parser.executeEx("&x", collapseSpaces = true, resetOnFinish = false)
        assertEquals(PureParserStatus.ResolveError, afterReset.status)
    }

    @Test
    fun nestedBlockUnclosedStillSucceeds() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val result = parser.executeEx("ok &[&[unclosed", collapseSpaces = false, resetOnFinish = true)
        assertEquals(PureParserStatus.Success, result.status)
        assertNull(result.errorOffset)
    }

    @Test
    fun digitFirstNotVariable() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        assertEquals(
            "&1name",
            parser.execute("&1name", collapseSpaces = true, resetOnFinish = true),
        )
        parser.assign(variable = "name1", value = "Ada")
        assertEquals(
            "Ada",
            parser.execute("&name1", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun customTokens() = runParserTest {
        val config = PureParserConfig(
            elementToken = "%",
            blockOpenerToken = "<",
            blockCloserToken = ">",
            separatorToken = "/",
            aliasToken = "~",
        )
        val parser = PureParser(config)
        assertEquals(
            "Visit Paris",
            parser.execute(
                "Visit %<%missing / Paris>",
                collapseSpaces = true,
                resetOnFinish = true,
            ),
        )
    }

    @Test
    fun escapeToken() = runParserTest {
        val config = PureParserConfig(
            elementToken = "$",
            blockOpenerToken = "[",
            blockCloserToken = "]",
            separatorToken = "##",
            aliasToken = ":",
            escapeToken = "\\",
        )
        val parser = PureParser(config)
        assertEquals(
            "Literal $ sign",
            parser.execute("Literal \\$ sign", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun readmeCouponAliases() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]"

        assertEquals(
            "You have",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )

        parser.activate(alias = "none", enabled = true)
        assertEquals(
            "You have no coupons",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )

        parser.activate(alias = "one", enabled = true)
        assertEquals(
            "You have one coupon",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )

        parser.assign(variable = "number", value = "12")
        assertEquals(
            "You have 12 coupons",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun reset() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        parser.assign(variable = "x", value = "1")
        assertEquals(
            "value=1",
            parser.execute("value=&x", collapseSpaces = true, resetOnFinish = true),
        )

        parser.assign(variable = "x", value = "2")
        assertEquals(
            "value=2",
            parser.execute("value=&x", collapseSpaces = true, resetOnFinish = false),
        )

        parser.reset()
        assertEquals(
            "fallback",
            parser.execute("&[fallback ## &x]", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun executeExResolveErrorReportsOffset() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val result = parser.executeEx("&name", collapseSpaces = true, resetOnFinish = true)
        assertEquals(PureParserStatus.ResolveError, result.status)
        assertNotNull(result.errorOffset)
        assertTrue(result.errorOffset!! >= 0)
    }

    @Test
    fun resetOnFinishClearsStateForNextExecution() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]"

        parser.activate(alias = "one", enabled = true)
        assertEquals("You have one coupon", parser.execute(formula, resetOnFinish = true))
        assertEquals("You have", parser.execute(formula, resetOnFinish = true))
    }

    @Test
    fun readmeCouponExample() = runParserTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula =
            "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]"

        parser.activate(alias = "one", enabled = true)
        parser.activate(alias = "expiring", enabled = true)
        parser.assign(variable = "date", value = "11/11/19")

        assertEquals(
            "You have one coupon expiring on 11/11/19",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun createDestroyCycleDoesNotCrash() = runParserTest {
        repeat(100) {
            val parser = PureParser(PureParserConfig.kotlin)
            parser.assign(variable = "name", value = "Ada")
            val result = parser.executeEx("Hello, &name", collapseSpaces = true, resetOnFinish = true)
            assertEquals(PureParserStatus.Success, result.status)
            parser.destroyForTest()
        }
    }
}
