package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

class PureParserJvmTests {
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
    fun resetClearsStateForNextExecution() {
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
    fun createDestroyCycleDoesNotCrash() {
        repeat(100) {
            val parser = PureParser(PureParserConfig.kotlin)
            parser.assign(variable = "name", value = "Ada")
            val result = parser.executeEx("Hello, @name", collapseSpaces = true, resetOnFinish = true)
            assertEquals(PureParserStatus.Success, result.status)
            parser.destroyForTest()
        }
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

    @Test
    fun nativeLibraryLoadsFromClasspathWithoutJavaLibraryPath() {
        val original = System.getProperty("java.library.path")
        try {
            System.setProperty("java.library.path", "")
            val parser = PureParser(PureParserConfig.kotlin)
            parser.assign(variable = "name", value = "JVM")
            assertEquals(
                "Hello, JVM",
                parser.execute("Hello, @name", collapseSpaces = true, resetOnFinish = true),
            )
        } finally {
            if (original != null) {
                System.setProperty("java.library.path", original)
            } else {
                System.clearProperty("java.library.path")
            }
        }
    }
}
