//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/TextInput/ITextInput.hpp>
# include <Siv3D/UserAction/CUserAction.hpp>

namespace s3d
{
	namespace
	{
		class TestTextInput final : public ISiv3DTextInput
		{
		public:

			bool accept = true;
			int32 transitions = 0;
			int32 placements = 0;

			bool setEnabled(bool) override
			{
				++transitions;
				return accept;
			}

			void setCaretRect(const Rect&) override
			{
				++placements;
			}
		};
	}

	TEST_CASE("TextInput.start_stop_and_failed_transitions")
	{
		TestTextInput input;
		CHECK_FALSE(input.isActive());
		input.accept = false;
		CHECK_FALSE(input.start());
		CHECK_FALSE(input.isActive());
		CHECK(input.stop());
		CHECK(input.transitions == 1);

		input.accept = true;
		REQUIRE(input.start());
		CHECK(input.start());
		CHECK(input.isActive());
		CHECK(input.transitions == 2);
		input.setSceneCaretRect({ 42, 90, 1, 24 });
		const int32 placements = input.placements;
		input.setSceneCaretRect({ 42, 90, 1, 24 });
		input.update();
		CHECK(input.placements == placements);

		input.pushChar(U'R');
		input.setEditingText(U"未確定", { 2, 2 });
		input.update();
		input.accept = false;
		CHECK_FALSE(input.stop());
		CHECK(input.isActive());
		CHECK(input.getRawInput() == U"R");
		input.pushText(U"遅延");
		input.accept = true;
		REQUIRE(input.stop());
		CHECK(input.stop());
		CHECK(input.transitions == 4);
		CHECK(input.getRawInput().isEmpty());
		CHECK(input.getEditingText().isEmpty());
		CHECK(input.getEditingSelection() == TextRange{});
		REQUIRE(input.start());
		input.update();
		CHECK(input.getRawInput().isEmpty());
		CHECK(input.getEditingText().isEmpty());
	}

	TEST_CASE("TextInput.partial_commit_and_preedit_persist_across_frames")
	{
		TestTextInput input;
		REQUIRE(input.start());
		String text = U"A";
		input.setEditingText(U"とうきょうと", { 0, 5 });
		input.update();
		CHECK(input.getRawInput().isEmpty());
		CHECK(input.getEditingSelection() == TextRange{ 0, 5 });
		input.update();
		CHECK(input.getEditingText() == U"とうきょうと");

		input.pushText(U"東京");
		input.setEditingText(U"と", { 1, 1 });
		CHECK(input.getRawInput().isEmpty());
		input.update();
		CHECK(input.getRawInput() == U"東京");
		CHECK(input.getEditingText() == U"と");
		CHECK(input.getEditingSelection() == TextRange{ 1, 1 });
		CHECK(input.updateText(text, 1, TextInputMode::Default) == 3);
		input.setEditingText(U"");
		input.update();
		CHECK(input.getRawInput().isEmpty());
		CHECK(input.getEditingText().isEmpty());
		CHECK(text == U"A東京");
	}

	TEST_CASE("TextInput.update_text_order_modes_and_grapheme_deletion")
	{
		TestTextInput input;
		REQUIRE(input.start());
		String text = U"Aか\u3099👩‍🚀B";
		input.pushText(U"\b\x7F猫😀");
		input.update();
		CHECK(input.updateText(text, 3, TextInputMode::Default) == 3);
		CHECK(text == U"A猫😀B");
		CHECK(input.updateText(text, 50, TextInputMode::Default) == text.size());
		CHECK(text == U"A猫😀B");

		input.pushText(U"\r\t\b\x7F\x1B");
		input.update();
		CHECK(input.updateText(text, 2, TextInputMode::SingleLine) == 1);
		CHECK(text == U"AB");
		input.pushText(U"猫\b\r\tZ");
		input.update();
		CHECK(input.updateText(text, 1, TextInputMode::DenyControl) == 3);
		CHECK(text == U"A猫ZB");
		input.pushText(U"\b\t\r");
		input.update();
		CHECK(input.updateText(text, 0, TextInputMode::AllowEnter | TextInputMode::AllowBackSpace) == 1);
		CHECK(text == U"\nA猫ZB");

		text = U"禰\U000E0100\r\n";
		input.pushText(U"\b\b\b\x7F");
		input.update();
		CHECK(input.updateText(text, 99, TextInputMode::Default) == 0);
		CHECK(text.isEmpty());

		input.pushText(U"1\r\n2\n3");
		input.update();
		CHECK(input.updateText(text, 0, TextInputMode::Default) == 5);
		CHECK(text == U"1\n2\n3");

		text = U"👩🚀!";
		input.pushText(U"\u200D");
		input.update();
		CHECK(input.updateText(text, 1, TextInputMode::Default) == 3);
		CHECK(text == U"👩‍🚀!");
	}

	TEST_CASE("TextInput.hard_breaks_follow_allow_enter")
	{
		TestTextInput input;
		REQUIRE(input.start());
		const Font font{ 30 };
		const auto check = [&](const TextInputMode mode, const StringView expected)
		{
			constexpr StringView raw = U"\u2028A\u2029B\r\nC\v\f\u0085D\tE\u2028";
			input.pushText(raw);
			input.update();
			String text;
			CHECK(input.updateText(text, 0, mode) == expected.size());
			CHECK(text == expected);
			CHECK(input.getRawInput() == raw);
			if (not (mode & TextInputMode::AllowEnter))
			{
				CHECK(TextLine{ font, text });
			}
		};

		check(TextInputMode::SingleLine, U"ABCDE");
		check(TextInputMode::DenyControl, U"ABCDE");
		check(TextInputMode::SingleLine | TextInputMode::AllowTab, U"ABCD\tE");
		check(TextInputMode::AllowEnter, U"\u2028A\u2029B\nCDE\u2028");
		check(TextInputMode::Default, U"\u2028A\u2029B\nCD\tE\u2028");

		String text = U"A\u2028B";
		input.pushText(U"か\u3099\u2029\bZ");
		input.setEditingText(U"未確定");
		input.update();
		CHECK(input.updateText(text, 1, TextInputMode::SingleLine) == 2);
		CHECK(text == U"AZ\u2028B");
		CHECK(input.getEditingText() == U"未確定");
	}

	TEST_CASE("TextInput.joined_grapheme_before_next_command")
	{
		TestTextInput input;
		REQUIRE(input.start());
		String text = U"👩🚀!";
		input.pushText(U"\u200D\x7F");
		input.update();
		CHECK(input.updateText(text, 1, TextInputMode::Default) == 3);
		CHECK(text == U"👩‍🚀");

		text = U"か\t\u3099X";
		input.pushText(U"\b!");
		input.update();
		CHECK(input.updateText(text, 2, TextInputMode::Default) == 3);
		CHECK(text == U"か\u3099!X");
	}

	TEST_CASE("TextInput.public_api_without_gui")
	{
		REQUIRE_FALSE(TextInput::IsActive());
		const ScopeExit cleanup{ [] { TextInput::Stop(); } };
		REQUIRE(TextInput::Start());
		CHECK(TextInput::IsActive());
		auto& input = *SIV3D_ENGINE(TextInput);
		input.pushText(U"明日は");
		input.setEditingText(U"あめ", { 0, 2 });
		input.update();
		String text;
		TextInput::UpdateText(text);
		CHECK(text == U"明日は");
		CHECK(TextInput::GetEditingText() == U"あめ");
		CHECK(TextInput::GetEditingSelection() == TextRange{ 0, 2 });
		CHECK(TextInput::GetRawInput() == text);
		CHECK(TextInput::UpdateText(text, 0) == 0);
		CHECK(text == U"明日は");
		input.pushText(U"雨");
		input.pushChar(U'\r');
		input.pushChar(U'\t');
		input.update();
		TextInput::UpdateText(text);
		CHECK(text == U"明日は雨\n\t");
		CHECK(TextInput::GetEditingText().isEmpty());
		CHECK(TextInput::Stop());
		CHECK_FALSE(TextInput::IsActive());
	}

	TEST_CASE("TextInput.termination_keeps_physical_history_and_close")
	{
		TestTextInput input;
		CUserAction actions;
		constexpr uint32 keys = (UserAction::EscapeKeyDown | UserAction::AnyKeyDown);
		actions.setTerminationTriggers(keys | UserAction::CloseButtonClicked);
		REQUIRE(input.start());
		input.update();
		actions.reportUserActions(keys);
		REQUIRE(input.stop());
		CHECK(actions.pollTermination(input.ownsKeyboardThisFrame()) == TerminationAction::None);
		CHECK(actions.getPreviousUserActions() == keys);
		input.update();
		actions.reportUserActions(keys);
		CHECK(actions.pollTermination(input.ownsKeyboardThisFrame()) == TerminationAction::Immediate);
		REQUIRE(input.start());
		actions.reportUserActions(keys | UserAction::CloseButtonClicked);
		CHECK(actions.pollTermination(input.ownsKeyboardThisFrame()) == TerminationAction::Immediate);
		actions.reportUserActions(keys | UserAction::SystemExitCalled);
		CHECK(actions.pollTermination(input.ownsKeyboardThisFrame()) == TerminationAction::AfterFrame);
	}

	TEST_CASE("TextInput.utf16_offsets_and_letterbox_geometry")
	{
		constexpr std::u16string_view text = u"A😀か\u3099";
		CHECK(detail::TextInputRange(text, 1, 3) == TextRange{ 1, 2 });
		CHECK(detail::TextInputRange(text, 2, 2) == TextRange{ 1, 1 });
		CHECK(detail::TextInputRange(text, 3, 100) == TextRange{ 2, 4 });
		CHECK(detail::TextInputRange(u"", 2, 3) == TextRange{});
		CHECK(detail::TextInputClientRect({ 4, 8, 1, 20 }, 1.5, { 100, 0 }) == Rect{ 106, 12, 2, 30 });
		CHECK(detail::TextInputClientRect({ 0, 0, 0, 0 }, 0.5, { 0, 10 }) == Rect{ 0, 10, 1, 1 });
	}
}
