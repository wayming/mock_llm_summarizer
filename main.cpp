#include "model.hpp"
#include "mock_model.hpp"
#include <fstream>
#include <iostream>

using namespace std;

void usage() {
    cout << "Usage: ./main " << endl;
    cout << "    --input <file> " << endl;
    cout << "    --strategy <single|majority|self_consistency> " << endl;
    cout << "    --samples <N> " << endl;
    cout << "    --seed <uint> " << endl;
    cout << "    --max-chars <int> " << endl;
    cout << "    --timeout-ms <int>" << endl;
    exit(1);
}

class Summarizer {
public:
    Summarizer(unique_ptr<Model> model, unique_ptr<FeedbackStrategy> strategy, int samples, unsigned int seed, int max_chars, int timeout_ms) {
        this->model = model;
        this->strategy = strategy;
        this->samples = samples;
        this->seed = seed;
        this->max_chars = max_chars;
        this->timeout_ms = timeout_ms;
    }
    string summarize(const std::string& input) {
        vector<string> summaries;
        for (int i = 0; i < samples; i++) {
            summaries.push_back(model->summarize(input, max_chars, seed));
        }
        return strategy->summarize(summaries, max_chars, seed);
    }
private:
    Model* model;
    FeedbackStrategy* strategy;
    int samples;
    unsigned int seed;
    int max_chars;
    int timeout_ms;
};
int main(int argc, char** argv) {
    string input_file;
    string strategy = "single";
    int samples = 1;
    unsigned int seed = 0;
    int max_chars = 100;
    int timeout_ms = 1000;
    string input;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--input") == 0) {
            input_file = argv[i + 1];
        } else if (strcmp(argv[i], "--strategy") == 0) {
            strategy = argv[i + 1];
        } else if (strcmp(argv[i], "--samples") == 0) {
            samples = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--seed") == 0) {
            seed = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--max-chars") == 0) {
            max_chars = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--timeout-ms") == 0) {
            timeout_ms = atoi(argv[i + 1]);
        } else {
            usage();
        }
    }
    
    try {
        input = readFile(input_file);
    } catch (const std::exception& e) {
        cout << "Error: " << e.what() << endl;
        return 1;
    }

    time_t start = time(nullptr);
    Summarizer summarizer(unique_ptr<Model>(new MockModel()), unique_ptr<FeedbackStrategy>(new MajorityStrategy()), samples, seed, max_chars, timeout_ms);
    string summary = summarizer.summarize(input);
    time_t end = time(nullptr);

    json result;
    result["summary"] = summary;
    result["time"] = end - start;
    cout << result.dump() << endl;
    return 0;
}