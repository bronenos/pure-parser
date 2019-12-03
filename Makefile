build_cpp:
	g++ -std=c++17 -c cpp_src/PureParser.cpp -o PureParser.o
	ar rvs PureParser.a PureParser.o
	rm PureParser.o
