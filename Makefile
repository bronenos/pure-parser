COMPILE=clang++ -std=c++17
CC=clang
ARCHIVE=ar rvs
DIR=build
ASAN_FLAGS=-fsanitize=undefined -fno-omit-frame-pointer

cpp_lib: PureParser.a
	make cpp_compile
	make dir_clean

cpp_run: PureParserExamples
	$(DIR)/PureParserExamples
	make dir_clean

c_lib: pure_parser.a
	make c_compile
	make dir_clean

c_run: pure_parser_examples
	$(DIR)/pure_parser_examples
	make dir_clean

swift_run:
	swift run

test_cpp: PureParserTests
	$(DIR)/PureParserTests

test_c: pure_parser_tests
	$(DIR)/pure_parser_tests

test_swift:
	swift test

test: test_cpp test_c test_swift

asan: PureParserTests_asan
	$(DIR)/PureParserTests_asan

dir_create:
	mkdir -p $(DIR)

dir_clean:
	rm -f $(DIR)/*.o

cpp_compile: PureParser.a
	cp cpp_src/PureParser.hpp $(DIR)

PureScanner.o: dir_create
	$(COMPILE) -c cpp_src/PureScanner.cpp -o $(DIR)/PureScanner.o

PureParser.o: dir_create
	$(COMPILE) -c cpp_src/PureParser.cpp -o $(DIR)/PureParser.o

PureParser.a: dir_create PureScanner.o PureParser.o
	$(ARCHIVE) $(DIR)/PureParser.a $(DIR)/PureScanner.o $(DIR)/PureParser.o

PureParserExamples: dir_create PureScanner.o PureParser.o
	$(COMPILE) $(DIR)/PureScanner.o $(DIR)/PureParser.o cpp_src/PureParserExamples.cpp -o $(DIR)/PureParserExamples

PureParserTests: dir_create PureScanner.o PureParser.o
	$(COMPILE) $(DIR)/PureScanner.o $(DIR)/PureParser.o tests/cpp/PureParserTests.cpp -o $(DIR)/PureParserTests

PureParserTests_asan: dir_create
	$(COMPILE) $(ASAN_FLAGS) -c cpp_src/PureScanner.cpp -o $(DIR)/PureScanner.o
	$(COMPILE) $(ASAN_FLAGS) -c cpp_src/PureParser.cpp -o $(DIR)/PureParser.o
	$(COMPILE) $(ASAN_FLAGS) $(DIR)/PureScanner.o $(DIR)/PureParser.o tests/cpp/PureParserTests.cpp -o $(DIR)/PureParserTests_asan

c_compile: pure_parser.a
	cp c_wrapper/pure_parser.h $(DIR)

pure_parser.o: dir_create
	$(COMPILE) -c c_wrapper/pure_parser.cpp -o $(DIR)/pure_parser.o

pure_parser.a: dir_create PureScanner.o PureParser.o pure_parser.o
	$(ARCHIVE) $(DIR)/pure_parser.a $(DIR)/PureScanner.o $(DIR)/PureParser.o $(DIR)/pure_parser.o

pure_parser_examples: dir_create PureScanner.o PureParser.o pure_parser.o
	$(COMPILE) $(DIR)/PureScanner.o $(DIR)/PureParser.o $(DIR)/pure_parser.o c_wrapper/pure_parser_examples.c -o $(DIR)/pure_parser_examples

pure_parser_tests: dir_create PureScanner.o PureParser.o pure_parser.o
	$(CC) $(DIR)/PureScanner.o $(DIR)/PureParser.o $(DIR)/pure_parser.o tests/c/pure_parser_tests.c -o $(DIR)/pure_parser_tests -lstdc++
