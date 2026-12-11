import dev.bronenos.pureparser.*

suspend fun main() {
    PureParserWeb.preload()
    val parser = PureParser(PureParserConfig.standard)
    parser.assign("comment", "R&D")
    val result = parser.executeEx("Задача &[«&comment»]", false, false)
    check(result.status == PureParserStatus.Success) { result.status }
    check(result.output == "Задача «R&D»") { result.output }
    println("PASS: ${result.output}")
}
