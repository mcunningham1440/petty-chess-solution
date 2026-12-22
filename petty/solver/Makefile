CXX ?= c++
CXXFLAGS ?= -O3 -std=c++20
HEADERS = sieve.h hold.h solve.h leaf.h ../verifier/src/chess.h
TABLES = ../verifier/assistant3/run2

search: search.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -I../verifier/src $< -o $@ $(LDFLAGS)

search-tables: search.cpp $(HEADERS) $(TABLES)/tb.h $(TABLES)/zero.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DWITH_TABLES -I../verifier/src -I$(TABLES) $< -o $@ $(LDFLAGS) -lzstd

DENSE = $(TABLES)/dense6.cpp
MAIL = ../verifier/assistant1/run2
WAVE = ../verifier/phase4/wave
FLAGS = $(CPPFLAGS) $(CXXFLAGS) -I../verifier/src -I$(TABLES) -I$(MAIL)

encode mailbox: tape.cpp $(MAIL)/mailbox.h $(DENSE) $(TABLES)/tb.h $(TABLES)/zero.h ../verifier/src/chess.h
	$(CXX) $(FLAGS) $(if $(filter encode,$@),-DPRODUCE) tape.cpp $(DENSE) -o $@ $(LDFLAGS) -lzstd

bitboard: $(WAVE)/portable.cpp $(DENSE) $(TABLES)/tb.h $(TABLES)/zero.h ../verifier/src/chess.h
	$(CXX) $(FLAGS) $< $(DENSE) -o $@ $(LDFLAGS) -lzstd

.PHONY: example
example: search encode mailbox bitboard
	sh example.sh
