#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_directive_suite) {

TEST_CASE(directive_offsets_allow_leading_whitespace_and_record_hash_offsets)
{
	auto const text = std::string_view{"name\n  \t#define VALUE\n#next"};
	auto result = hk2::tokenize(text);
	REQUIRE(result.size() == 8);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[0].string_view(text) == "name");
	REQUIRE(result[0].size() == 4);
	REQUIRE(result[0].offset() == 0);
	REQUIRE(result[1] == '\n');
	REQUIRE(result[1].string_view(text) == "\n");
	REQUIRE(result[1].size() == 1);
	REQUIRE(result[1].offset() == 4);
	REQUIRE(result[2].kind() == hk2::token::kind_type::op);
	REQUIRE(result[2].string_view(text) == "#");
	REQUIRE(result[2].size() == 1);
	REQUIRE(result[2].offset() == 8);
	REQUIRE(result[3].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[3].string_view(text) == "define");
	REQUIRE(result[3].size() == 6);
	REQUIRE(result[3].offset() == 9);
	REQUIRE(result[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[4].string_view(text) == "VALUE");
	REQUIRE(result[4].size() == 5);
	REQUIRE(result[4].offset() == 16);
	REQUIRE(result[5] == '\n');
	REQUIRE(result[5].string_view(text) == "\n");
	REQUIRE(result[5].size() == 1);
	REQUIRE(result[5].offset() == 21);
	REQUIRE(result[6].kind() == hk2::token::kind_type::op);
	REQUIRE(result[6].string_view(text) == "#");
	REQUIRE(result[6].size() == 1);
	REQUIRE(result[6].offset() == 22);
	REQUIRE(result[7].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[7].string_view(text) == "next");
	REQUIRE(result[7].size() == 4);
	REQUIRE(result[7].offset() == 23);
}

TEST_CASE(directive_offsets_end_at_line_feed_carriage_return_or_form_feed)
{
	auto const line_feed_text = std::string_view{"#first\n#second"};
	auto line_feed = hk2::tokenize(line_feed_text);
	REQUIRE(line_feed.size() == 5);
	REQUIRE(line_feed[0].kind() == hk2::token::kind_type::op);
	REQUIRE(line_feed[0].string_view(line_feed_text) == "#");
	REQUIRE(line_feed[0].size() == 1);
	REQUIRE(line_feed[0].offset() == 0);
	REQUIRE(line_feed[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(line_feed[1].string_view(line_feed_text) == "first");
	REQUIRE(line_feed[1].size() == 5);
	REQUIRE(line_feed[1].offset() == 1);
	REQUIRE(line_feed[2] == '\n');
	REQUIRE(line_feed[2].string_view(line_feed_text) == "\n");
	REQUIRE(line_feed[2].size() == 1);
	REQUIRE(line_feed[2].offset() == 6);
	REQUIRE(line_feed[3].kind() == hk2::token::kind_type::op);
	REQUIRE(line_feed[3].string_view(line_feed_text) == "#");
	REQUIRE(line_feed[3].size() == 1);
	REQUIRE(line_feed[3].offset() == 7);
	REQUIRE(line_feed[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(line_feed[4].string_view(line_feed_text) == "second");
	REQUIRE(line_feed[4].size() == 6);
	REQUIRE(line_feed[4].offset() == 8);

	auto const carriage_return_text = std::string_view{"#first\r#second"};
	auto carriage_return = hk2::tokenize(carriage_return_text);
	REQUIRE(carriage_return.size() == 5);
	REQUIRE(carriage_return[0].kind() == hk2::token::kind_type::op);
	REQUIRE(carriage_return[0].string_view(carriage_return_text) == "#");
	REQUIRE(carriage_return[0].size() == 1);
	REQUIRE(carriage_return[0].offset() == 0);
	REQUIRE(carriage_return[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(carriage_return[1].string_view(carriage_return_text) == "first");
	REQUIRE(carriage_return[1].size() == 5);
	REQUIRE(carriage_return[1].offset() == 1);
	REQUIRE(carriage_return[2] == '\n');
	REQUIRE(carriage_return[2].string_view(carriage_return_text) == "\r");
	REQUIRE(carriage_return[2].size() == 1);
	REQUIRE(carriage_return[2].offset() == 6);
	REQUIRE(carriage_return[3].kind() == hk2::token::kind_type::op);
	REQUIRE(carriage_return[3].string_view(carriage_return_text) == "#");
	REQUIRE(carriage_return[3].size() == 1);
	REQUIRE(carriage_return[3].offset() == 7);
	REQUIRE(carriage_return[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(carriage_return[4].string_view(carriage_return_text) == "second");
	REQUIRE(carriage_return[4].size() == 6);
	REQUIRE(carriage_return[4].offset() == 8);

	auto const form_feed_text = std::string_view{"#first\f#second"};
	auto form_feed = hk2::tokenize(form_feed_text);
	REQUIRE(form_feed.size() == 5);
	REQUIRE(form_feed[0].kind() == hk2::token::kind_type::op);
	REQUIRE(form_feed[0].string_view(form_feed_text) == "#");
	REQUIRE(form_feed[0].size() == 1);
	REQUIRE(form_feed[0].offset() == 0);
	REQUIRE(form_feed[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(form_feed[1].string_view(form_feed_text) == "first");
	REQUIRE(form_feed[1].size() == 5);
	REQUIRE(form_feed[1].offset() == 1);
	REQUIRE(form_feed[2] == '\n');
	REQUIRE(form_feed[2].string_view(form_feed_text) == "\f");
	REQUIRE(form_feed[2].size() == 1);
	REQUIRE(form_feed[2].offset() == 6);
	REQUIRE(form_feed[3].kind() == hk2::token::kind_type::op);
	REQUIRE(form_feed[3].string_view(form_feed_text) == "#");
	REQUIRE(form_feed[3].size() == 1);
	REQUIRE(form_feed[3].offset() == 7);
	REQUIRE(form_feed[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(form_feed[4].string_view(form_feed_text) == "second");
	REQUIRE(form_feed[4].size() == 6);
	REQUIRE(form_feed[4].offset() == 8);
}

TEST_CASE(directive_offsets_end_at_end_of_input)
{
	auto const text = std::string_view{"  # directive at eof"};
	auto result = hk2::tokenize(text);
	REQUIRE(result.size() == 4);
	REQUIRE(result[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result[0].string_view(text) == "#");
	REQUIRE(result[0].size() == 1);
	REQUIRE(result[0].offset() == 2);
	REQUIRE(result[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[1].string_view(text) == "directive");
	REQUIRE(result[1].size() == 9);
	REQUIRE(result[1].offset() == 4);
	REQUIRE(result[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[2].string_view(text) == "at");
	REQUIRE(result[2].size() == 2);
	REQUIRE(result[2].offset() == 14);
	REQUIRE(result[3].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[3].string_view(text) == "eof");
	REQUIRE(result[3].size() == 3);
	REQUIRE(result[3].offset() == 17);
}

TEST_CASE(hash_not_at_line_start_is_not_a_directive)
{
	auto const text = std::string_view{"name #value\nother#value"};
	auto result = hk2::tokenize(text);
	REQUIRE(result.size() == 7);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[0].string_view(text) == "name");
	REQUIRE(result[0].size() == 4);
	REQUIRE(result[0].offset() == 0);
	REQUIRE(result[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result[1].string_view(text) == "#");
	REQUIRE(result[1].size() == 1);
	REQUIRE(result[1].offset() == 5);
	REQUIRE(result[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[2].string_view(text) == "value");
	REQUIRE(result[2].size() == 5);
	REQUIRE(result[2].offset() == 6);
	REQUIRE(result[3] == '\n');
	REQUIRE(result[3].string_view(text) == "\n");
	REQUIRE(result[3].size() == 1);
	REQUIRE(result[3].offset() == 11);
	REQUIRE(result[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[4].string_view(text) == "other");
	REQUIRE(result[4].size() == 5);
	REQUIRE(result[4].offset() == 12);
	REQUIRE(result[5].kind() == hk2::token::kind_type::op);
	REQUIRE(result[5].string_view(text) == "#");
	REQUIRE(result[5].size() == 1);
	REQUIRE(result[5].offset() == 17);
	REQUIRE(result[6].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[6].string_view(text) == "value");
	REQUIRE(result[6].size() == 5);
	REQUIRE(result[6].offset() == 18);
}

};
