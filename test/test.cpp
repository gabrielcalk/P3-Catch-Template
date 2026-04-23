#include <catch2/catch_test_macros.hpp>
#include <string>
#include "CampusCompass.h"

using namespace std;

static CampusCompass makeCompass() {
    CampusCompass c;
    c.ParseCSV("data/edges.csv", "data/classes.csv");
    return c;
}

TEST_CASE("Invalid commands all return unsuccessful", "[invalid]") {
    CampusCompass c = makeCompass();

    REQUIRE(c.ParseCommand("insert \"Josh Smith\" 1234567 1 1 COP3530") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("insert \"Josh Smith\" 123456789 1 1 COP3530") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("insert \"Josh1 Smith\" 12345678 1 1 COP3530") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("insert \"Josh Smith\" 12345678 1 1 CO3530") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("insert \"Josh Smith\" 12345678 1 0 COP3530") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("insert \"Josh Smith\" 12345678 1 7 COP3530 MAC2311 COT3100 CDA3101 COP3504 CIS4301 STA3032") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("enrollStudent 12345678 COP3530") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("insert \"Ana Lima\" 11111111 1 1 cop3530") == "unsuccessful\n");
}

TEST_CASE("Edge cases return unsuccessful", "[edge]") {
    CampusCompass c = makeCompass();
    c.ParseCommand("insert \"Alice Ray\" 10000001 1 1 COP3530");

    REQUIRE(c.ParseCommand("remove 99999999") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("dropClass 10000001 MAC2311") == "unsuccessful\n");

    c.ParseCommand("insert \"Bob Green\" 20000002 1 2 COP3530 MAC2311");
    REQUIRE(c.ParseCommand("replaceClass 20000002 COP3530 MAC2311") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("removeClass PHY2048") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("replaceClass 55555555 COP3530 MAC2311") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("dropClass 55555555 COP3530") == "unsuccessful\n");
}

TEST_CASE("CRUD operations behave correctly", "[crud]") {
    CampusCompass c = makeCompass();

    REQUIRE(c.ParseCommand("insert \"Maria Jones\" 30000001 5 2 COP3530 MAC2311") == "successful\n");
    REQUIRE(c.ParseCommand("insert \"Carlos Lima\" 30000002 5 1 COP3530") == "successful\n");
    REQUIRE(c.ParseCommand("insert \"Dana Park\" 30000003 5 2 MAC2311 COP3530") == "successful\n");

    REQUIRE(c.ParseCommand("replaceClass 30000001 COP3530 COT3100") == "successful\n");
    REQUIRE(c.ParseCommand("dropClass 30000002 MAC2311") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("dropClass 30000002 COP3530") == "successful\n");
    REQUIRE(c.ParseCommand("remove 30000002") == "unsuccessful\n");
    REQUIRE(c.ParseCommand("removeClass COP3530") == "1\n");
    REQUIRE(c.ParseCommand("remove 30000003") == "successful\n");
    REQUIRE(c.ParseCommand("remove 30000001") == "successful\n");
}

TEST_CASE("Shortest edges blocked by closure", "[graph]") {
    CampusCompass c = makeCompass();

    REQUIRE(c.ParseCommand("insert \"Test Student\" 40000001 51 1 ENC1102") == "successful\n");

    string before = c.ParseCommand("printShortestEdges 40000001");
    REQUIRE(before.find("ENC1102: 1") != string::npos);

    REQUIRE(c.ParseCommand("toggleEdgesClosure 1 40 51") == "successful\n");
    REQUIRE(c.ParseCommand("checkEdgeStatus 40 51") == "closed\n");
    REQUIRE(c.ParseCommand("isConnected 51 40") == "unsuccessful\n");

    string after = c.ParseCommand("printShortestEdges 40000001");
    REQUIRE(after.find("ENC1102: -1") != string::npos);

    REQUIRE(c.ParseCommand("toggleEdgesClosure 1 40 51") == "successful\n");
    string reopened = c.ParseCommand("printShortestEdges 40000001");
    REQUIRE(reopened.find("ENC1102: 1") != string::npos);
}
