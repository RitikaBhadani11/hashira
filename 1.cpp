#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include "json.hpp"

class BigInt {
public:
    std::string value;

    BigInt(long long num = 0) : value(std::to_string(num)) {}
    BigInt(const std::string& str) : value(str) {}

    static BigInt from_base_n(const std::string& str, int base) {
        BigInt result("0");
        BigInt power("1");
        for (int i = str.length() - 1; i >= 0; --i) {
            int digit;
            if (str[i] >= '0' && str[i] <= '9') {
                digit = str[i] - '0';
            } else {
                digit = tolower(str[i]) - 'a' + 10;
            }
            if (digit >= base) {
                return BigInt("0"); 
            }
            BigInt term = power * BigInt(digit);
            result = result + term;
            power = power * BigInt(base);
        }
        return result;
    }

    BigInt operator+(const BigInt& other) const {
        std::string res = "";
        std::string s1 = this->value;
        std::string s2 = other.value;
        std::reverse(s1.begin(), s1.end());
        std::reverse(s2.begin(), s2.end());
        int carry = 0;
        int i = 0;
        for (; i < s1.length() || i < s2.length(); ++i) {
            int d1 = (i < s1.length()) ? (s1[i] - '0') : 0;
            int d2 = (i < s2.length()) ? (s2[i] - '0') : 0;
            int sum = d1 + d2 + carry;
            res += (sum % 10) + '0';
            carry = sum / 10;
        }
        if (carry) {
            res += carry + '0';
        }
        std::reverse(res.begin(), res.end());
        return BigInt(res);
    }

    BigInt operator*(const BigInt& other) const {
        BigInt result("0");
        std::string s1 = this->value;
        std::string s2 = other.value;
        std::reverse(s1.begin(), s1.end());
        std::reverse(s2.begin(), s2.end());
        for (int i = 0; i < s2.length(); ++i) {
            int digit2 = s2[i] - '0';
            std::string temp_res = "";
            int carry = 0;
            for (int j = 0; j < s1.length(); ++j) {
                int digit1 = s1[j] - '0';
                long long product = (long long)digit1 * digit2 + carry;
                temp_res += (product % 10) + '0';
                carry = product / 10;
            }
            if (carry) {
                temp_res += carry + '0';
            }
            std::reverse(temp_res.begin(), temp_res.end());
            for (int k = 0; k < i; ++k) {
                temp_res += '0';
            }
            result = result + BigInt(temp_res);
        }
        return result;
    }

    BigInt operator/(const BigInt& other) const {
        if (other.value == "0") {
            throw std::invalid_argument("Division by zero");
        }
        BigInt temp = *this;
        BigInt result("0");
        while(temp.value.length() > other.value.length() || (temp.value.length() == other.value.length() && temp.value >= other.value)) {
            temp = temp - other;
            result = result + BigInt("1");
        }
        return result;
    }

    BigInt operator-(const BigInt& other) const {
        std::string res = "";
        std::string s1 = this->value;
        std::string s2 = other.value;
        std::reverse(s1.begin(), s1.end());
        std::reverse(s2.begin(), s2.end());
        int borrow = 0;
        int i = 0;
        for (; i < s2.length(); ++i) {
            int d1 = (s1[i] - '0');
            int d2 = (s2[i] - '0') + borrow;
            if (d1 < d2) {
                d1 += 10;
                borrow = 1;
            } else {
                borrow = 0;
            }
            res += (d1 - d2) + '0';
        }
        while (i < s1.length()) {
            int d1 = (s1[i] - '0') - borrow;
            if (d1 < 0) {
                d1 += 10;
                borrow = 1;
            } else {
                borrow = 0;
            }
            res += d1 + '0';
            i++;
        }
        std::reverse(res.begin(), res.end());
        size_t first_digit = res.find_first_not_of('0');
        if (std::string::npos == first_digit) {
            return BigInt("0");
        }
        return BigInt(res.substr(first_digit));
    }
    
    std::string to_string() const { return value; }
};

nlohmann::json readJsonFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filename);
    }
    nlohmann::json j;
    file >> j;
    return j;
}

int main() {
    nlohmann::json j;
    try {
        j = readJsonFromFile("testcase.json");
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    int n = j["keys"]["n"];
    int k = j["keys"]["k"];

    std::vector<std::pair<int, BigInt>> points;
    for (int i = 1; i <= n; ++i) {
        std::string x_str = std::to_string(i);
        if (j.contains(x_str)) {
            int x = std::stoi(x_str);
            std::string y_value_str = j[x_str]["value"];
            int base = std::stoi(j[x_str]["base"].get<std::string>());
            BigInt y = BigInt::from_base_n(y_value_str, base);
            points.push_back({x, y});
        }
    }

    BigInt constant_term("0");
    for (int i = 0; i < k; ++i) {
        int xi = points[i].first;
        BigInt yi = points[i].second;

        BigInt numerator("1");
        BigInt denominator("1");

        for (int j = 0; j < k; ++j) {
            if (i != j) {
                int xj = points[j].first;
                numerator = numerator * BigInt(-xj);
                denominator = denominator * BigInt(xi - xj);
            }
        }
        
        BigInt term = (yi * numerator) / denominator;
        constant_term = constant_term + term;
    }

    std::cout << "The constant term (secret) is: " << constant_term.to_string() << std::endl;

    return 0;
}