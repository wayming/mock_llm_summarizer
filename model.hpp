#include <string>
#include <vector>

using namespace std;

class Model {
    public:
        virtual pair<string, bool> summarize(const string& input, const int max_chars, const unsigned int seed) = 0;
};

// Mock model that returns a random summary
class MockModel : public Model {
public:
    pair<string, bool> summarize(const string& input, const int max_chars, const unsigned int seed) override;
    vector<int> getTwoIndexes(int max_idx, int seed);
};