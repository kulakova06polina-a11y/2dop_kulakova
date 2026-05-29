#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <climits>
#include <cctype>
#include <sstream>

using namespace std;

struct Bill {
    int value;
    int count;
};

string readFile(const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) return "";
    return string((istreambuf_iterator<char>(in)),
        istreambuf_iterator<char>());
}

void writeOutput(const vector<pair<int, int>>& ans) {
    ofstream out("output.json");

    out << "[\n";
    out << "  {\n";
    out << "    \"dispense\": [";

    for (size_t i = 0; i < ans.size(); ++i) {
        out << "[" << ans[i].first << ", " << ans[i].second << "]";
        if (i + 1 < ans.size()) out << ", ";
    }

    out << "]\n";
    out << "  }\n";
    out << "]\n";
}

void parseInput(vector<Bill>& wallet, int& amount, string& strategy) {
    string s = readFile("input.json");
    if (s.empty()) {
        cerr << "Error: Cannot read input.json" << endl;
        return;
    }

    // Удаляем все пробелы и переносы строк для упрощения парсинга
    s.erase(remove_if(s.begin(), s.end(), ::isspace), s.end());

    // Парсинг wallet
    size_t walletPos = s.find("\"wallet\":");
    if (walletPos == string::npos) {
        cerr << "Error: No wallet found" << endl;
        return;
    }

    size_t start = s.find("[[", walletPos);
    if (start == string::npos) {
        cerr << "Error: Invalid wallet format" << endl;
        return;
    }

    size_t end = s.find("]]", start);
    if (end == string::npos) {
        cerr << "Error: Invalid wallet format" << endl;
        return;
    }

    string walletStr = s.substr(start + 2, end - start - 2);

    // Парсим пары [value, count]
    size_t pos = 0;
    while (pos < walletStr.size()) {
        if (walletStr[pos] == '[') {
            pos++;
            // Парсим value
            int val = 0;
            while (pos < walletStr.size() && isdigit(walletStr[pos])) {
                val = val * 10 + (walletStr[pos] - '0');
                pos++;
            }

            // Пропускаем запятую
            while (pos < walletStr.size() && (walletStr[pos] == ',' || walletStr[pos] == ' '))
                pos++;

            // Парсим count
            int cnt = 0;
            while (pos < walletStr.size() && isdigit(walletStr[pos])) {
                cnt = cnt * 10 + (walletStr[pos] - '0');
                pos++;
            }

            // Пропускаем закрывающую скобку
            while (pos < walletStr.size() && walletStr[pos] != ']')
                pos++;
            pos++;

            if (val > 0 && cnt > 0) {
                wallet.push_back({ val, cnt });
            }
        }
        else {
            pos++;
        }
    }

    // Парсинг amount
    size_t amountPos = s.find("\"amount\":");
    if (amountPos != string::npos) {
        amountPos = s.find(":", amountPos) + 1;
        amount = 0;
        while (amountPos < s.size() && isdigit(s[amountPos])) {
            amount = amount * 10 + (s[amountPos] - '0');
            amountPos++;
        }
    }

    // Парсинг strategy
    size_t strategyPos = s.find("\"strategy\":");
    if (strategyPos != string::npos) {
        strategyPos = s.find("\"", strategyPos + 10) + 1;
        while (strategyPos < s.size() && s[strategyPos] != '\"') {
            strategy += s[strategyPos];
            strategyPos++;
        }
    }
}
bool greedySolve(
    vector<Bill> wallet,
    int amount,
    bool descending,
    vector<pair<int, int>>& ans
) {
    if (descending)
        sort(wallet.begin(), wallet.end(),
            [](auto& a, auto& b) {
                return a.value > b.value;
            });
    else
        sort(wallet.begin(), wallet.end(),
            [](auto& a, auto& b) {
                return a.value < b.value;
            });

    int remaining = amount;
    for (auto& b : wallet) {
        int take = min(b.count, remaining / b.value);
        if (take > 0) {
            ans.push_back({ b.value, take });
            remaining -= take * b.value;
        }
    }

    return remaining == 0;
}

vector<pair<int, int>> bestUniform;
int bestDiff = INT_MAX;

void dfsUniform(
    const vector<Bill>& wallet,
    int idx,
    int remain,
    vector<int>& used
) {
    if (remain == 0) {
        int mx = 0;
        int mn = INT_MAX;
        bool hasBills = false;

        for (size_t i = 0; i < used.size(); ++i) {
            if (used[i] > 0) {
                mx = max(mx, used[i]);
                mn = min(mn, used[i]);
                hasBills = true;
            }
            else if (used[i] == 0) {
                mn = min(mn, 0);
            }
        }

        if (!hasBills) return;

        // Учитываем номиналы с нулевым количеством
        mn = min(mn, 0);

        int diff = mx - mn;

        if (diff < bestDiff) {
            bestDiff = diff;
            bestUniform.clear();

            for (size_t i = 0; i < wallet.size(); ++i) {
                if (used[i] > 0) {
                    bestUniform.push_back({ wallet[i].value, used[i] });
                }
            }
        }
        return;
    }

    if (idx >= (int)wallet.size())
        return;

    int val = wallet[idx].value;
    int mxTake = min(wallet[idx].count, remain / val);

    for (int take = mxTake; take >= 0; --take) {
        used[idx] = take;
        dfsUniform(wallet, idx + 1, remain - take * val, used);
    }
    used[idx] = 0;
}

bool solveUniform(vector<Bill> wallet, int amount, vector<pair<int, int>>& ans) {
    // Сортируем по номиналу для консистентности
    sort(wallet.begin(), wallet.end(),
        [](auto& a, auto& b) { return a.value < b.value; });

    bestDiff = INT_MAX;
    bestUniform.clear();
    vector<int> used(wallet.size(), 0);

    dfsUniform(wallet, 0, amount, used);

    if (!bestUniform.empty()) {
        ans = bestUniform;
        return true;
    }

    return false;
}

int main() {
    vector<Bill> wallet;
    int amount = 0;
    string strategy;

    parseInput(wallet, amount, strategy);

    // Проверка входных данных
    if (wallet.empty()) {
        cerr << "Error: Wallet is empty" << endl;
        writeOutput({});
        return 1;
    }

    if (amount < 0) {
        cerr << "Error: Invalid amount" << endl;
        writeOutput({});
        return 1;
    }

    if (amount == 0) {
        writeOutput({});
        return 0;
    }

    if (strategy.empty()) {
        cerr << "Error: No strategy specified" << endl;
        writeOutput({});
        return 1;
    }

    vector<pair<int, int>> answer;
    bool ok = false;

    if (strategy == "MAX") {
        ok = greedySolve(wallet, amount, true, answer);
    }
    else if (strategy == "MIN") {
        ok = greedySolve(wallet, amount, false, answer);
    }
    else if (strategy == "UNIFORM") {
        ok = solveUniform(wallet, amount, answer);
    }
    else {
        cerr << "Error: Unknown strategy: " << strategy << endl;
    }

    if (!ok) {
        answer.clear();
    }

    writeOutput(answer);

    return 0;
}
