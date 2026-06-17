package dev.bronenos.pureparser

import dev.bronenos.pureparser.cinterop.pure_parser_assign_var
import dev.bronenos.pureparser.cinterop.pure_parser_destroy
import dev.bronenos.pureparser.cinterop.pure_parser_discard_alias
import dev.bronenos.pureparser.cinterop.pure_parser_discard_var
import dev.bronenos.pureparser.cinterop.pure_parser_enable_alias
import dev.bronenos.pureparser.cinterop.pure_parser_execute_ex
import dev.bronenos.pureparser.cinterop.pure_parser_init
import dev.bronenos.pureparser.cinterop.pure_parser_reset
import dev.bronenos.pureparser.cinterop.pure_parser_status_t
import dev.bronenos.pureparser.cinterop.pure_parser_t
import dev.bronenos.pureparser.cinterop.pure_result_free
import dev.bronenos.pureparser.cinterop.pure_result_t
import kotlinx.cinterop.Arena
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.alloc
import kotlinx.cinterop.memScoped
import kotlinx.cinterop.ptr
import kotlinx.cinterop.toKString
import kotlin.experimental.ExperimentalNativeApi
import kotlin.native.ref.createCleaner

@OptIn(ExperimentalForeignApi::class, ExperimentalNativeApi::class)
actual class PureParser actual constructor(
    config: PureParserConfig,
) {
    private val arena = Arena()
    private val parser = arena.alloc<pure_parser_t>()
    private val configBacking = ConfigCStringBacking(config)
    private val lifecycle = ParserLifecycle(parser, configBacking, arena)

    init {
        configBacking.withConfig { configPointer ->
            pure_parser_init(parser.ptr, configPointer)
        }

        createCleaner(lifecycle) {
            it.destroy()
        }
    }

    actual fun assign(variable: String, value: String?) {
        if (value == null) {
            pure_parser_discard_var(parser.ptr, variable)
        }
        else {
            pure_parser_assign_var(parser.ptr, variable, value)
        }
    }

    actual fun activate(alias: String, enabled: Boolean) {
        if (enabled) {
            pure_parser_enable_alias(parser.ptr, alias)
        }
        else {
            pure_parser_discard_alias(parser.ptr, alias)
        }
    }

    actual fun reset() {
        pure_parser_reset(parser.ptr)
    }

    actual fun execute(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): String {
        return executeEx(formula, collapseSpaces, resetOnFinish).output
    }

    actual fun executeEx(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        return memScoped {
            val result = alloc<pure_result_t>()

            pure_parser_execute_ex(
                parser = parser.ptr,
                formula = formula,
                collapse_spaces = collapseSpaces,
                reset_on_finish = resetOnFinish,
                result = result.ptr,
            )

            result.toPureParserResult().also {
                pure_result_free(result.ptr)
            }
        }
    }

    internal fun destroyForTest() {
        lifecycle.destroy()
    }
}

@OptIn(ExperimentalForeignApi::class)
private class ParserLifecycle(
    private val parser: pure_parser_t,
    private val configBacking: ConfigCStringBacking,
    private val arena: Arena,
) {
    fun destroy() {
        pure_parser_destroy(parser.ptr)
        configBacking.dispose()
        arena.clear()
    }
}

@OptIn(ExperimentalForeignApi::class)
private fun pure_result_t.toPureParserResult(): PureParserResult {
    val mappedStatus = this.status.toPureParserStatus()
    val outputText = output?.toKString().orEmpty()
    val hasOffset = mappedStatus == PureParserStatus.ParseError || mappedStatus == PureParserStatus.ResolveError
    val errorOffset = if (hasOffset) error_offset.toInt() else null

    return PureParserResult(
        status = mappedStatus,
        output = outputText,
        errorOffset = errorOffset,
    )
}

@OptIn(ExperimentalForeignApi::class)
private fun pure_parser_status_t.toPureParserStatus(): PureParserStatus {
    return when (this) {
        pure_parser_status_t.PURE_PARSER_STATUS_SUCCESS -> PureParserStatus.Success
        pure_parser_status_t.PURE_PARSER_STATUS_ERR_PARSE -> PureParserStatus.ParseError
        pure_parser_status_t.PURE_PARSER_STATUS_ERR_RESOLVE -> PureParserStatus.ResolveError
        else -> PureParserStatus.InvalidInput
    }
}
