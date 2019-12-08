COMPILE=g++ -std=c++17
ARCHIVE=ar rvs

cpp_compile: bin_dir PureScanner.o PureParser.o
	$(ARCHIVE) bin/PureParser.a bin/PureScanner.o bin/PureParser.o

cpp_lib: cpp_compile bin_clean

cpp_run: cpp_compile PureParserExamples.o bin_clean
	bin/PureParserExamples

c_compile: bin_dir cpp_lib pure_parser.o
	$(ARCHIVE) bin/pure_parser.a bin/PureParser.a bin/pure_parser.o

c_lib: c_compile bin_clean

c_run: cpp_compile c_compile pure_parser_examples.o bin_clean
	bin/pure_parser_examples

bin_dir:
	mkdir -p bin

bin_clean:
	rm bin/*.o

PureScanner.o:
	$(COMPILE) -c cpp_src/PureScanner.cpp -o bin/PureScanner.o

PureParser.o:
	$(COMPILE) -c cpp_src/PureParser.cpp -o bin/PureParser.o

PureParserExamples.o: PureScanner.o PureParser.o
	$(COMPILE) bin/PureParser.a cpp_src/PureParserExamples.cpp -o bin/PureParserExamples

pure_parser.o:
	$(COMPILE) -c c_wrapper/pure_parser.cpp -o bin/pure_parser.o

pure_parser_examples.o: pure_parser.o
	$(COMPILE) bin/PureParser.a bin/pure_parser.o c_wrapper/pure_parser_examples.c -o bin/pure_parser_examples
