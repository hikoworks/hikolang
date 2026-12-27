#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_directive_suite) {

TEST_CASE(directive_offsets_allow_leading_whitespace_and_record_hash_offsets)
{
	auto result = hk2::tokenize("name\n  \t#define VALUE\n#next");
	REQUIRE(result.size() == 8);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[1] == '\n');
	REQUIRE(result[1].offset() == 4);
	REQUIRE(result[2].kind() == hk2::token::kind_type::op);
	REQUIRE(result[3].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[5] == '\n');
	REQUIRE(result[5].offset() == 21);
	REQUIRE(result[6].kind() == hk2::token::kind_type::op);
	REQUIRE(result[7].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(directive_offsets_end_at_line_feed_carriage_return_or_form_feed)
{
	auto line_feed = hk2::tokenize("#first\n#second");
	REQUIRE(line_feed.size() == 5);
	REQUIRE(line_feed[2] == '\n');
	REQUIRE(line_feed[2].offset() == 6);

	auto carriage_return = hk2::tokenize("#first\r#second");
	REQUIRE(carriage_return.size() == 5);
	REQUIRE(carriage_return[2] == '\n');
	REQUIRE(carriage_return[2].offset() == 6);

	auto form_feed = hk2::tokenize("#first\f#second");
	REQUIRE(form_feed.size() == 5);
	REQUIRE(form_feed[2] == '\n');
	REQUIRE(form_feed[2].offset() == 6);
}

TEST_CASE(directive_offsets_end_at_end_of_input)
{
	auto result = hk2::tokenize("  # directive at eof");
	REQUIRE(result.size() == 4);
	REQUIRE(result[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result[0].offset() == 2);
	REQUIRE(result[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[3].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(hash_not_at_line_start_is_not_a_directive)
{
	auto result = hk2::tokenize("name #value\nother#value");
	REQUIRE(result.size() == 7);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[3] == '\n');
	REQUIRE(result[3].offset() == 11);
	REQUIRE(result[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[5].kind() == hk2::token::kind_type::op);
	REQUIRE(result[6].kind() == hk2::token::kind_type::identifier);
}

};
