all:
	g++ -g -std=gnu++17 -O0 -pthread -o summarize main.cpp mock_model.cpp