// SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

/// Where the main menu's parts go on a screen (docs/12-ui-hud-and-console.md, section 4): what its mouse
/// reaches and what draws it read one layout, the menus' design (cs.client:menuDesign) on the screen, the
/// game's name at its top left and the items down its left, the last a fixed way over its foot, where the
/// original lists its menu's; and the centered panel an item opens.
export module cs.client:mainMenuLayout;

import std;
import nx.core;
import nx.rhi;
import nx.ui;
import :menuDesign;

export namespace cs {

/// How many tabs a page of the menu has across it: the options'.
inline constexpr std::size_t kPageTabs = 5;

struct ChoiceMenuLayout {
    nx::ui::PixelRect bounds{};
    std::size_t rows = 0;

    [[nodiscard]] auto item(std::size_t index) const noexcept -> nx::ui::PixelRect;
};

/// The main menu's parts on a screen.
class MainMenuLayout {
public:
    /// The menu of `items` items on a screen of `size`.
    MainMenuLayout(nx::rhi::Extent2d size, std::size_t items) noexcept;

    /// `units` of the design's on this screen (MenuScale::pixels).
    [[nodiscard]] inline auto pixels(MenuUnits units) const noexcept -> nx::Pixels {
        return scale.pixels(units);
    }

    /// The whole screen, which the menu covers.
    [[nodiscard]] inline auto screen() const noexcept -> const nx::ui::PixelRect& { return screenRect; }
    /// The logo's top left.
    [[nodiscard]] inline auto title() const noexcept -> const nx::ui::PixelPoint& { return titlePoint; }
    /// The item at `index`, from the top.
    [[nodiscard]] auto item(std::size_t index) const noexcept -> nx::ui::PixelRect;
    /// The item the point at `x`, `y` is over, in fractions of a pixel from the screen's top left (where the
    /// mouse is); none when it is over none.
    [[nodiscard]] auto itemAt(float x, float y) const noexcept -> std::optional<std::size_t>;
    /// Where the keys are told: their line's top left.
    [[nodiscard]] inline auto hints() const noexcept -> const nx::ui::PixelPoint& { return hintsPoint; }

    /// The page an item opens, centered on the screen.
    [[nodiscard]] inline auto page() const noexcept -> const nx::ui::PixelRect& { return pageRect; }
    /// Where the page's name is written: its line's top left.
    [[nodiscard]] auto pageTitle() const noexcept -> nx::ui::PixelPoint;
    /// Reserves space beside the options list for the crosshair preview.
    [[nodiscard]] auto withCrosshairPreview() const noexcept -> MainMenuLayout;
    [[nodiscard]] auto crosshairPreview() const noexcept -> nx::ui::PixelRect;
    /// How many rows of a list the page shows at once, one at least.
    [[nodiscard]] auto listRows() const noexcept -> std::size_t;
    /// The row at `row` of those the page's list shows, from the top.
    [[nodiscard]] auto listRow(std::size_t row) const noexcept -> nx::ui::PixelRect;
    /// The row of the list the point at `x`, `y` is over (as itemAt); none when it is over none.
    [[nodiscard]] auto listRowAt(float x, float y) const noexcept -> std::optional<std::size_t>;
    /// What shows how far the list is scrolled, down its right: the part of its track that stands for the
    /// rows shown, from `first`, of `count`; none when the list shows them all.
    [[nodiscard]] auto listThumb(std::size_t first, std::size_t count) const noexcept
        -> std::optional<nx::ui::PixelRect>;
    /// The tab at `index` of `kPageTabs`, across the page between its name and its list.
    [[nodiscard]] auto optionTab(std::size_t index) const noexcept -> nx::ui::PixelRect;
    /// What changes the setting on the row at `row` of the list: the right of the row.
    [[nodiscard]] auto optionControl(std::size_t row) const noexcept -> nx::ui::PixelRect;
    [[nodiscard]] auto optionField(std::size_t row) const noexcept -> nx::ui::PixelRect;
    [[nodiscard]] auto choiceMenu(std::size_t row, std::size_t count) const noexcept -> ChoiceMenuLayout;
    /// The track of a slider on the row at `row`: the left of what changes its setting, its value written
    /// after it.
    [[nodiscard]] auto optionTrack(std::size_t row) const noexcept -> nx::ui::PixelRect;
    /// What does what the page is for, at its foot on the right.
    [[nodiscard]] auto confirmButton() const noexcept -> nx::ui::PixelRect;
    /// What goes back to the items, before it: the options' Cancel.
    [[nodiscard]] auto backButton() const noexcept -> nx::ui::PixelRect;
    /// The options' OK, before Cancel; their Apply is confirmButton.
    [[nodiscard]] auto okButton() const noexcept -> nx::ui::PixelRect;

private:
    MenuScale scale;
    std::size_t itemCount = 0;
    nx::ui::PixelRect screenRect{};
    nx::ui::PixelPoint titlePoint{};
    nx::ui::PixelRect firstItem{};
    nx::ui::PixelPoint hintsPoint{};
    nx::ui::PixelRect pageRect{};
    nx::Pixels previewSpace{};
};

/// Where the dialog that tells a map is loading goes on a screen: centered across it under the logo, what
/// it is doing written over a bar of how far it is, and the button that stops it beside the bar.
class LoadingLayout {
public:
    explicit LoadingLayout(nx::rhi::Extent2d size) noexcept;

    [[nodiscard]] inline auto pixels(MenuUnits units) const noexcept -> nx::Pixels {
        return scale.pixels(units);
    }
    [[nodiscard]] inline auto dialog() const noexcept -> const nx::ui::PixelRect& { return dialogRect; }
    /// The top left of its title's line.
    [[nodiscard]] auto title() const noexcept -> nx::ui::PixelPoint;
    /// The top left of the line that tells what it is doing.
    [[nodiscard]] auto status() const noexcept -> nx::ui::PixelPoint;
    [[nodiscard]] inline auto bar() const noexcept -> const nx::ui::PixelRect& { return barRect; }
    [[nodiscard]] inline auto cancel() const noexcept -> const nx::ui::PixelRect& { return cancelRect; }

private:
    MenuScale scale;
    nx::ui::PixelRect dialogRect{};
    nx::ui::PixelRect barRect{};
    nx::ui::PixelRect cancelRect{};
};

} // namespace cs
