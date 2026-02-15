mate: main.cpp
	g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp -o mate

clean:
	@rm -f mate

.PHONY: clean
