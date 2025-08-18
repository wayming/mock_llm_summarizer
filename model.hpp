#include <string>
#include <vector>
#include <memory>

using namespace std;

class Model {
    public:
        virtual pair<string, bool> summarize(const string& input, const int max_chars, const unsigned int seed) = 0;
        virtual unique_ptr<Model> clone() = 0;
};

// Mock model that returns a random summary
class MockModel : public Model {
public:
    pair<string, bool> summarize(const string& input, const int max_chars, const unsigned int seed) override;
    vector<int> getTwoIndexes(int max_idx, int seed);
    unique_ptr<Model> clone() override {
        return unique_ptr<Model>(new MockModel());
    }
};