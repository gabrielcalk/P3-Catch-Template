#include "CampusCompass.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

CampusCompass::CampusCompass() {}

bool CampusCompass::ParseCSV(const string& edgesFile, const string& classesFile) {
    ifstream ef(edgesFile);
    if (!ef.is_open()) return false;

    string line;
    getline(ef, line);

    while (getline(ef, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        stringstream ss(line);
        string s1, s2, unused, t;
        getline(ss, s1, ',');
        getline(ss, s2, ',');
        getline(ss, unused, ',');
        getline(ss, unused, ',');
        getline(ss, t, ',');
        if (s1.empty() || s2.empty() || t.empty()) continue;
        graph_.addEdge(stoi(s1), stoi(s2), stoi(t));
    }

    ifstream cf(classesFile);
    if (!cf.is_open()) return false;

    getline(cf, line);

    while (getline(cf, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        stringstream ss(line);
        string code, locStr, start, end;
        getline(ss, code, ',');
        getline(ss, locStr, ',');
        getline(ss, start, ',');
        getline(ss, end, ',');
        if (code.empty() || locStr.empty()) continue;
        classInfo_[code] = {stoi(locStr), parseMinutes(start), parseMinutes(end)};
    }

    return true;
}

string CampusCompass::ParseCommand(const string& command) {
    vector<string> tokens = tokenize(command);
    if (tokens.empty()) return "unsuccessful\n";

    const string& cmd = tokens[0];

    if (cmd == "insert") {
        if (tokens.size() < 5) return "unsuccessful\n";
        int residenceId, classCount;
        try {
            residenceId = stoi(tokens[3]);
            classCount  = stoi(tokens[4]);
        } catch (...) { return "unsuccessful\n"; }
        if (classCount < 1 || classCount > 6) return "unsuccessful\n";
        if ((int)tokens.size() < 5 + classCount) return "unsuccessful\n";
        vector<string> classes(tokens.begin() + 5, tokens.begin() + 5 + classCount);
        return cmdInsert(tokens[1], tokens[2], residenceId, classes);
    }

    if (cmd == "remove") {
        if (tokens.size() < 2) return "unsuccessful\n";
        return cmdRemove(tokens[1]);
    }

    if (cmd == "dropClass") {
        if (tokens.size() < 3) return "unsuccessful\n";
        return cmdDropClass(tokens[1], tokens[2]);
    }

    if (cmd == "replaceClass") {
        if (tokens.size() < 4) return "unsuccessful\n";
        return cmdReplaceClass(tokens[1], tokens[2], tokens[3]);
    }

    if (cmd == "removeClass") {
        if (tokens.size() < 2) return "unsuccessful\n";
        return cmdRemoveClass(tokens[1]);
    }

    if (cmd == "toggleEdgesClosure") {
        if (tokens.size() < 2) return "unsuccessful\n";
        int n;
        try { n = stoi(tokens[1]); } catch (...) { return "unsuccessful\n"; }
        if (n < 0 || (int)tokens.size() < 2 + 2 * n) return "unsuccessful\n";
        vector<int> locs;
        for (int i = 0; i < 2 * n; i++) {
            try { locs.push_back(stoi(tokens[2 + i])); } catch (...) { return "unsuccessful\n"; }
        }
        return cmdToggleEdgesClosure(n, locs);
    }

    if (cmd == "checkEdgeStatus") {
        if (tokens.size() < 3) return "unsuccessful\n";
        int x, y;
        try { x = stoi(tokens[1]); y = stoi(tokens[2]); } catch (...) { return "unsuccessful\n"; }
        return cmdCheckEdgeStatus(x, y);
    }

    if (cmd == "isConnected") {
        if (tokens.size() < 3) return "unsuccessful\n";
        int a, b;
        try { a = stoi(tokens[1]); b = stoi(tokens[2]); } catch (...) { return "unsuccessful\n"; }
        return cmdIsConnected(a, b);
    }

    if (cmd == "printShortestEdges") {
        if (tokens.size() < 2) return "unsuccessful\n";
        return cmdPrintShortestEdges(tokens[1]);
    }

    if (cmd == "printStudentZone") {
        if (tokens.size() < 2) return "unsuccessful\n";
        return cmdPrintStudentZone(tokens[1]);
    }

    if (cmd == "verifySchedule") {
        if (tokens.size() < 2) return "unsuccessful\n";
        return cmdVerifySchedule(tokens[1]);
    }

    return "unsuccessful\n";
}

string CampusCompass::cmdInsert(const string& name, const string& ufid, int residenceId,
                                const vector<string>& classes) {
    if (!isValidName(name))    return "unsuccessful\n";
    if (!isValidUFID(ufid))    return "unsuccessful\n";
    if (students_.count(ufid)) return "unsuccessful\n";
    for (const auto& c : classes)
        if (!isValidClassCode(c)) return "unsuccessful\n";

    students_[ufid] = Student{name, ufid, residenceId, classes};

    for (const auto& c : classes)
        classToStudents_[c].insert(ufid);

    return "successful\n";
}

string CampusCompass::cmdRemove(const string& ufid) {
    Student* s = findStudent(ufid);
    if (!s) return "unsuccessful\n";

    for (const auto& c : s->classes)
        unlinkStudentFromClass(ufid, c);

    students_.erase(ufid);
    return "successful\n";
}

string CampusCompass::cmdDropClass(const string& ufid, const string& classcode) {
    Student* s = findStudent(ufid);
    if (!s) return "unsuccessful\n";

    auto cit = find(s->classes.begin(), s->classes.end(), classcode);
    if (cit == s->classes.end()) return "unsuccessful\n";

    s->classes.erase(cit);
    unlinkStudentFromClass(ufid, classcode);

    if (s->classes.empty())
        students_.erase(ufid);

    return "successful\n";
}

string CampusCompass::cmdReplaceClass(const string& ufid, const string& oldCode,
                                      const string& newCode) {
    if (!isValidClassCode(newCode)) return "unsuccessful\n";

    Student* s = findStudent(ufid);
    if (!s) return "unsuccessful\n";

    auto cit = find(s->classes.begin(), s->classes.end(), oldCode);
    if (cit == s->classes.end()) return "unsuccessful\n";

    if (find(s->classes.begin(), s->classes.end(), newCode) != s->classes.end())
        return "unsuccessful\n";

    *cit = newCode;
    unlinkStudentFromClass(ufid, oldCode);
    classToStudents_[newCode].insert(ufid);

    return "successful\n";
}

string CampusCompass::cmdRemoveClass(const string& classcode) {
    if (!isValidClassCode(classcode)) return "unsuccessful\n";

    auto it = classToStudents_.find(classcode);
    if (it == classToStudents_.end() || it->second.empty()) return "unsuccessful\n";

    int count = (int)it->second.size();
    vector<string> ufids(it->second.begin(), it->second.end());

    for (const auto& ufid : ufids) {
        Student* s = findStudent(ufid);
        if (!s) continue;
        s->classes.erase(remove(s->classes.begin(), s->classes.end(), classcode), s->classes.end());
        if (s->classes.empty())
            students_.erase(ufid);
    }

    classToStudents_.erase(classcode);
    return to_string(count) + "\n";
}

string CampusCompass::cmdToggleEdgesClosure(int n, const vector<int>& locs) {
    for (int i = 0; i < n; i++)
        graph_.toggleClosure(locs[2 * i], locs[2 * i + 1]);
    return "successful\n";
}

string CampusCompass::cmdCheckEdgeStatus(int x, int y) {
    switch (graph_.edgeStatus(x, y)) {
        case Graph::EdgeStatus::Open:         return "open\n";
        case Graph::EdgeStatus::Closed:       return "closed\n";
        case Graph::EdgeStatus::DoesNotExist: return "DNE\n";
    }
    return "unsuccessful\n";
}

string CampusCompass::cmdIsConnected(int a, int b) {
    return graph_.isConnected(a, b) ? "successful\n" : "unsuccessful\n";
}

string CampusCompass::cmdPrintShortestEdges(const string& ufid) {
    Student* s = findStudent(ufid);
    if (!s) return "unsuccessful\n";

    auto dist = graph_.dijkstra(s->residenceId);

    vector<string> sortedClasses = s->classes;
    sort(sortedClasses.begin(), sortedClasses.end());

    string result = "Time For Shortest Edges: " + s->name + "\n";
    for (const auto& code : sortedClasses) {
        int d = -1;
        auto cit = classInfo_.find(code);
        if (cit != classInfo_.end()) {
            auto dit = dist.find(cit->second.locationId);
            if (dit != dist.end())
                d = dit->second;
        }
        result += code + ": " + to_string(d) + "\n";
    }
    return result;
}

string CampusCompass::cmdPrintStudentZone(const string& ufid) {
    Student* s = findStudent(ufid);
    if (!s) return "unsuccessful\n";

    unordered_map<int,int> parent;
    auto dist = graph_.dijkstraWithParent(s->residenceId, parent);

    unordered_set<int> zoneNodes;
    zoneNodes.insert(s->residenceId);

    for (const auto& code : s->classes) {
        auto cit = classInfo_.find(code);
        if (cit == classInfo_.end()) continue;
        int loc = cit->second.locationId;
        if (!dist.count(loc)) continue;
        collectPath(loc, parent, zoneNodes);
    }

    return "Student Zone Cost For " + s->name + ": " + to_string(graph_.mstCost(zoneNodes)) + "\n";
}

string CampusCompass::cmdVerifySchedule(const string& ufid) {
    Student* s = findStudent(ufid);
    if (!s) return "unsuccessful\n";
    if (s->classes.size() <= 1) return "unsuccessful\n";

    vector<string> sorted = s->classes;
    sort(sorted.begin(), sorted.end(), [this](const string& a, const string& b) {
        auto ia = classInfo_.find(a), ib = classInfo_.find(b);
        if (ia == classInfo_.end()) return false;
        if (ib == classInfo_.end()) return true;
        return ia->second.startMinutes < ib->second.startMinutes;
    });

    string result = "Schedule Check for " + s->name + ":\n";
    for (int i = 0; i + 1 < (int)sorted.size(); i++) {
        auto ia = classInfo_.find(sorted[i]);
        auto ib = classInfo_.find(sorted[i + 1]);

        string pairResult = "unsuccessful";
        if (ia != classInfo_.end() && ib != classInfo_.end()) {
            int gap   = ib->second.startMinutes - ia->second.endMinutes;
            auto dmap = graph_.dijkstra(ia->second.locationId);
            auto dit  = dmap.find(ib->second.locationId);
            if (dit != dmap.end() && gap >= dit->second)
                pairResult = "successful";
        }

        result += sorted[i] + " - " + sorted[i + 1] + ": " + pairResult + "\n";
    }
    return result;
}

Student* CampusCompass::findStudent(const string& ufid) {
    auto it = students_.find(ufid);
    return it == students_.end() ? nullptr : &it->second;
}

void CampusCompass::unlinkStudentFromClass(const string& ufid, const string& code) {
    auto& set = classToStudents_[code];
    set.erase(ufid);
    if (set.empty()) classToStudents_.erase(code);
}

void CampusCompass::collectPath(int target, const unordered_map<int,int>& parent,
                                unordered_set<int>& out) {
    int v = target;
    while (true) {
        if (!out.insert(v).second) break;
        auto it = parent.find(v);
        if (it == parent.end() || it->second == -1) break;
        v = it->second;
    }
}

bool CampusCompass::allCharsMatch(const string& s, size_t from, size_t to, int(*pred)(int)) {
    for (size_t i = from; i < to; i++)
        if (!pred((unsigned char)s[i])) return false;
    return true;
}

bool CampusCompass::isValidUFID(const string& s) {
    return s.size() == 8 && allCharsMatch(s, 0, 8, isdigit);
}

bool CampusCompass::isValidName(const string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!isalpha((unsigned char)c) && c != ' ') return false;
    return true;
}

bool CampusCompass::isValidClassCode(const string& s) {
    return s.size() == 7
        && allCharsMatch(s, 0, 3, isupper)
        && allCharsMatch(s, 3, 7, isdigit);
}

vector<string> CampusCompass::tokenize(const string& line) {
    vector<string> tokens;
    size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && line[i] == ' ') i++;
        if (i >= line.size()) break;
        if (line[i] == '"') {
            i++;
            size_t j = line.find('"', i);
            if (j == string::npos) j = line.size();
            tokens.push_back(line.substr(i, j - i));
            i = j + 1;
        } else {
            size_t j = i;
            while (j < line.size() && line[j] != ' ') j++;
            tokens.push_back(line.substr(i, j - i));
            i = j;
        }
    }
    return tokens;
}

int CampusCompass::parseMinutes(const string& hhmm) {
    size_t colon = hhmm.find(':');
    if (colon == string::npos) return 0;
    int h = 0, m = 0;
    for (size_t i = 0; i < colon; i++)        h = h * 10 + (hhmm[i] - '0');
    for (size_t i = colon + 1; i < hhmm.size(); i++) m = m * 10 + (hhmm[i] - '0');
    return h * 60 + m;
}
