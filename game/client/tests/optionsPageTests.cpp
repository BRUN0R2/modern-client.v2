// SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

// The options of the main menu: their tabs and rows, what the keys and the mouse change, how a slider's
// value is written, and the page on the menu.

#include <gtest/gtest.h>

import std;
import nx.core;
import nx.platform;
import nx.rhi;
import nx.ui;
import cs.shared;
import cs.client;

namespace {

using cs::OptionCategory;
using cs::OptionsOutcome;
using cs::OptionsTexts;
using nx::platform::Key;
using nx::platform::KeyChanged;
using nx::platform::MouseButton;
using nx::platform::MouseButtonChanged;
using nx::platform::MouseMoved;
using nx::platform::MousePosition;

constexpr nx::rhi::Extent2d kScreen{.width = 1920, .height = 1080};
constexpr MousePosition kNowhere{.x = 1900.0F, .y = 10.0F};

/// What the options of the tests set.
struct Settings {
    float sensitivity = 3.0F;
    bool isMouseReversed = false;
    float volume = 0.5F;
};

/// The options over `settings`: a slider and a switch on the mouse's tab, a slider on the audio's.
[[nodiscard]] auto optionsOf(Settings& settings) -> std::vector<cs::OptionRow> {
    return {{.category = OptionCategory::Mouse,
             .name = &OptionsTexts::sensitivity,
             .control = cs::OptionSlider{.value = [&settings] { return settings.sensitivity; },
                                         .set = [&settings](float value) { settings.sensitivity = value; },
                                         .minimum = 1.0F,
                                         .maximum = 5.0F,
                                         .step = 0.5F}},
            {.category = OptionCategory::Mouse,
             .name = &OptionsTexts::reverseMouse,
             .control = cs::OptionSwitch{.isOn = [&settings] { return settings.isMouseReversed; },
                                         .set = [&settings](bool isOn) { settings.isMouseReversed = isOn; }}},
            {.category = OptionCategory::Audio,
             .name = &OptionsTexts::volume,
             .control = cs::OptionSlider{.value = [&settings] { return settings.volume; },
                                         .set = [&settings](float value) { settings.volume = value; },
                                         .minimum = 0.0F,
                                         .maximum = 1.0F,
                                         .step = 0.25F,
                                         .style = cs::OptionValueStyle::Percent}}};
}

[[nodiscard]] auto pressed(Key key, bool isRepeat = false) -> nx::platform::WindowEvent {
    return KeyChanged{.key = key, .isDown = true, .isRepeat = isRepeat};
}

[[nodiscard]] auto middleOf(const nx::ui::PixelRect& rect) -> MousePosition {
    return {.x = static_cast<float>((rect.x + (rect.wide / 2)).value()),
            .y = static_cast<float>((rect.y + (rect.tall / 2)).value())};
}

/// The options over `settings`, open, with what the tests send them.
struct Opened {
    explicit Opened(Settings& settings) : page{optionsOf(settings)} { page.open(); }

    auto press(Key key, bool isRepeat = false) -> OptionsOutcome {
        return page.handle(pressed(key, isRepeat), kNowhere, layout);
    }
    auto mouse(const nx::platform::WindowEvent& event, MousePosition cursor) -> OptionsOutcome {
        return page.handle(event, cursor, layout);
    }
    /// What the page shows on the list of the screen.
    [[nodiscard]] auto shown() const -> cs::OptionsFrame { return page.frame(layout.listRows()); }

    cs::MainMenuLayout layout{kScreen, 2};
    cs::OptionsPage page;
};

constexpr MouseButtonChanged kLeftDown{.button = MouseButton::Left, .isDown = true};
constexpr MouseButtonChanged kLeftUp{.button = MouseButton::Left, .isDown = false};

TEST(OptionsPageTest, CrosshairEditsPreviewBeforeTheyApplyAndReopeningDiscardsUnappliedEdits) {
    cs::CrosshairStyle active{.type = cs::CrosshairType::Tee};
    const auto draft = std::make_shared<cs::CrosshairStyle>();
    cs::OptionsPage page{
        {{.category = OptionCategory::Game,
          .name = &OptionsTexts::crosshairDot,
          .control = cs::OptionSwitch{.isOn = [draft] { return draft->hasDot; },
                                      .set = [draft](bool value) { draft->hasDot = value; }}}},
        {.draft = draft,
         .read = [&active] { return active; },
         .apply = [&active](const cs::CrosshairStyle& style) { active = style; }}};
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto tab = layout.optionTab(static_cast<std::size_t>(OptionCategory::Game));
    const auto row = layout.withCrosshairPreview().listRow(0);
    const auto click = [&](const nx::ui::PixelRect& rect) {
        return page.handle(kLeftDown, middleOf(rect), layout);
    };
    const auto frame = [&] {
        return page.frame(layout.listRows());
    };

    page.open();
    EXPECT_EQ(click(tab), OptionsOutcome::Stays);
    EXPECT_EQ(frame().crosshairPreview, active);
    EXPECT_FALSE(frame().canApply);

    EXPECT_EQ(click(row), OptionsOutcome::Stays);
    ASSERT_TRUE(frame().crosshairPreview);
    EXPECT_TRUE(frame().crosshairPreview->hasDot);
    EXPECT_FALSE(active.hasDot);
    EXPECT_TRUE(frame().canApply);

    EXPECT_EQ(click(layout.confirmButton()), OptionsOutcome::Stays);
    EXPECT_TRUE(active.hasDot);
    EXPECT_FALSE(frame().canApply);
    EXPECT_EQ(click(row), OptionsOutcome::Stays);
    EXPECT_EQ(click(layout.backButton()), OptionsOutcome::GoesBack);
    page.open();
    EXPECT_EQ(click(tab), OptionsOutcome::Stays);
    EXPECT_EQ(frame().crosshairPreview, active);
    EXPECT_FALSE(frame().canApply);
}

TEST(OptionsPageTest, OpensOnItsFirstTabWithTheTabsSelected) {
    Settings settings;
    Opened options{settings};
    EXPECT_EQ(options.shown().category, OptionCategory::Game);
    for (int press = 0; press < 3; ++press) {
        std::ignore = options.press(Key::Right);
    }
    const cs::OptionsFrame frame = options.shown();
    EXPECT_EQ(frame.category, OptionCategory::Mouse);
    EXPECT_EQ(frame.selectedRow, std::nullopt);
    ASSERT_EQ(frame.rows.size(), 2U);
    EXPECT_EQ(frame.rows[0].name, &OptionsTexts::sensitivity);
    const auto* const slider = std::get_if<cs::ShownSlider>(&frame.rows[0].control);
    ASSERT_NE(slider, nullptr);
    EXPECT_FLOAT_EQ(slider->value, 3.0F);
    EXPECT_FLOAT_EQ(slider->share, 0.5F) << "halfway from 1 to 5";
    EXPECT_EQ(frame.rows[1].control, (cs::ShownControl{cs::ShownSwitch{}}));
}

TEST(OptionsPageTest, LeftAndRightChangeTheTabWhileTheTabsAreSelected) {
    Settings settings;
    Opened options{settings};
    EXPECT_EQ(options.press(Key::Left), OptionsOutcome::Stays);
    EXPECT_EQ(options.shown().category, OptionCategory::Game) << "the first stays the first";
    std::ignore = options.press(Key::Right);
    const cs::OptionsFrame audio = options.shown();
    EXPECT_EQ(audio.category, OptionCategory::Audio);
    ASSERT_EQ(audio.rows.size(), 1U);
    EXPECT_EQ(audio.rows[0].name, &OptionsTexts::volume);
    std::ignore = options.press(Key::Right);
    EXPECT_EQ(options.shown().category, OptionCategory::Video);
    std::ignore = options.press(Key::Right);
    EXPECT_EQ(options.shown().category, OptionCategory::Mouse);
    for (int press = 0; press < 5; ++press) {
        std::ignore = options.press(Key::Right);
    }
    EXPECT_EQ(options.shown().category, OptionCategory::Keyboard) << "the last stays the last";
    EXPECT_TRUE(options.shown().rows.empty());
    std::ignore = options.press(Key::Down);
    EXPECT_EQ(options.shown().selectedRow, std::nullopt) << "a tab of no rows selects none";
    EXPECT_FLOAT_EQ(settings.sensitivity, 3.0F);
}

TEST(OptionsPageTest, TheArrowsSelectARowAndChangeIt) {
    Settings settings;
    Opened options{settings};
    for (int press = 0; press < 3; ++press) {
        std::ignore = options.press(Key::Right);
    }
    std::ignore = options.press(Key::Down);
    EXPECT_EQ(options.shown().selectedRow, 0U);
    std::ignore = options.press(Key::Right);
    EXPECT_FLOAT_EQ(settings.sensitivity, 3.5F) << "a step up";
    std::ignore = options.press(Key::Left);
    std::ignore = options.press(Key::Left, true);
    EXPECT_FLOAT_EQ(settings.sensitivity, 2.5F) << "a key held goes on";
    for (int press = 0; press < 10; ++press) {
        std::ignore = options.press(Key::Left);
    }
    EXPECT_FLOAT_EQ(settings.sensitivity, 1.0F) << "no lower than its least";
    EXPECT_EQ(options.shown().category, OptionCategory::Mouse) << "the tab stays, a row selected";

    std::ignore = options.press(Key::Down);
    std::ignore = options.press(Key::Down);
    EXPECT_EQ(options.shown().selectedRow, 1U) << "the last stays the last";
    std::ignore = options.press(Key::Right);
    EXPECT_TRUE(settings.isMouseReversed);
    std::ignore = options.press(Key::Left);
    EXPECT_FALSE(settings.isMouseReversed) << "either way switches it over";
    std::ignore = options.press(Key::Enter);
    EXPECT_TRUE(settings.isMouseReversed);
    std::ignore = options.press(Key::Enter, true);
    EXPECT_TRUE(settings.isMouseReversed) << "a key held switches nothing more";

    std::ignore = options.press(Key::Up);
    std::ignore = options.press(Key::Enter);
    EXPECT_FLOAT_EQ(settings.sensitivity, 1.0F) << "Enter leaves a slider as it is";
    std::ignore = options.press(Key::Up);
    EXPECT_EQ(options.shown().selectedRow, std::nullopt) << "the tabs are above the first row";
}

TEST(OptionsPageTest, TheMouseShowsATabSwitchesASwitchAndDragsASlider) {
    Settings settings;
    Opened options{settings};
    const cs::MainMenuLayout& layout = options.layout;
    std::ignore =
        options.mouse(kLeftDown, middleOf(layout.optionTab(static_cast<std::size_t>(OptionCategory::Mouse))));
    EXPECT_EQ(options.mouse(MouseMoved{}, middleOf(layout.listRow(1))), OptionsOutcome::Stays);
    EXPECT_EQ(options.shown().selectedRow, 1U);
    std::ignore = options.mouse(kLeftDown, middleOf(layout.listRow(1)));
    EXPECT_TRUE(settings.isMouseReversed);
    std::ignore = options.mouse(kLeftUp, middleOf(layout.listRow(1)));
    EXPECT_TRUE(settings.isMouseReversed) << "coming up switches nothing";

    const nx::ui::PixelRect track = layout.optionTrack(0);
    const float trackY = middleOf(track).y;
    const auto at = [&](float share) {
        return MousePosition{.x = static_cast<float>(track.x.value()) +
                                  (share * static_cast<float>(track.wide.value())),
                             .y = trackY};
    };
    std::ignore = options.mouse(kLeftDown, at(1.0F));
    EXPECT_FLOAT_EQ(settings.sensitivity, 5.0F) << "set to where it is pressed";
    std::ignore = options.mouse(MouseMoved{}, at(0.26F));
    EXPECT_FLOAT_EQ(settings.sensitivity, 2.0F) << "and on as it moves, to the nearest step";
    std::ignore = options.mouse(MouseMoved{}, MousePosition{.x = 0.0F, .y = 0.0F});
    EXPECT_FLOAT_EQ(settings.sensitivity, 1.0F) << "held past its end, it stays at its least";
    std::ignore = options.mouse(kLeftUp, at(0.26F));
    std::ignore = options.mouse(MouseMoved{}, at(1.0F));
    EXPECT_FLOAT_EQ(settings.sensitivity, 1.0F) << "let go, it follows no more";
    std::ignore = options.mouse(kLeftDown, middleOf(layout.listRow(0)));
    EXPECT_FLOAT_EQ(settings.sensitivity, 1.0F) << "pressed on its name, it does not change";

    std::ignore =
        options.mouse(kLeftDown, middleOf(layout.optionTab(static_cast<std::size_t>(OptionCategory::Audio))));
    EXPECT_EQ(options.shown().category, OptionCategory::Audio);
    EXPECT_EQ(options.shown().selectedRow, std::nullopt);
    std::ignore = options.mouse(MouseMoved{}, middleOf(layout.listRow(1)));
    EXPECT_EQ(options.shown().selectedRow, std::nullopt) << "a row the tab does not have";
}

/// The keys of the actions of the tests: those each has, and the events given to the one that waits.
struct Actions {
    std::vector<std::string> keys;
    std::vector<nx::platform::WindowEvent> given;
};

/// `count` actions on the keyboard's tab over `actions`: each takes a key going down as its key, by the
/// number of its position, and no other event.
[[nodiscard]] auto actionsOf(Actions& actions, std::size_t count) -> std::vector<cs::OptionRow> {
    actions.keys.assign(count, "");
    std::vector<cs::OptionRow> rows;
    for (std::size_t index = 0; index < count; ++index) {
        rows.push_back(
            {.category = OptionCategory::Keyboard,
             .name = &OptionsTexts::jump,
             .control = cs::OptionKeys{.keys = [&actions, index] { return actions.keys[index]; },
                                       .bind =
                                           [&actions, index](const nx::platform::WindowEvent& event) {
                                               actions.given.push_back(event);
                                               const auto* const key = std::get_if<KeyChanged>(&event);
                                               if (key == nullptr || !key->isDown) {
                                                   return false;
                                               }
                                               actions.keys[index] =
                                                   std::format("KEY{}", std::to_underlying(key->key));
                                               return true;
                                           },
                                       .clear = [&actions, index] { actions.keys[index].clear(); }}});
    }
    return rows;
}

TEST(OptionsPageTest, AnActionWaitsForItsKeyAndTakesTheNextOne) {
    Actions actions;
    cs::OptionsPage page{actionsOf(actions, 3)};
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    const auto keysOf = [&](std::size_t row) {
        return std::get<cs::ShownKeys>(page.frame(layout.listRows()).rows[row].control);
    };
    page.open();
    for (int press = 0; press < 4; ++press) {
        std::ignore = send(pressed(Key::Right));
    }
    ASSERT_EQ(page.frame(layout.listRows()).category, OptionCategory::Keyboard);
    std::ignore = send(pressed(Key::Down));
    std::ignore = send(pressed(Key::Down));
    EXPECT_FALSE(page.isWaitingForKey());
    EXPECT_EQ(keysOf(1), (cs::ShownKeys{}));

    std::ignore = send(pressed(Key::Enter));
    EXPECT_TRUE(page.isWaitingForKey());
    EXPECT_TRUE(keysOf(1).isWaited);
    EXPECT_FALSE(keysOf(0).isWaited);
    std::ignore = send(KeyChanged{.key = Key::Enter, .isDown = false});
    std::ignore = send(MouseMoved{}, middleOf(layout.listRow(0)));
    EXPECT_TRUE(page.isWaitingForKey()) << "what presses no key leaves it waiting";
    EXPECT_EQ(page.frame(layout.listRows()).selectedRow, 1U) << "and the mouse selects nothing meanwhile";

    EXPECT_EQ(send(pressed(Key::Down)), OptionsOutcome::Stays);
    EXPECT_FALSE(page.isWaitingForKey());
    EXPECT_EQ(keysOf(1).keys, std::format("KEY{}", std::to_underlying(Key::Down)))
        << "even a key of the page's";
    EXPECT_EQ(page.frame(layout.listRows()).selectedRow, 1U) << "which did nothing else";

    std::ignore = send(pressed(Key::Enter));
    EXPECT_EQ(send(pressed(Key::Escape)), OptionsOutcome::Stays) << "Escape leaves the action, not the page";
    EXPECT_FALSE(page.isWaitingForKey());
    EXPECT_EQ(keysOf(1).keys, std::format("KEY{}", std::to_underlying(Key::Down))) << "as it was";

    std::ignore = send(pressed(Key::Delete));
    EXPECT_EQ(keysOf(1).keys, "") << "Delete takes its keys";
    std::ignore = send(pressed(Key::Left));
    std::ignore = send(pressed(Key::Right));
    EXPECT_EQ(page.frame(layout.listRows()).category, OptionCategory::Keyboard) << "an action has no steps";

    actions.given.clear();
    std::ignore = send(kLeftDown, middleOf(layout.listRow(2)));
    EXPECT_TRUE(page.isWaitingForKey()) << "the button it is pressed with has it wait";
    EXPECT_TRUE(actions.given.empty()) << "and is not given to it";
    std::ignore = send(kLeftUp, middleOf(layout.listRow(2)));
    EXPECT_TRUE(page.isWaitingForKey());
    EXPECT_EQ(actions.given.size(), 1U) << "what follows is";
}

TEST(OptionsPageTest, AButtonIsPressedByEnterOrTheMouseAndByNothingElse) {
    Actions actions;
    std::vector<cs::OptionRow> rows = actionsOf(actions, 1);
    std::size_t presses = 0;
    rows.push_back(
        {.category = OptionCategory::Keyboard,
         .name = &OptionsTexts::defaultKeys,
         .control = cs::OptionButton{.label = &OptionsTexts::restore, .press = [&presses] { ++presses; }}});
    cs::OptionsPage page{std::move(rows)};
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    page.open();
    for (int press = 0; press < 4; ++press) {
        std::ignore = send(pressed(Key::Right));
    }
    std::ignore = send(pressed(Key::Down));
    std::ignore = send(pressed(Key::Down));
    const cs::OptionsFrame frame = page.frame(layout.listRows());
    ASSERT_EQ(frame.selectedRow, 1U);
    EXPECT_EQ(frame.rows[1].name, &OptionsTexts::defaultKeys);
    EXPECT_EQ(frame.rows[1].control, cs::ShownControl{cs::ShownButton{.label = &OptionsTexts::restore}});

    std::ignore = send(pressed(Key::Left));
    std::ignore = send(pressed(Key::Right));
    std::ignore = send(pressed(Key::Delete));
    std::ignore = send(pressed(Key::Enter, true));
    EXPECT_EQ(presses, 0U) << "a button has no steps and no keys, and Enter held does not press it again";

    std::ignore = send(pressed(Key::Enter));
    EXPECT_EQ(presses, 1U);
    EXPECT_FALSE(page.isWaitingForKey()) << "it waits for nothing";
    EXPECT_FALSE(page.isTyping());
    std::ignore = send(kLeftDown, middleOf(layout.listRow(1)));
    std::ignore = send(kLeftUp, middleOf(layout.listRow(1)));
    EXPECT_EQ(presses, 2U) << "the left button pressed on its row presses it";
    EXPECT_EQ(page.frame(layout.listRows()).selectedRow, 1U);
}

TEST(OptionsPageTest, AListLongerThanThePageScrolls) {
    Actions actions;
    const cs::MainMenuLayout layout{kScreen, 2};
    const std::size_t listRows = layout.listRows();
    const std::size_t count = listRows + 5;
    cs::OptionsPage page{actionsOf(actions, count)};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    page.open();
    for (int press = 0; press < 4; ++press) {
        std::ignore = send(pressed(Key::Right));
    }
    cs::OptionsFrame frame = page.frame(listRows);
    EXPECT_EQ(frame.rows.size(), listRows);
    EXPECT_EQ(frame.first, 0U);
    EXPECT_EQ(frame.count, count);

    for (std::size_t press = 0; press < count + 2; ++press) {
        std::ignore = send(pressed(Key::Down));
    }
    frame = page.frame(listRows);
    EXPECT_EQ(frame.first, 5U) << "the list follows what is selected";
    EXPECT_EQ(frame.selectedRow, listRows - 1) << "the last stays the last";

    std::ignore = send(nx::platform::MouseWheelMoved{.dy = 1.0F});
    frame = page.frame(listRows);
    EXPECT_EQ(frame.first, 2U) << "three rows a notch";
    EXPECT_EQ(frame.selectedRow, std::nullopt) << "what is selected scrolled out of sight";
    std::ignore = send(nx::platform::MouseWheelMoved{.dy = 9.0F});
    EXPECT_EQ(page.frame(listRows).first, 0U) << "no further than its top";

    std::ignore = send(nx::platform::MouseWheelMoved{.dy = -1.0F});
    std::ignore = send(kLeftDown, middleOf(layout.listRow(0)));
    EXPECT_TRUE(page.isWaitingForKey());
    std::ignore = send(pressed(Key::Space));
    EXPECT_EQ(actions.keys[3], std::format("KEY{}", std::to_underlying(Key::Space)))
        << "the row pressed is the action scrolled to it";
    EXPECT_EQ(page.frame(2).rows.size(), 2U) << "a shorter list shows fewer";
}

TEST(OptionsPageTest, AChoiceGoesAroundItsValuesWrittenByTheirTextsOrAsTheyAre) {
    using cs::ChoiceText;
    std::optional<std::size_t> chosen = 1;
    cs::OptionsPage page{{{.category = OptionCategory::Game,
                           .name = &OptionsTexts::fidelity,
                           .control = cs::OptionChoice{
                               .values = {ChoiceText{&OptionsTexts::fidelityLegacy},
                                          ChoiceText{&OptionsTexts::fidelityEnhanced}, ChoiceText{"high"}},
                               .chosen = [&] { return chosen; },
                               .choose = [&](std::size_t index) { chosen = index; }}}}};
    const auto showing = [](ChoiceText text) {
        return cs::ShownControl{cs::ShownChoice{.chosen = std::move(text)}};
    };
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    const auto shown = [&] {
        return page.frame(layout.listRows());
    };
    page.open();
    EXPECT_EQ(shown().rows[0].control, showing(&OptionsTexts::fidelityEnhanced))
        << "by its text, which the menu writes in the player's language as it draws";

    std::ignore = send(pressed(Key::Down));
    std::ignore = send(pressed(Key::Right));
    EXPECT_EQ(chosen, 2U);
    EXPECT_EQ(shown().rows[0].control, showing("high")) << "as it is";
    std::ignore = send(pressed(Key::Right));
    EXPECT_EQ(chosen, 0U) << "past the last, the first";
    std::ignore = send(pressed(Key::Left));
    EXPECT_EQ(chosen, 2U) << "before the first, the last";
    std::ignore = send(pressed(Key::Enter));
    EXPECT_EQ(chosen, 0U) << "Enter takes it to its next value";
    std::ignore = send(kLeftDown, middleOf(layout.listRow(0)));
    EXPECT_EQ(chosen, 1U) << "and so does the mouse";

    chosen.reset(); // set to none of its values, as the console may
    EXPECT_EQ(shown().rows[0].control, cs::ShownControl{cs::ShownChoice{}}) << "it shows none chosen";
    std::ignore = send(pressed(Key::Left));
    EXPECT_EQ(chosen, 2U) << "going back from none, the last";
    chosen.reset();
    std::ignore = send(pressed(Key::Right));
    EXPECT_EQ(chosen, 0U) << "going on from none, the first";
}

TEST(OptionsPageTest, AChoiceMenuScrollsAndOnlyChangesTheValueWhenAnItemIsPicked) {
    std::size_t chosen = 0;
    bool fixed = false;
    constexpr std::size_t kChoices = 12;
    std::vector<cs::ChoiceText> values(kChoices, cs::ChoiceText{"1280x720"});
    cs::OptionsPage page{
        {{.category = OptionCategory::Video,
          .name = &OptionsTexts::resolution,
          .control = cs::OptionChoice{
              .values = std::move(values),
              .chosen = [&] { return std::optional{chosen}; },
              .choose = [&](std::size_t index) { chosen = index; },
              .fixedValue = [&]() -> std::optional<cs::ChoiceText> {
                  return fixed ? std::optional<cs::ChoiceText>{&OptionsTexts::automaticResolution}
                               : std::nullopt;
              },
              .opensMenu = true}}}};
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    const auto popup = [&] {
        return page.frame(layout.listRows()).choiceMenu;
    };
    const auto field = middleOf(layout.optionField(0));
    page.open();
    std::ignore =
        send(kLeftDown, middleOf(layout.optionTab(static_cast<std::size_t>(OptionCategory::Video))));
    auto label = middleOf(layout.listRow(0));
    label.x = static_cast<float>(layout.listRow(0).x.value() + 30);
    std::ignore = send(kLeftDown, label);
    EXPECT_FALSE(popup());

    std::ignore = send(kLeftDown, field);
    ASSERT_TRUE(popup());
    EXPECT_EQ(popup()->values.size(), kChoices);
    EXPECT_EQ(popup()->chosen, 0U);
    const auto menu = layout.choiceMenu(0, kChoices);
    ASSERT_GT(menu.rows, 0U);
    ASSERT_LT(menu.rows, kChoices);
    const auto lastItem = middleOf(menu.item(menu.rows - 1));
    std::ignore = send(nx::platform::MouseWheelMoved{.dy = -12.0F}, lastItem);
    EXPECT_EQ(popup()->highlighted, kChoices - 1);
    EXPECT_EQ(chosen, 0U);
    std::ignore = send(kLeftDown, lastItem);
    EXPECT_EQ(chosen, kChoices - 1);
    EXPECT_FALSE(popup());

    std::ignore = send(pressed(Key::Enter));
    std::ignore = send(pressed(Key::Up));
    EXPECT_EQ(send(pressed(Key::Escape)), OptionsOutcome::Stays);
    EXPECT_FALSE(popup());
    EXPECT_EQ(chosen, kChoices - 1);
    std::ignore = send(pressed(Key::Enter));
    std::ignore = send(pressed(Key::Up));
    std::ignore = send(pressed(Key::Enter));
    EXPECT_EQ(chosen, kChoices - 2);
    EXPECT_FALSE(popup());

    std::ignore = send(kLeftDown, field);
    EXPECT_EQ(send(kLeftDown, middleOf(layout.confirmButton())), OptionsOutcome::Stays);
    EXPECT_FALSE(popup());
    EXPECT_EQ(chosen, kChoices - 2);

    fixed = true;
    std::ignore = send(kLeftDown, field);
    EXPECT_FALSE(popup());
    EXPECT_EQ(chosen, kChoices - 2);
}

TEST(OptionsPageTest, ATextEditCanBeCancelledOrFinishedWithoutEnter) {
    constexpr std::size_t kMostBytes = 8;
    std::string name = "Player";
    cs::OptionsPage page{
        {{.category = OptionCategory::Game,
          .name = &OptionsTexts::playerName,
          .control = cs::OptionText{.text = [&] { return name; },
                                    .accepts =
                                        [](std::string_view text) {
                                            return !text.empty() && text.size() <= kMostBytes &&
                                                   !text.contains('"');
                                        },
                                    .set = [&](std::string text) { name = std::move(text); }}}}};
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    const auto typedOf = [](std::string_view text) {
        return nx::platform::WindowEvent{nx::platform::TextEntered{.text = std::string{text}}};
    };
    const auto shown = [&] {
        return page.frame(layout.listRows()).rows[0].control;
    };
    page.open();
    EXPECT_EQ(shown(), cs::ShownControl{cs::ShownText{.text = "Player"}});

    std::ignore = send(pressed(Key::Down));
    std::ignore = send(pressed(Key::Enter));
    ASSERT_TRUE(page.isTyping());
    EXPECT_EQ(shown(), (cs::ShownControl{cs::ShownText{.text = "Player", .cursorBytes = 6}})) << "after it";
    std::ignore = send(typedOf("X"));
    std::ignore = send(typedOf("\""));
    std::ignore = send(typedOf("YZ"));
    EXPECT_EQ(std::get<cs::ShownText>(shown()).text, "PlayerX") << "nothing its setting would refuse";
    std::ignore = send(pressed(Key::Left));
    std::ignore = send(pressed(Key::Backspace));
    EXPECT_EQ(shown(), (cs::ShownControl{cs::ShownText{.text = "PlayeX", .cursorBytes = 5}}));
    std::ignore = send(kLeftDown, middleOf(layout.optionControl(0)));
    EXPECT_TRUE(page.isTyping()) << "clicking the same field keeps editing";
    EXPECT_EQ(std::get<cs::ShownText>(shown()).text, "PlayeX");
    std::ignore = send(pressed(Key::Escape));
    EXPECT_FALSE(page.isTyping());
    EXPECT_EQ(name, "Player") << "left as it was";

    std::ignore = send(pressed(Key::Enter));
    for (std::size_t erased = 0; erased < name.size(); ++erased) {
        std::ignore = send(pressed(Key::Backspace));
    }
    EXPECT_EQ(send(pressed(Key::Tab)), OptionsOutcome::Stays);
    EXPECT_FALSE(page.isTyping());
    EXPECT_EQ(name, "Player") << "leaving a rejected draft keeps the previous name";

    std::ignore = send(kLeftDown, middleOf(layout.optionControl(0)));
    for (std::size_t erased = 0; erased < name.size(); ++erased) {
        std::ignore = send(pressed(Key::Backspace));
    }
    std::ignore = send(typedOf("Ana"));
    EXPECT_EQ(send(kLeftDown, middleOf(layout.okButton())), OptionsOutcome::GoesBack);
    EXPECT_FALSE(page.isTyping());
    EXPECT_EQ(name, "Ana") << "the same click on OK saves the name and closes the page";
    EXPECT_EQ(shown(), cs::ShownControl{cs::ShownText{.text = "Ana"}});
}

TEST(OptionsPageTest, EscapeAndItsButtonGoBack) {
    Settings settings;
    Opened options{settings};
    EXPECT_EQ(options.press(Key::Escape, true), OptionsOutcome::Stays);
    EXPECT_EQ(options.press(Key::Escape), OptionsOutcome::GoesBack);
    EXPECT_EQ(options.mouse(kLeftDown, middleOf(options.layout.okButton())), OptionsOutcome::GoesBack);
    EXPECT_EQ(options.mouse(kLeftDown, middleOf(options.layout.backButton())), OptionsOutcome::GoesBack);
    EXPECT_EQ(options.mouse(kLeftDown, middleOf(options.layout.confirmButton())), OptionsOutcome::Stays)
        << "Apply stays";
    EXPECT_EQ(options.mouse(MouseButtonChanged{.button = MouseButton::Right, .isDown = true},
                            middleOf(options.layout.okButton())),
              OptionsOutcome::Stays);
}

TEST(OptionsPageTest, CancelPutsBackTheSettingsAsTheyStoodAndApplyRemembersThem) {
    Settings settings;
    Settings remembered;
    std::size_t restored = 0;
    cs::OptionsPage page{optionsOf(settings),
                         {.read = {},
                          .apply = {},
                          .remember = [&] { remembered = settings; },
                          .changed = [&] { return settings.volume != remembered.volume; },
                          .restore =
                              [&] {
                                  settings = remembered;
                                  ++restored;
                              }}};
    const cs::MainMenuLayout layout{kScreen, 2};
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return page.handle(event, cursor, layout);
    };
    page.open();
    std::ignore = send(pressed(Key::Right)); // audio
    std::ignore = send(pressed(Key::Down));
    std::ignore = send(pressed(Key::Right));
    EXPECT_FLOAT_EQ(settings.volume, 0.75F) << "a change is heard as it is made";
    EXPECT_TRUE(page.frame(layout.listRows()).canApply);

    EXPECT_EQ(send(kLeftDown, middleOf(layout.confirmButton())), OptionsOutcome::Stays);
    EXPECT_FALSE(page.frame(layout.listRows()).canApply) << "applied: remembered";
    std::ignore = send(pressed(Key::Right));
    EXPECT_FLOAT_EQ(settings.volume, 1.0F);

    EXPECT_EQ(send(pressed(Key::Escape)), OptionsOutcome::GoesBack);
    EXPECT_EQ(restored, 1U);
    EXPECT_FLOAT_EQ(settings.volume, 0.75F) << "as it was applied";
}

TEST(OptionsPageTest, ASlidersValueIsWrittenAsItsSettingReads) {
    EXPECT_EQ(cs::sliderText({.value = 3.0F}), "3.0");
    EXPECT_EQ(cs::sliderText({.value = 2.55F}), "2.5");
    EXPECT_EQ(cs::sliderText({.value = 100.0F, .style = cs::OptionValueStyle::Whole}), "100");
    EXPECT_EQ(cs::sliderText({.value = 0.7F, .style = cs::OptionValueStyle::Percent}), "70%");
    EXPECT_EQ(cs::sliderText({.value = 0.0F, .style = cs::OptionValueStyle::Percent}), "0%");
}

TEST(OptionsPageTest, ItsItemOpensItOnTheMenuAndEscapeGoesBackToTheItems) {
    Settings settings;
    const cs::MainMenuLook look{
        .font = {.regular = "Barlow", .strong = "Barlow SemiBold"},
        .background = "resource/BackgroundLayout.txt",
        .items = {{.action = cs::MainMenuAction::Options, .listed = cs::MainMenuListing::Always},
                  {.action = cs::MainMenuAction::Quit, .listed = cs::MainMenuListing::Always}}};
    cs::MainMenu menu{look, {}, optionsOf(settings)};
    menu.open(cs::MenuGame::None);
    const auto send = [&](const nx::platform::WindowEvent& event, MousePosition cursor = kNowhere) {
        return menu.handle(event, cursor, kScreen, cs::MenuGame::None);
    };
    EXPECT_EQ(menu.frameOf(cs::MenuGame::None, kScreen).options, std::nullopt);
    EXPECT_EQ(send(pressed(Key::Enter)), std::nullopt) << "the item opens its page, and asks for nothing";
    ASSERT_TRUE(menu.showsOptions());
    ASSERT_TRUE(menu.frameOf(cs::MenuGame::None, kScreen).options.has_value());

    EXPECT_FALSE(menu.takesEveryKey());
    for (int press = 0; press < 3; ++press) {
        EXPECT_EQ(send(pressed(Key::Right)), std::nullopt);
    }
    EXPECT_EQ(send(pressed(Key::Down)), std::nullopt);
    EXPECT_EQ(send(pressed(Key::Right)), std::nullopt);
    EXPECT_FLOAT_EQ(settings.sensitivity, 3.5F) << "the keys are the page's";
    EXPECT_EQ(menu.selected(), cs::MainMenuAction::Options) << "the item whose page is open stays selected";

    const cs::MainMenuLayout layout{kScreen, 2};
    EXPECT_EQ(send(kLeftDown, middleOf(layout.optionTrack(0))), std::nullopt);
    EXPECT_EQ(send(kLeftUp, middleOf(layout.optionTrack(0))), std::nullopt);
    EXPECT_FLOAT_EQ(settings.sensitivity, 3.0F) << "and so is the mouse off the items";

    EXPECT_EQ(send(pressed(Key::Escape)), std::nullopt);
    EXPECT_FALSE(menu.showsOptions());
    EXPECT_TRUE(menu.isOpen());

    std::ignore = send(pressed(Key::Enter));
    ASSERT_TRUE(menu.showsOptions());
    EXPECT_EQ(send(kLeftDown, middleOf(layout.item(1))), std::nullopt);
    EXPECT_TRUE(menu.showsOptions()) << "the options panel blocks the items behind it";
    std::ignore = send(pressed(Key::Escape));
    const auto quit = send(kLeftDown, middleOf(layout.item(1)));
    ASSERT_TRUE(quit.has_value());
    EXPECT_EQ(quit->action, cs::MainMenuAction::Quit) << "another item chosen leaves the page";
    EXPECT_FALSE(menu.showsOptions());
}

TEST(OptionsPageTest, OnTheMenuATextTypedTakesEveryKeyAndWhatIsTyped) {
    std::string name = "Player";
    const cs::MainMenuLook look{
        .font = {.regular = "Barlow", .strong = "Barlow SemiBold"},
        .background = "resource/BackgroundLayout.txt",
        .items = {{.action = cs::MainMenuAction::Options, .listed = cs::MainMenuListing::Always}}};
    cs::MainMenu menu{
        look,
        {},
        {{.category = OptionCategory::Game,
          .name = &OptionsTexts::playerName,
          .control = cs::OptionText{.text = [&] { return name; },
                                    .accepts = [](std::string_view) { return true; },
                                    .set = [&](std::string text) { name = std::move(text); }}}}};
    menu.open(cs::MenuGame::None);
    const auto send = [&](const nx::platform::WindowEvent& event) {
        return menu.handle(event, kNowhere, kScreen, cs::MenuGame::None);
    };
    std::ignore = send(pressed(Key::Enter));
    std::ignore = send(pressed(Key::Down));
    std::ignore = send(pressed(Key::Enter));
    ASSERT_TRUE(menu.isTyping());
    EXPECT_TRUE(menu.takesEveryKey()) << "the console's key types too";
    std::ignore = send(nx::platform::TextEntered{.text = "2"});
    std::ignore = send(pressed(Key::Enter));
    EXPECT_FALSE(menu.isTyping());
    EXPECT_EQ(name, "Player2") << "what is typed reaches the page through the menu";
}

TEST(MainMenuLayoutTest, TheOptionsTabsAndControlsStandInThePage) {
    for (const nx::rhi::Extent2d size : {nx::rhi::Extent2d{.width = 640, .height = 480}, kScreen,
                                         nx::rhi::Extent2d{.width = 3440, .height = 1440}}) {
        const cs::MainMenuLayout layout{size, 4};
        const nx::ui::PixelRect& page = layout.page();
        const nx::ui::PixelRect first = layout.optionTab(0);
        const nx::ui::PixelRect last = layout.optionTab(cs::kPageTabs - 1);
        EXPECT_GT(first.x, page.x) << size.width;
        EXPECT_LT(last.x + last.wide, page.x + page.wide + nx::Pixels{1});
        EXPECT_GT(layout.optionTab(1).x, first.x + first.wide - nx::Pixels{1}) << "none over another";
        EXPECT_LE(first.y + first.tall, layout.listRow(0).y) << "the tabs over the rows";
        const nx::ui::PixelRect row = layout.listRow(0);
        const nx::ui::PixelRect control = layout.optionControl(0);
        const nx::ui::PixelRect track = layout.optionTrack(0);
        EXPECT_GT(control.x, row.x);
        EXPECT_LE(control.x + control.wide, row.x + row.wide);
        EXPECT_EQ(track.x, control.x);
        EXPECT_LT(track.x + track.wide, control.x + control.wide) << "room for the value after the track";
        EXPECT_GT(track.wide, nx::Pixels{0});
    }
}

} // namespace
