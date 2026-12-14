#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_operator_suite) {

TEST_CASE(operator_characters_form_one_longest_sequence)
{
	auto result = hk2::tokenize("+-*/%^&|~!=<>?:.@#");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 18);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(adjacent_operator_characters_form_one_token)
{
	auto result = hk2::tokenize("+--**==<<>>");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 11);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(punctuation_is_tokenized_one_character_at_a_time)
{
	auto result = hk2::tokenize("(){}[],;");
	REQUIRE(result.tokens.size() == 8);

    REQUIRE(result.tokens[0].kind() == static_cast<hk2::token::kind_type>('('));
    REQUIRE(result.tokens[0].size() == 1);
    REQUIRE(result.tokens[0].offset() == 0);

    REQUIRE(result.tokens[1].kind() == static_cast<hk2::token::kind_type>(')'));
    REQUIRE(result.tokens[1].size() == 1);
    REQUIRE(result.tokens[1].offset() == 1);

    REQUIRE(result.tokens[2].kind() == static_cast<hk2::token::kind_type>('{'));
    REQUIRE(result.tokens[2].size() == 1);
    REQUIRE(result.tokens[2].offset() == 2);

    REQUIRE(result.tokens[3].kind() == static_cast<hk2::token::kind_type>('}'));
    REQUIRE(result.tokens[3].size() == 1);
    REQUIRE(result.tokens[3].offset() == 3);

    REQUIRE(result.tokens[4].kind() == static_cast<hk2::token::kind_type>('['));
    REQUIRE(result.tokens[4].size() == 1);
    REQUIRE(result.tokens[4].offset() == 4);

    REQUIRE(result.tokens[5].kind() == static_cast<hk2::token::kind_type>(']'));
    REQUIRE(result.tokens[5].size() == 1);
    REQUIRE(result.tokens[5].offset() == 5);

    REQUIRE(result.tokens[6].kind() == static_cast<hk2::token::kind_type>(','));
    REQUIRE(result.tokens[6].size() == 1);
    REQUIRE(result.tokens[6].offset() == 6);

    REQUIRE(result.tokens[7].kind() == static_cast<hk2::token::kind_type>(';'));
    REQUIRE(result.tokens[7].size() == 1);
    REQUIRE(result.tokens[7].offset() == 7);
}

TEST_CASE(operators_and_punctuation_are_separate_tokens)
{
	auto result = hk2::tokenize("(+-*)[=]");
	REQUIRE(result.tokens.size() == 6);
	REQUIRE(result.tokens[0].kind() == static_cast<hk2::token::kind_type>('('));
	REQUIRE(result.tokens[0].size() == 1);
	REQUIRE(result.tokens[0].offset() == 0);

	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 3);
	REQUIRE(result.tokens[1].offset() == 1);

	REQUIRE(result.tokens[2].kind() == static_cast<hk2::token::kind_type>(')'));
	REQUIRE(result.tokens[2].size() == 1);
	REQUIRE(result.tokens[2].offset() == 4);

	REQUIRE(result.tokens[3].kind() == static_cast<hk2::token::kind_type>('['));
	REQUIRE(result.tokens[3].size() == 1);
	REQUIRE(result.tokens[3].offset() == 5);

	REQUIRE(result.tokens[4].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[4].size() == 1);
	REQUIRE(result.tokens[4].offset() == 6);

	REQUIRE(result.tokens[5].kind() == static_cast<hk2::token::kind_type>(']'));
	REQUIRE(result.tokens[5].size() == 1);
	REQUIRE(result.tokens[5].offset() == 7);
}

TEST_CASE(operators_with_other_tokens_and_whitespace)
{
	auto result = hk2::tokenize("before +-= after");
	REQUIRE(result.tokens.size() == 3);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 3);
	REQUIRE(result.tokens[1].offset() == 7);
}

TEST_CASE(plus_and_minus_between_integers_are_operators)
{
	auto result = hk2::tokenize("1+ 2 --3");
	REQUIRE(result.tokens.size() == 5);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::integer);
	REQUIRE(result.tokens[0].size() == 1);
	REQUIRE(result.tokens[0].offset() == 0);

    REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 1);
	REQUIRE(result.tokens[1].offset() == 1);

	REQUIRE(result.tokens[2].kind() == hk2::token::kind_type::integer);
	REQUIRE(result.tokens[2].size() == 1);
	REQUIRE(result.tokens[2].offset() == 3);

    REQUIRE(result.tokens[3].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[3].size() == 2);
	REQUIRE(result.tokens[3].offset() == 5);

	REQUIRE(result.tokens[4].kind() == hk2::token::kind_type::integer);
	REQUIRE(result.tokens[4].size() == 1);
	REQUIRE(result.tokens[4].offset() == 7);

}

TEST_CASE(slash_operator_is_distinct_from_line_comment)
{
	auto result = hk2::tokenize("1 / 2 // comment\n + -");
	REQUIRE(result.tokens.size() == 5);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 1);
	REQUIRE(result.tokens[1].offset() == 2);
	REQUIRE(result.tokens[3].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[3].size() == 1);
	REQUIRE(result.tokens[3].offset() == 18);
	REQUIRE(result.tokens[4].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[4].size() == 1);
	REQUIRE(result.tokens[4].offset() == 20);
}

TEST_CASE(operator_unicode_start)
{
	auto result = hk2::tokenize("∈+");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 4);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(operator_unicode_continue)
{
	auto result = hk2::tokenize("-∈+");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 5);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(operator_unicode_end)
{
	auto result = hk2::tokenize("+∈");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 4);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(operator_unicode_unicode_id)
{
	auto result = hk2::tokenize("+∈hello");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 4);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[1].size() == 5);
	REQUIRE(result.tokens[1].offset() == 4);
}

TEST_CASE(operator_unicode_unicode_e3id)
{
	auto result = hk2::tokenize("+∈コーヒー");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 4);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[1].size() == 12);
	REQUIRE(result.tokens[1].offset() == 4);
}

TEST_CASE(operator_unicode_unicode_e2id)
{
	auto result = hk2::tokenize("+∈⅐⅑⅒⅓");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[0].size() == 4);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[1].size() == 12);
	REQUIRE(result.tokens[1].offset() == 4);
}

TEST_CASE(operator_incomplete_utf8_sequence)
{
	auto result = hk2::tokenize(std::string("\xE2\x88", 2));
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::eof_in_utf8_sequence_error);
	REQUIRE(result.tokens[0].size() == 2);
	REQUIRE(result.tokens[0].offset() == 0);
}



};
