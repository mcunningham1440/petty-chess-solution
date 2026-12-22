CXX ?= c++
CXXFLAGS ?= -O3 -std=c++20 -pthread
SEARCH_FLAGS = $(CXXFLAGS) -DWIDTH=5 -Itb
TABLE_FLAGS = $(SEARCH_FLAGS) -DUSE_TB -DFULL6
HEADERS = src/chess.h src/common.h src/shared.h src/worker.h
TABLE_HEADERS = $(HEADERS) tb/tb6.h

.PHONY: verify search tablebase
verify:
	sh verify.sh
search: bin/pn bin/farm bin/front bin/merge bin/line
# The tablebase targets are needed only for rediscovery experiments.
tablebase: bin/build6 bin/farm6 bin/front6 bin/batch bin/expand bin/probe

bin:
	mkdir -p bin
bin/%: src/%.cpp $(HEADERS) | bin
	$(CXX) $(SEARCH_FLAGS) $< -o $@
bin/front: src/front.cpp src/atlas.cpp $(HEADERS) | bin
	$(CXX) $(SEARCH_FLAGS) $< -o $@
bin/build6: tb/build6.cpp $(TABLE_HEADERS) | bin
	$(CXX) $(SEARCH_FLAGS) $< -o $@
bin/farm6: src/farm.cpp $(TABLE_HEADERS) | bin
	$(CXX) $(TABLE_FLAGS) $< -o $@
bin/front6: src/front.cpp src/atlas.cpp $(TABLE_HEADERS) | bin
	$(CXX) $(TABLE_FLAGS) $< -o $@
bin/batch: src/batch.cpp src/expand.cpp $(TABLE_HEADERS) | bin
	$(CXX) $(TABLE_FLAGS) $< -o $@
bin/expand: src/expand.cpp $(TABLE_HEADERS) | bin
	$(CXX) $(TABLE_FLAGS) $< -o $@
bin/probe: src/probe.cpp $(TABLE_HEADERS) | bin
	$(CXX) $(TABLE_FLAGS) $< -o $@

bin/check: src/check.cpp | bin
	$(CXX) $(CXXFLAGS) $< -o $@
bin/pack: src/pack.cpp src/check.cpp | bin
	$(CXX) $(CXXFLAGS) $< -o $@
