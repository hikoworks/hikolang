#include "insert_semicolons.hpp"
#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_insert_semicolons_suite) {

TEST_CASE(line_feeds_after_tokens_become_semicolons)
{
	auto tokens = hk2::tokenize("first\nsecond\n");
	hk2::tokenize_insert_semicolons(tokens);

	REQUIRE(tokens.size() == 4);
	REQUIRE(tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[1] == ';');
	REQUIRE(tokens[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[3] == ';');
}

TEST_CASE(first_and_repeated_line_feeds_are_deleted)
{
	auto tokens = hk2::tokenize("\nfirst\n\nsecond");
	hk2::tokenize_insert_semicolons(tokens);

	REQUIRE(tokens.size() == 5);
	REQUIRE(tokens[0].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[2] == ';');
	REQUIRE(tokens[3].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[4].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(line_feeds_after_openers_commas_and_semicolons_are_deleted)
{
	auto tokens = hk2::tokenize("(\n[\n{\nvalue,\nnext;\nlast");
	hk2::tokenize_insert_semicolons(tokens);

	REQUIRE(tokens.size() == 13);
	REQUIRE(tokens[0] == '(');
	REQUIRE(tokens[1].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[2] == '[');
	REQUIRE(tokens[3].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[4] == '{');
	REQUIRE(tokens[5].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[6].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[7] == ',');
	REQUIRE(tokens[8].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[9].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[10] == ';');
	REQUIRE(tokens[11].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[12].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(parentheses_and_brackets_allow_expression_continuation)
{
	auto tokens = hk2::tokenize("(\nfirst\nsecond\n)\nthird[\nitem\nnext]\nlast");
	hk2::tokenize_insert_semicolons(tokens);

	REQUIRE(tokens.size() == 17);
	REQUIRE(tokens[0] == '(');
	REQUIRE(tokens[1].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[3].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[5].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[6] == ')');
	REQUIRE(tokens[7] == ';');
	REQUIRE(tokens[8].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[9] == '[');
	REQUIRE(tokens[10].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[11].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[12].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[13].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[14] == ']');
	REQUIRE(tokens[15] == ';');
	REQUIRE(tokens[16].kind() == hk2::token::kind_type::identifier);
}

TEST_CASE(braces_allow_inner_semicolons_and_insert_after_closing_brace)
{
	auto tokens = hk2::tokenize("{\nfirst\nsecond\n}\nthird");
	hk2::tokenize_insert_semicolons(tokens);

	REQUIRE(tokens.size() == 9);
	REQUIRE(tokens[0] == '{');
	REQUIRE(tokens[1].kind() == hk2::token::kind_type::deleted);
	REQUIRE(tokens[2].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[3] == ';');
	REQUIRE(tokens[4].kind() == hk2::token::kind_type::identifier);
	REQUIRE(tokens[5] == ';');
	REQUIRE(tokens[6] == '}');
	REQUIRE(tokens[7] == ';');
	REQUIRE(tokens[8].kind() == hk2::token::kind_type::identifier);
}

};
