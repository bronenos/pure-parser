package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals

/** iOS-only smoke; shared contract lives in [PureParserTests] (commonTest). */
class PureParserIosTests {
    @Test
    fun iosSmokeReadmeCoupon() = runParserTest {
        val parser = PureParser(PureParserConfig.standard)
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
}
