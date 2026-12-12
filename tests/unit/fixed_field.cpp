#include <catch2/catch_test_macros.hpp>
#include <string_view>
#include "FixedField.h"

TEST_CASE("Fixed fields retain byte width and padding", "[field]") {
	char field[] = "xxxx";
	CopyPaddedField(field, "ab");
	CHECK(std::string_view(field, 5) == std::string_view("ab\0\0\0", 5));
	CopyPaddedField(field, "abcde");
	CHECK(std::string_view(field, 5) == "abcde");
	CopyPaddedField(field, "longer");
	CHECK(std::string_view(field, 5) == "longe");
	CopyPaddedPrefix<3>(field, "");
	CHECK(std::string_view(field, 5) == std::string_view("\0\0\0ge", 5));
}
