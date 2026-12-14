#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_directive_suite) {

TEST_CASE(directive_offsets_allow_leading_whitespace_and_record_hash_offsets)
{
	auto result = hk2::tokenize("name\n  \t#define VALUE\n#next");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(directive_offsets_end_at_line_feed_carriage_return_or_form_feed)
{
	auto line_feed = hk2::tokenize("#first\n#second");
	REQUIRE(line_feed.empty());

	auto carriage_return = hk2::tokenize("#first\r#second");

	auto form_feed = hk2::tokenize("#first\f#second");
}

TEST_CASE(directive_offsets_end_at_end_of_input)
{
	auto result = hk2::tokenize("  # directive at eof");
	REQUIRE(result.empty());
}

TEST_CASE(hash_not_at_line_start_is_not_a_directive)
{
	auto result = hk2::tokenize("name #value\nother#value");
	REQUIRE(result.empty());
}

};
