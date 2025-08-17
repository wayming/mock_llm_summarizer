#include <algorithm>
#include <cctype>
#include <string>

using namespace std;
class FeedbackNormalizer {
public:
    string normalize(const string& text) {
        string result = tolower(text);
        result.erase(remove_if(result.begin(), result.end(), [](unsigned char c) { return !isalnum(c); }), result.end());
        return result;
    }
};