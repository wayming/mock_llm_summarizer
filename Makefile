all:
	g++ -std=gnu++17 -O2 -pthread -o summarize main.cpp mock_model.cpp