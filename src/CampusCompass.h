#pragma once
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "Graph.h"
#include "Student.h"

struct ClassInfo {
    int locationId;
    int startMinutes;
    int endMinutes;
};

class CampusCompass {
public:
    CampusCompass();
    bool ParseCSV(const std::string& edgesFile, const std::string& classesFile);
    std::string ParseCommand(const std::string& command);

    std::string cmdInsert(const std::string& name, const std::string& ufid, int residenceId,
                          const std::vector<std::string>& classes);
    std::string cmdRemove(const std::string& ufid);
    std::string cmdDropClass(const std::string& ufid, const std::string& classcode);
    std::string cmdReplaceClass(const std::string& ufid, const std::string& oldCode,
                                const std::string& newCode);
    std::string cmdRemoveClass(const std::string& classcode);
    std::string cmdToggleEdgesClosure(int n, const std::vector<int>& locs);
    std::string cmdCheckEdgeStatus(int x, int y);
    std::string cmdIsConnected(int a, int b);
    std::string cmdPrintShortestEdges(const std::string& ufid);
    std::string cmdPrintStudentZone(const std::string& ufid);
    std::string cmdVerifySchedule(const std::string& ufid);

private:
    Graph graph_;
    std::unordered_map<std::string, Student> students_;
    std::unordered_map<std::string, std::unordered_set<std::string> > classToStudents_;
    std::unordered_map<std::string, ClassInfo> classInfo_;

    Student* findStudent(const std::string& ufid);
    void unlinkStudentFromClass(const std::string& ufid, const std::string& code);
    static void collectPath(int target, const std::unordered_map<int,int>& parent,
                            std::unordered_set<int>& out);

    static bool allCharsMatch(const std::string& s, std::size_t from, std::size_t to, int(*pred)(int));
    static bool isValidUFID(const std::string& s);
    static bool isValidName(const std::string& s);
    static bool isValidClassCode(const std::string& s);
    static std::vector<std::string> tokenize(const std::string& line);
    static int parseMinutes(const std::string& hhmm);
};
