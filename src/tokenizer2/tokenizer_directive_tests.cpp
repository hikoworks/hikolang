#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_directive_suite) {

TEST_CASE(directive_offsets_allow_leading_whitespace_and_record_hash_offsets)
{
	auto result = hk2::tokenize("name\n  \t#define VALUE\n#next");
	REQUIRE(result.directive_offsets.size() == 2);
	REQUIRE(result.directive_offsets[0] == 8);
	REQUIRE(result.directive_offsets[1] == 22);
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(directive_offsets_end_at_line_feed_carriage_return_or_form_feed)
{
	auto line_feed = hk2::tokenize("#first\n#second");
	REQUIRE(line_feed.directive_offsets.size() == 2);
	REQUIRE(line_feed.directive_offsets[0] == 0);
	REQUIRE(line_feed.directive_offsets[1] == 7);
	REQUIRE(line_feed.tokens.empty());

	auto carriage_return = hk2::tokenize("#first\r#second");
	REQUIRE(carriage_return.directive_offsets.size() == 2);
	REQUIRE(carriage_return.directive_offsets[0] == 0);
	REQUIRE(carriage_return.directive_offsets[1] == 7);

	auto form_feed = hk2::tokenize("#first\f#second");
	REQUIRE(form_feed.directive_offsets.size() == 2);
	REQUIRE(form_feed.directive_offsets[0] == 0);
	REQUIRE(form_feed.directive_offsets[1] == 7);
}

TEST_CASE(directive_offsets_end_at_end_of_input)
{
	auto result = hk2::tokenize("  # directive at eof");
	REQUIRE(result.directive_offsets.size() == 1);
	REQUIRE(result.directive_offsets[0] == 2);
	REQUIRE(result.tokens.empty());
}

TEST_CASE(hash_not_at_line_start_is_not_a_directive)
{
	auto result = hk2::tokenize("name #value\nother#value");
	REQUIRE(result.directive_offsets.empty());
}

};
