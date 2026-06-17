package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlinx.coroutines.test.runTest

class PureParserWasmTests {
    @Test
    fun readmeCouponExample() = webTest {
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
    fun inactiveAliasFrameInMultiFrameBlock() = webTest {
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
    fun executeExResolveErrorReportsStatusAndOffset() = webTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val result = parser.executeEx("@name", collapseSpaces = true, resetOnFinish = true)

        assertEquals(PureParserStatus.ResolveError, result.status)
        assertEquals("", result.output)
        assertNotNull(result.errorOffset)
        assertTrue(result.errorOffset!! >= 0)
    }

    @Test
    fun resetOnFinishClearsStateForNextExecution() = webTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have @[:none: no coupons ## :one: one coupon ## @number coupons]"

        parser.activate(alias = "one", enabled = true)
        assertEquals("You have one coupon", parser.execute(formula, resetOnFinish = true))
        assertEquals("You have", parser.execute(formula, resetOnFinish = true))
    }

    @Test
    fun resetClearsStateForNextExecution() = webTest {
        val parser = PureParser(PureParserConfig.kotlin)
        val formula = "You have @[:none: no coupons ## :one: one coupon ## @number coupons]"

        parser.activate(alias = "one", enabled = true)
        assertEquals(
            "You have one coupon",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = false),
        )

        parser.reset()
        assertEquals("You have", parser.execute(formula, collapseSpaces = true, resetOnFinish = false))
    }

    @Test
    fun createDestroyCycleDoesNotCrash() = webTest {
        repeat(100) {
            val parser = PureParser(PureParserConfig.kotlin)
            parser.assign(variable = "name", value = "Ada")
            val result = parser.executeEx("Hello, @name", collapseSpaces = true, resetOnFinish = true)
            assertEquals(PureParserStatus.Success, result.status)
            parser.destroyForTest()
        }
    }

    @Test
    fun executeExSuccessHasNoErrorOffset() = webTest {
        val parser = PureParser(PureParserConfig.kotlin)
        parser.assign(variable = "name", value = "Stan")
        val result = parser.executeEx("Hello, @name", collapseSpaces = true, resetOnFinish = true)

        assertEquals(PureParserStatus.Success, result.status)
        assertEquals("Hello, Stan", result.output)
        assertNull(result.errorOffset)
    }
}

private fun webTest(block: suspend () -> Unit) = runTest {
    PureParserWeb.preload()
    block()
}
