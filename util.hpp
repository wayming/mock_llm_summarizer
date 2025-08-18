#if !defined(UTIL_H)
#define UTIL_H

#include <algorithm>
#include <cctype>
#include <string>
#include <sstream>
#include <locale>
#include <algorithm>
#include <map>

using namespace std;

class FeedbackNormalizer {
public:
    string normalize(const string& text) {
        string result = text;
        std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });
        result.erase(remove_if(result.begin(), result.end(), [](unsigned char c) { return !isalnum(c); }), result.end());
        return result;
    }
};

string ToJson(const map<string, string>& fields) {
    std::stringstream ss;
    ss << "{";
    auto first = true;
    for (const auto& field : fields) {
        if (!first) {
            ss << ", ";
        }
        ss << "\"" << field.first << "\": \"" << field.second << "\"";
        first = false;
    }
    ss << "}";
    return ss.str();
}
#endif
