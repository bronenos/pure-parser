package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

class PureParserIosTests {
    @Test
    fun readmeCouponExample() {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have @[:none: no coupons ## :one: one coupon ## @number coupons] @[:expiring: expiring on @date]"

        parser.activate(alias = "one", enabled = true)
        parser.activate(alias = "expiring", enabled = true)
        parser.assign(variable = "date", value = "11/11/19")

        assertEquals(
            "You have one coupon expiring on 11/11/19",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun inactiveAliasFrameInMultiFrameBlock() {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have @[:none: no coupons ## :one: one coupon ## @number coupons]"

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
    fun executeExResolveErrorReportsStatusAndOffset() {
        val parser = PureParser(PureParserConfig.kotlin)
        val result = parser.executeEx("@name", collapseSpaces = true, resetOnFinish = true)

        assertEquals(PureParserStatus.ResolveError, result.status)
        assertEquals("", result.output)
        assertNotNull(result.errorOffset)
        assertTrue(result.errorOffset!! >= 0)
    }

    @Test
    fun resetOnFinishClearsStateForNextExecution() {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have @[:none: no coupons ## :one: one coupon ## @number coupons]"

        parser.activate(alias = "one", enabled = true)
        assertEquals("You have one coupon", parser.execute(formula, resetOnFinish = true))
        assertEquals("You have", parser.execute(formula, resetOnFinish = true))
    }

    @Test
    fun regressionVariableMatchesSwift() {
        val parser = PureParser(PureParserConfig.standard)
        parser.assign(variable = "name", value = "Stan")
        assertEquals(
            "Hello, Stan",
            parser.execute("Hello, \$name", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun inactiveBlockMatchesSwift() {
        val parser = PureParser(PureParserConfig.standard)
        val output = parser.execute(
            "Congrats! You saved it \$[in folder '\$folder'].",
            collapseSpaces = true,
            resetOnFinish = true,
        )
        assertEquals("Congrats! You saved it.", output)
    }

    @Test
    fun unicodeValueMatchesSwift() {
        val parser = PureParser(PureParserConfig.standard)
        parser.assign(variable = "greeting", value = "Привет")
        assertEquals(
            "Привет, world",
            parser.execute("\$greeting, world", collapseSpaces = true, resetOnFinish = true),
        )
    }

    @Test
    fun executeExSuccessHasNoErrorOffset() {
        val parser = PureParser(PureParserConfig.kotlin)
        parser.assign(variable = "name", value = "Stan")
        val result = parser.executeEx("Hello, @name", collapseSpaces = true, resetOnFinish = true)

        assertEquals(PureParserStatus.Success, result.status)
        assertEquals("Hello, Stan", result.output)
        assertNull(result.errorOffset)
    }
}
