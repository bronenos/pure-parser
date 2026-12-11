package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals

/** Android-only tests; shared contract lives in [PureParserTests] (commonTest). */
class PureParserAndroidTests {
    @Test
    fun resetClearsStateForNextExecution() = runParserTest {
        val parser = PureParser(PureParserConfig.standard)
        val formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]"

        parser.activate(alias = "one", enabled = true)
        assertEquals(
            "You have one coupon",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = false),
        )

        parser.reset()
        assertEquals(
            "You have",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = false),
        )
    }
}
