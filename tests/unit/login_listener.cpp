#include <catch2/catch_test_macros.hpp>
#include <cstdio>
#include <string>
#include <vector>
#include "../../source/LoginServer/LoginListener.h"

namespace {
struct FakeListener {
	const char* listen_ip_address;
	bool succeeds;
	std::vector<std::string> events;

	bool Open(int16 port) {
		events.push_back("open " + std::to_string(port));
		return succeeds;
	}
};
}

TEST_CASE("Login reports the listener result after opening", "[login][listener]") {
	for (bool success : {true, false}) {
		for (bool address : {true, false}) {
			for (bool enabled : {true, false}) {
				CAPTURE(success, address, enabled);
				FakeListener listener{address ? "127.0.0.1" : nullptr, success, {}};
				int calls = 0;
				auto sink = [&](LogType type, int level, const char* category, const char* format, auto... args) {
					++calls;
					CHECK(listener.events == std::vector<std::string>{"open 9100"});
					CHECK(type == (success ? INIT__INFO : INIT__ERROR));
					CHECK(level == 0);
					CHECK(std::string(category) == "Init");
					if (enabled) {
						char message[128];
						std::snprintf(message, sizeof(message), format, args...);
						listener.events.emplace_back(message);
					}
				};
				const bool opened = OpenLoginListener(listener, 9100, sink);
				CHECK(opened == success);
				CHECK(calls == 1);
				std::vector<std::string> expected{"open 9100"};
				if (enabled) {
					if (!success)
						expected.emplace_back("Failed to open port 9100.");
					else if (address)
						expected.emplace_back("Login server listening on 127.0.0.1 port 9100");
					else
						expected.emplace_back("Login server listening on port 9100");
				}
				CHECK(listener.events == expected);
			}
		}
	}
}
