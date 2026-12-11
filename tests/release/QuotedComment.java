import dev.bronenos.pureparser.*;

// Java 17 source launcher: java -cp "$RELEASE_JAR:$KOTLIN_STDLIB" tests/release/QuotedComment.java
class QuotedComment {
    record Case(String template, String value, String expected) {}

    public static void main(String[] args) {
        String value = "Проверка", block = "&[«&comment»]";
        int failures = 0;
        System.out.println(PureParser.class.getProtectionDomain().getCodeSource().getLocation());
        for (Case c : new Case[]{
                new Case("&comment", value, value), new Case("«&comment»", value, "«Проверка»"),
                new Case(block, value, "«Проверка»"), new Case("&[\"&comment\"]", value, "\"Проверка\""),
                new Case("&[«&comment »]", value, "«Проверка »"), new Case(block, "R&D", "«R&D»"),
                new Case(block, null, ""), new Case(block, "", ""), new Case(block, " ", "« »"),
                new Case("&[«&comment» ## fallback]", "", "fallback"), new Case("&comment", "", ""),
                new Case("&[outer &[«&comment»]]", "", "outer"),
                new Case("&[".repeat(255) + block + "]".repeat(255), "", "")}) {
            PureParser parser = new PureParser(PureParserConfig.Companion.getKotlin());
            parser.assign("comment", c.value);
            PureParserResult r = parser.executeEx(c.template, true, true);
            System.out.printf("%s value=<%s> %s output=<%s> offset=%s%n", c.template, c.value,
                    r.getStatus(), r.getOutput(), r.getErrorOffset());
            if (r.getStatus() != PureParserStatus.Success || !c.expected.equals(r.getOutput()) || r.getErrorOffset() != null) failures++;
        }
        if (failures != 0) throw new AssertionError(failures + " release regression case(s) failed");
    }
}
