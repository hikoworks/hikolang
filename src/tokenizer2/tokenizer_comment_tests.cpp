#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_comment_suite) {

TEST_CASE(line_comments_end_at_line_feed_carriage_return_or_form_feed)
{
	auto line_feed = hk2::tokenize("// comment\nname");
	REQUIRE(line_feed.tokens.size() == 1);
	REQUIRE(line_feed.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(line_feed.tokens[0].offset() == 11);

	auto carriage_return = hk2::tokenize("// comment\rname");
	REQUIRE(carriage_return.tokens.size() == 1);
	REQUIRE(carriage_return.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(carriage_return.tokens[0].offset() == 11);

	auto form_feed = hk2::tokenize("// comment\fname");
	REQUIRE(form_feed.tokens.size() == 1);
	REQUIRE(form_feed.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(form_feed.tokens[0].offset() == 11);
}

TEST_CASE(line_comments_end_at_end_of_input)
{
	auto result = hk2::tokenize("// comment");
	REQUIRE(result.tokens.empty());
}

TEST_CASE(block_comments_do_not_generate_tokens)
{
	auto result = hk2::tokenize("before /* block comment */ after");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::identifier);
    REQUIRE(result.tokens[0].size() == 6);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::identifier);
    REQUIRE(result.tokens[1].size() == 5);
	REQUIRE(result.tokens[1].offset() == 27);
}

TEST_CASE(document_comments_generate_tokens)
{
	auto result = hk2::tokenize("/** documentation */");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::doc_comment);
	REQUIRE(result.tokens[0].size() == 20);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(unterminated_block_comment_returns_error_token)
{
	auto result = hk2::tokenize("/* unterminated");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::eof_in_block_comment_error);
	REQUIRE(result.tokens[0].size() == 15);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(unterminated_document_comment_returns_error_token)
{
	auto result = hk2::tokenize("/** unterminated");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::eof_in_doc_comment_error);
	REQUIRE(result.tokens[0].size() == 16);
	REQUIRE(result.tokens[0].offset() == 0);
}


};
