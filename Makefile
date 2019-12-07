build_cpp:
	mkdir -p bin
	g++ -std=c++17 -c cpp_src/PureScanner.cpp -o bin/PureScanner.o
	g++ -std=c++17 -c cpp_src/PureParser.cpp -o bin/PureParser.o
	ar rvs bin/PureParser.a bin/PureScanner.o bin/PureParser.o
	rm bin/PureScanner.o bin/PureParser.o

build_c:
	mkdir -p bin
	g++ -std=c++17 -c c_wrapper/pure_parser.cpp -o bin/pure_parser.o
	ar rvs bin/pure_parser.a bin/pure_parser.o
	rm bin/pure_parser.o

test_cpp:
	mkdir -p bin
	g++ -std=c++17 cpp_src/PureScanner.cpp cpp_src/PureParser.cpp cpp_src/PureParserExamples.cpp -o bin/PureParserExamples.o
	bin/PureParserExamples.o
	rm bin/PureParsetExamples.o
