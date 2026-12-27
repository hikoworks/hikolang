#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_comment_suite) {

TEST_CASE(line_comments_end_at_line_feed_carriage_return_or_form_feed)
{
	auto line_feed = hk2::tokenize("// comment\nname");
	REQUIRE(line_feed.size() == 2);
	REQUIRE(line_feed[0] == '\n');
	REQUIRE(line_feed[0].size() == 1);
	REQUIRE(line_feed[0].offset() == 10);
	REQUIRE(line_feed[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(line_feed[1].offset() == 11);

	auto carriage_return = hk2::tokenize("// comment\rname");
	REQUIRE(carriage_return.size() == 2);
	REQUIRE(carriage_return[0] == '\n');
	REQUIRE(carriage_return[0].size() == 1);
	REQUIRE(carriage_return[0].offset() == 10);
	REQUIRE(carriage_return[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(carriage_return[1].offset() == 11);

	auto form_feed = hk2::tokenize("// comment\fname");
	REQUIRE(form_feed.size() == 2);
	REQUIRE(form_feed[0] == '\n');
	REQUIRE(form_feed[0].size() == 1);
	REQUIRE(form_feed[0].offset() == 10);
	REQUIRE(form_feed[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(form_feed[1].offset() == 11);
}

TEST_CASE(line_comments_end_at_end_of_input)
{
	auto result = hk2::tokenize("// comment");
	REQUIRE(result.empty());
}

TEST_CASE(block_comments_do_not_generate_tokens)
{
	auto result = hk2::tokenize("before /* block comment */ after");
	REQUIRE(result.size() == 2);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
    REQUIRE(result[0].size() == 6);
	REQUIRE(result[0].offset() == 0);
	REQUIRE(result[1].kind() == hk2::token::kind_type::identifier);
    REQUIRE(result[1].size() == 5);
	REQUIRE(result[1].offset() == 27);
}

TEST_CASE(document_comments_generate_tokens)
{
	auto result = hk2::tokenize("/** documentation */");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::doc_comment);
	REQUIRE(result[0].size() == 20);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(unterminated_block_comment_returns_error_token)
{
	auto result = hk2::tokenize("/* unterminated");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::block_comment_eof_error);
	REQUIRE(result[0].size() == 15);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(unterminated_document_comment_returns_error_token)
{
	auto result = hk2::tokenize("/** unterminated");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::doc_comment_eof_error);
	REQUIRE(result[0].size() == 16);
	REQUIRE(result[0].offset() == 0);
}


};
