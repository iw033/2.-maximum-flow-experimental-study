CXX ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -DNDEBUG
maxflow: src/main.cpp src/graph.hpp src/solvers.hpp
	$(CXX) $(CXXFLAGS) src/main.cpp -o maxflow
test: maxflow
	python3 scripts/test.py
bench: maxflow
	python3 scripts/bench.py data/synthetic/test --out results/synthetic.csv
	python3 scripts/analyze.py results/synthetic.csv
