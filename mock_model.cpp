
// Mock model that returns a random summary
class MockModel : public Model {
public:
    string summarize(const std::string& input, const max_chars, const unsigned int seed) override {
        std::mt19937 gen(seed);
        std::vector<string> targets = {
            "faster deployments",
            "fewer failed deploys",
            "clearer rollback signals",
            "safer rollbacks"
        };
        std::vector<string> bottlenecks = {
            "flaky tests",
            "slow container pulls",
            "large images",
            "hardware limits"
        };
        vector<int> idxs = getTwoIndexes(targets.size(), seed);
        
        stringstream ss;
        ss << "Users want " << targets[idxs[0]] << " and " << targets[idxs[1]] << ". " << "Current pipeline bottlenecks are " << bottlenecks[idxs[0]] << " and " << bottlenecks[idxs[1]] << ".";
        if (ss.str().length() > max_chars) {
            ss.str().resize(max_chars);
        }
        return ss.str();
    }
private:
    vector<int> getTwoIndexes(int maxIdx, int seed) {
        std::mt19937 gen(seed);
        std::uniform_int_distribution<int> dis(0, maxIdx - 1);
        int target_index = dis(gen);
        if (target_index == maxIdx) {
            return {target_index, 0};
        } else {
            return {target_index, target_index + 1};
        }
    }
};
