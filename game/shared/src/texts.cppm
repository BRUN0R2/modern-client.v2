// SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

/// What the game writes to the player, in the player's language (docs/12-ui-hud-and-console.md, section
/// 7; ADR-0035): a field for each text, so that a text the code asks for and no language has does not
/// build, and a language's file, data/cstrike/locale/<language>.toml, that must write every one of them.
export module cs.shared:texts;

import std;
import nx.core;
import nx.meta;
import nx.data;

export namespace cs {

/// Why the texts of a language could not be read.
enum class TextsError : std::uint8_t {
    UnknownLanguage, ///< The language is no tag, or has no file among the game's data (cause).
    DataInvalid, ///< Its file lacks a text, writes one empty or has one the game does not ask for (cause).
};

/// What the main menu writes: its items, the page of a new game, the loading screen, and the keys its foot
/// tells with what they do.
struct MainMenuTexts {
    std::string resumeGame{};
    std::string disconnect{};
    std::string newGame{};
    std::string options{};
    std::string quit{};
    std::string map{};
    std::string noMaps{};
    std::string start{};
    std::string back{};
    std::string loading{};
    // What the loading tells it is doing, step by step, and the button that stops it.
    std::string loadingMap{};
    std::string loadingGame{};
    std::string loadingLevel{};
    std::string loadingNavigation{};
    std::string loadingScene{};
    std::string cancelLoading{};
    std::string keyUpDown{};
    std::string keyEnter{};
    std::string keyEscape{};
    std::string select{};
    std::string choose{};
    std::string resume{};
    std::string play{};
    std::string goBack{};
    std::string keyLeftRight{};
    std::string change{};
    std::string keyDelete{};
    std::string clear{};
};

/// What the options write: their tabs, their settings, how a switch stands, and the actions the keys run,
/// with what an action that waits for its key and one that has none say.
struct OptionsTexts {
    std::string mouse{};
    std::string keyboard{};
    std::string audio{};
    std::string video{};
    std::string game{};
    std::string action{};
    std::string keys{};
    std::string alternateKey{};
    std::string done{};
    std::string sensitivity{};
    std::string reverseMouse{};
    std::string volume{};
    std::string playUnfocused{};
    std::string maxFps{};
    std::string windowMode{};
    std::string resolution{};
    std::string automaticResolution{};
    std::string windowed{};
    std::string borderless{};
    std::string fullscreen{};
    std::string vsync{};
    std::string gamma{};
    std::string brightness{};
    std::string fidelity{};
    std::string fidelityLegacy{};
    std::string fidelityEnhanced{};
    std::string language{};
    std::string languageEnglish{};
    std::string languagePortuguese{};
    std::string playerName{};
    std::string crosshairTab{};
    std::string crosshairPreview{};
    std::string crosshairIdle{};
    std::string crosshairFiring{};
    std::string apply{};
    std::string ok{};
    std::string cancel{};
    std::string applyKey{};
    std::string crosshairType{};
    std::string crosshairStatic{};
    std::string crosshairDynamic{};
    std::string crosshairTee{};
    std::string crosshairDotOnly{};
    std::string crosshairFollowRecoil{};
    std::string crosshairGap{};
    std::string crosshairThickness{};
    std::string crosshairDot{};
    std::string crosshairOutline{};
    std::string bulletTracers{};
    std::string crosshairSize{};
    std::string crosshairAuto{};
    std::string crosshairSmall{};
    std::string crosshairMedium{};
    std::string crosshairLarge{};
    std::string crosshairTranslucent{};
    std::string crosshairRed{};
    std::string crosshairGreen{};
    std::string crosshairBlue{};
    std::string showFps{};
    std::string drawHud{};
    std::string autoSwitch{};
    std::string rightHand{};
    std::string weaponOffsetX{};
    std::string weaponOffsetY{};
    std::string weaponOffsetZ{};
    std::string on{};
    std::string off{};
    std::string pressAKey{};
    std::string noKey{};
    std::string moveForward{};
    std::string moveBack{};
    std::string moveLeft{};
    std::string moveRight{};
    std::string jump{};
    std::string duck{};
    std::string walk{};
    std::string use{};
    std::string fire{};
    std::string secondaryFire{};
    std::string reload{};
    std::string lastWeapon{};
    std::string buyMenu{};
    std::string buyEquipment{};
    std::string chooseTeam{};
    std::string buyPrimaryAmmo{};
    std::string buyPistolAmmo{};
    std::string rebuy{};
    std::string showScores{};
    std::string toggleConsole{};
    std::string noclip{};
    std::string defaultKeys{};
    std::string restore{};
};

/// What the scoreboard writes: the teams' names, the columns' heads, how many of a team live ("3/4 alive"),
/// how many play (one, or more), and how a row says its player is dead.
struct ScoreboardTexts {
    std::string terrorists{};
    std::string counterTerrorists{};
    std::string player{};
    std::string health{};
    std::string money{};
    std::string kills{};
    std::string deaths{};
    std::string alive{};
    std::string players{};
    std::string onePlayer{};
    std::string dead{};

    [[nodiscard]] inline auto operator==(const ScoreboardTexts&) const noexcept -> bool = default;
};

/// What the team and appearance menus write (cs.client:teamMenu), and why a team cannot be joined.
struct TeamMenuTexts {
    std::string chooseTeam{};
    std::string terrorists{};
    std::string counterTerrorists{};
    std::string autoSelect{};
    std::string chooseCharacter{};
    std::string cancel{};
    std::string terroristsFull{};
    std::string counterTerroristsFull{};
    std::string tooManyTerrorists{};
    std::string tooManyCounterTerrorists{};
    std::string onlyOneTeamChange{};

    [[nodiscard]] inline auto operator==(const TeamMenuTexts&) const noexcept -> bool = default;
};

/// What the player is told as the weapon in hand switches the way it fires (WeaponAlternate::onMode): one
/// of each cs::FireMode.
struct WeaponTexts {
    std::string semiAutomatic{};
    std::string fullAutomatic{};
    std::string burstFire{};

    [[nodiscard]] inline auto operator==(const WeaponTexts&) const noexcept -> bool = default;
};

/// Every text of the game, by the part that writes it.
struct Texts {
    MainMenuTexts mainMenu{};
    OptionsTexts options{};
    ScoreboardTexts scoreboard{};
    TeamMenuTexts teamMenu{};
    WeaponTexts weapons{};
};

/// Whether `language` is a language tag a file can be named after: letters, digits and `-` between them
/// ("en", "pt-BR"), so that a name from a cvar never reaches outside the folder of the languages.
[[nodiscard]] auto isLanguageTag(std::string_view language) noexcept -> bool;

/// Reads `text`, the file `sourceName` of a language: every text, none empty, and none the game does not
/// ask for. Errors: DataInvalid.
[[nodiscard]] auto readTexts(std::string_view text, std::string_view sourceName)
    -> nx::Result<Texts, TextsError>;

/// The languages `data`, the project's data/ folder, has the game's texts in: the names of its
/// cstrike/locale/<language>.toml files, in the order of the alphabet. Errors: UnknownLanguage (the folder
/// cannot be read).
[[nodiscard]] auto languagesOf(const std::filesystem::path& data)
    -> nx::Result<std::vector<std::string>, TextsError>;

/// The game's texts in `language`, from `data`, the project's data/ folder. Errors: UnknownLanguage, its
/// detail the languages there are; DataInvalid.
[[nodiscard]] auto openTexts(const std::filesystem::path& data, std::string_view language)
    -> nx::Result<Texts, TextsError>;

/// What asking for the texts of a language did (PlayerTexts::ask).
enum class LanguageAsked : std::uint8_t {
    Same, ///< The language asked for last: nothing was read.
    Read, ///< Another: its texts were read in place of those there were.
};

/// The game's texts in the player's language (ADR-0036): read as they open, and again as another language is
/// asked for, among those the project's data/ folder has.
class PlayerTexts {
public:
    /// The texts of `language` from `folder`, the project's data/ folder, and the languages it has. Errors:
    /// those of languagesOf and openTexts.
    [[nodiscard]] static auto open(std::filesystem::path folder, std::string_view language)
        -> nx::Result<PlayerTexts, TextsError>;

    /// The texts, in the language read last; at the same place as long as it is not moved.
    [[nodiscard]] inline auto written() const noexcept -> const Texts& { return texts; }
    /// The languages the data has, as it opened, in the order of the alphabet (languagesOf).
    [[nodiscard]] inline auto languages() const noexcept -> std::span<const std::string> { return tags; }

    /// Asks for the texts of `language`: read in place of those there are when it is another language than
    /// the one asked for last. Errors: those of openTexts; the texts stay those there were, and the language
    /// is not read again until another is asked for.
    [[nodiscard]] auto ask(std::string_view language) -> nx::Result<LanguageAsked, TextsError>;

private:
    PlayerTexts(std::filesystem::path folder, std::vector<std::string> found, std::string language,
                Texts read) noexcept;

    std::filesystem::path data;
    std::vector<std::string> tags;
    std::string asked; ///< The language asked for last, read or not.
    Texts texts;
};

} // namespace cs

template <>
struct nx::meta::Description<cs::MainMenuTexts> {
    static constexpr std::string_view kName = "cs::MainMenuTexts";
    static constexpr std::tuple kFields{
        nx::meta::field<&cs::MainMenuTexts::resumeGame>("resumeGame"),
        nx::meta::field<&cs::MainMenuTexts::disconnect>("disconnect"),
        nx::meta::field<&cs::MainMenuTexts::newGame>("newGame"),
        nx::meta::field<&cs::MainMenuTexts::options>("options"),
        nx::meta::field<&cs::MainMenuTexts::quit>("quit"),
        nx::meta::field<&cs::MainMenuTexts::map>("map"),
        nx::meta::field<&cs::MainMenuTexts::noMaps>("noMaps"),
        nx::meta::field<&cs::MainMenuTexts::start>("start"),
        nx::meta::field<&cs::MainMenuTexts::back>("back"),
        nx::meta::field<&cs::MainMenuTexts::loading>("loading"),
        nx::meta::field<&cs::MainMenuTexts::loadingMap>("loadingMap"),
        nx::meta::field<&cs::MainMenuTexts::loadingGame>("loadingGame"),
        nx::meta::field<&cs::MainMenuTexts::loadingLevel>("loadingLevel"),
        nx::meta::field<&cs::MainMenuTexts::loadingNavigation>("loadingNavigation"),
        nx::meta::field<&cs::MainMenuTexts::loadingScene>("loadingScene"),
        nx::meta::field<&cs::MainMenuTexts::cancelLoading>("cancelLoading"),
        nx::meta::field<&cs::MainMenuTexts::keyUpDown>("keyUpDown"),
        nx::meta::field<&cs::MainMenuTexts::keyEnter>("keyEnter"),
        nx::meta::field<&cs::MainMenuTexts::keyEscape>("keyEscape"),
        nx::meta::field<&cs::MainMenuTexts::select>("select"),
        nx::meta::field<&cs::MainMenuTexts::choose>("choose"),
        nx::meta::field<&cs::MainMenuTexts::resume>("resume"),
        nx::meta::field<&cs::MainMenuTexts::play>("play"),
        nx::meta::field<&cs::MainMenuTexts::goBack>("goBack"),
        nx::meta::field<&cs::MainMenuTexts::keyLeftRight>("keyLeftRight"),
        nx::meta::field<&cs::MainMenuTexts::change>("change"),
        nx::meta::field<&cs::MainMenuTexts::keyDelete>("keyDelete"),
        nx::meta::field<&cs::MainMenuTexts::clear>("clear"),
    };
};

template <>
struct nx::meta::Description<cs::ScoreboardTexts> {
    static constexpr std::string_view kName = "cs::ScoreboardTexts";
    static constexpr std::tuple kFields{
        nx::meta::field<&cs::ScoreboardTexts::terrorists>("terrorists"),
        nx::meta::field<&cs::ScoreboardTexts::counterTerrorists>("counterTerrorists"),
        nx::meta::field<&cs::ScoreboardTexts::player>("player"),
        nx::meta::field<&cs::ScoreboardTexts::health>("health"),
        nx::meta::field<&cs::ScoreboardTexts::money>("money"),
        nx::meta::field<&cs::ScoreboardTexts::kills>("kills"),
        nx::meta::field<&cs::ScoreboardTexts::deaths>("deaths"),
        nx::meta::field<&cs::ScoreboardTexts::alive>("alive"),
        nx::meta::field<&cs::ScoreboardTexts::players>("players"),
        nx::meta::field<&cs::ScoreboardTexts::onePlayer>("onePlayer"),
        nx::meta::field<&cs::ScoreboardTexts::dead>("dead"),
    };
};

template <>
struct nx::meta::Description<cs::OptionsTexts> {
    static constexpr std::string_view kName = "cs::OptionsTexts";
    static constexpr std::tuple kFields{
        nx::meta::field<&cs::OptionsTexts::mouse>("mouse"),
        nx::meta::field<&cs::OptionsTexts::keyboard>("keyboard"),
        nx::meta::field<&cs::OptionsTexts::audio>("audio"),
        nx::meta::field<&cs::OptionsTexts::video>("video"),
        nx::meta::field<&cs::OptionsTexts::game>("game"),
        nx::meta::field<&cs::OptionsTexts::action>("action"),
        nx::meta::field<&cs::OptionsTexts::keys>("keys"),
        nx::meta::field<&cs::OptionsTexts::alternateKey>("alternateKey"),
        nx::meta::field<&cs::OptionsTexts::done>("done"),
        nx::meta::field<&cs::OptionsTexts::sensitivity>("sensitivity"),
        nx::meta::field<&cs::OptionsTexts::reverseMouse>("reverseMouse"),
        nx::meta::field<&cs::OptionsTexts::volume>("volume"),
        nx::meta::field<&cs::OptionsTexts::playUnfocused>("playUnfocused"),
        nx::meta::field<&cs::OptionsTexts::maxFps>("maxFps"),
        nx::meta::field<&cs::OptionsTexts::windowMode>("windowMode"),
        nx::meta::field<&cs::OptionsTexts::resolution>("resolution"),
        nx::meta::field<&cs::OptionsTexts::automaticResolution>("automaticResolution"),
        nx::meta::field<&cs::OptionsTexts::windowed>("windowed"),
        nx::meta::field<&cs::OptionsTexts::borderless>("borderless"),
        nx::meta::field<&cs::OptionsTexts::fullscreen>("fullscreen"),
        nx::meta::field<&cs::OptionsTexts::vsync>("vsync"),
        nx::meta::field<&cs::OptionsTexts::gamma>("gamma"),
        nx::meta::field<&cs::OptionsTexts::brightness>("brightness"),
        nx::meta::field<&cs::OptionsTexts::fidelity>("fidelity"),
        nx::meta::field<&cs::OptionsTexts::fidelityLegacy>("fidelityLegacy"),
        nx::meta::field<&cs::OptionsTexts::fidelityEnhanced>("fidelityEnhanced"),
        nx::meta::field<&cs::OptionsTexts::language>("language"),
        nx::meta::field<&cs::OptionsTexts::languageEnglish>("languageEnglish"),
        nx::meta::field<&cs::OptionsTexts::languagePortuguese>("languagePortuguese"),
        nx::meta::field<&cs::OptionsTexts::playerName>("playerName"),
        nx::meta::field<&cs::OptionsTexts::crosshairTab>("crosshairTab"),
        nx::meta::field<&cs::OptionsTexts::crosshairPreview>("crosshairPreview"),
        nx::meta::field<&cs::OptionsTexts::crosshairIdle>("crosshairIdle"),
        nx::meta::field<&cs::OptionsTexts::crosshairFiring>("crosshairFiring"),
        nx::meta::field<&cs::OptionsTexts::apply>("apply"),
        nx::meta::field<&cs::OptionsTexts::ok>("ok"),
        nx::meta::field<&cs::OptionsTexts::cancel>("cancel"),
        nx::meta::field<&cs::OptionsTexts::applyKey>("applyKey"),
        nx::meta::field<&cs::OptionsTexts::crosshairType>("crosshairType"),
        nx::meta::field<&cs::OptionsTexts::crosshairStatic>("crosshairStatic"),
        nx::meta::field<&cs::OptionsTexts::crosshairDynamic>("crosshairDynamic"),
        nx::meta::field<&cs::OptionsTexts::crosshairTee>("crosshairTee"),
        nx::meta::field<&cs::OptionsTexts::crosshairDotOnly>("crosshairDotOnly"),
        nx::meta::field<&cs::OptionsTexts::crosshairFollowRecoil>("crosshairFollowRecoil"),
        nx::meta::field<&cs::OptionsTexts::crosshairGap>("crosshairGap"),
        nx::meta::field<&cs::OptionsTexts::crosshairThickness>("crosshairThickness"),
        nx::meta::field<&cs::OptionsTexts::crosshairDot>("crosshairDot"),
        nx::meta::field<&cs::OptionsTexts::crosshairOutline>("crosshairOutline"),
        nx::meta::field<&cs::OptionsTexts::bulletTracers>("bulletTracers"),
        nx::meta::field<&cs::OptionsTexts::crosshairSize>("crosshairSize"),
        nx::meta::field<&cs::OptionsTexts::crosshairAuto>("crosshairAuto"),
        nx::meta::field<&cs::OptionsTexts::crosshairSmall>("crosshairSmall"),
        nx::meta::field<&cs::OptionsTexts::crosshairMedium>("crosshairMedium"),
        nx::meta::field<&cs::OptionsTexts::crosshairLarge>("crosshairLarge"),
        nx::meta::field<&cs::OptionsTexts::crosshairTranslucent>("crosshairTranslucent"),
        nx::meta::field<&cs::OptionsTexts::crosshairRed>("crosshairRed"),
        nx::meta::field<&cs::OptionsTexts::crosshairGreen>("crosshairGreen"),
        nx::meta::field<&cs::OptionsTexts::crosshairBlue>("crosshairBlue"),
        nx::meta::field<&cs::OptionsTexts::showFps>("showFps"),
        nx::meta::field<&cs::OptionsTexts::drawHud>("drawHud"),
        nx::meta::field<&cs::OptionsTexts::autoSwitch>("autoSwitch"),
        nx::meta::field<&cs::OptionsTexts::rightHand>("rightHand"),
        nx::meta::field<&cs::OptionsTexts::weaponOffsetX>("weaponOffsetX"),
        nx::meta::field<&cs::OptionsTexts::weaponOffsetY>("weaponOffsetY"),
        nx::meta::field<&cs::OptionsTexts::weaponOffsetZ>("weaponOffsetZ"),
        nx::meta::field<&cs::OptionsTexts::on>("on"),
        nx::meta::field<&cs::OptionsTexts::off>("off"),
        nx::meta::field<&cs::OptionsTexts::pressAKey>("pressAKey"),
        nx::meta::field<&cs::OptionsTexts::noKey>("noKey"),
        nx::meta::field<&cs::OptionsTexts::moveForward>("moveForward"),
        nx::meta::field<&cs::OptionsTexts::moveBack>("moveBack"),
        nx::meta::field<&cs::OptionsTexts::moveLeft>("moveLeft"),
        nx::meta::field<&cs::OptionsTexts::moveRight>("moveRight"),
        nx::meta::field<&cs::OptionsTexts::jump>("jump"),
        nx::meta::field<&cs::OptionsTexts::duck>("duck"),
        nx::meta::field<&cs::OptionsTexts::walk>("walk"),
        nx::meta::field<&cs::OptionsTexts::use>("use"),
        nx::meta::field<&cs::OptionsTexts::fire>("fire"),
        nx::meta::field<&cs::OptionsTexts::secondaryFire>("secondaryFire"),
        nx::meta::field<&cs::OptionsTexts::reload>("reload"),
        nx::meta::field<&cs::OptionsTexts::lastWeapon>("lastWeapon"),
        nx::meta::field<&cs::OptionsTexts::buyMenu>("buyMenu"),
        nx::meta::field<&cs::OptionsTexts::buyEquipment>("buyEquipment"),
        nx::meta::field<&cs::OptionsTexts::chooseTeam>("chooseTeam"),
        nx::meta::field<&cs::OptionsTexts::buyPrimaryAmmo>("buyPrimaryAmmo"),
        nx::meta::field<&cs::OptionsTexts::buyPistolAmmo>("buyPistolAmmo"),
        nx::meta::field<&cs::OptionsTexts::rebuy>("rebuy"),
        nx::meta::field<&cs::OptionsTexts::showScores>("showScores"),
        nx::meta::field<&cs::OptionsTexts::toggleConsole>("toggleConsole"),
        nx::meta::field<&cs::OptionsTexts::noclip>("noclip"),
        nx::meta::field<&cs::OptionsTexts::defaultKeys>("defaultKeys"),
        nx::meta::field<&cs::OptionsTexts::restore>("restore"),
    };
};

template <>
struct nx::meta::Description<cs::Texts> {
    static constexpr std::string_view kName = "cs::Texts";
    static constexpr std::tuple kFields{
        nx::meta::field<&cs::Texts::mainMenu>("mainMenu"),
        nx::meta::field<&cs::Texts::options>("options"),
        nx::meta::field<&cs::Texts::scoreboard>("scoreboard"),
        nx::meta::field<&cs::Texts::teamMenu>("teamMenu"),
        nx::meta::field<&cs::Texts::weapons>("weapons"),
    };
};

template <>
struct nx::meta::Description<cs::TeamMenuTexts> {
    static constexpr std::string_view kName = "cs::TeamMenuTexts";
    static constexpr std::tuple kFields{
        nx::meta::field<&cs::TeamMenuTexts::chooseTeam>("chooseTeam"),
        nx::meta::field<&cs::TeamMenuTexts::terrorists>("terrorists"),
        nx::meta::field<&cs::TeamMenuTexts::counterTerrorists>("counterTerrorists"),
        nx::meta::field<&cs::TeamMenuTexts::autoSelect>("autoSelect"),
        nx::meta::field<&cs::TeamMenuTexts::chooseCharacter>("chooseCharacter"),
        nx::meta::field<&cs::TeamMenuTexts::cancel>("cancel"),
        nx::meta::field<&cs::TeamMenuTexts::terroristsFull>("terroristsFull"),
        nx::meta::field<&cs::TeamMenuTexts::counterTerroristsFull>("counterTerroristsFull"),
        nx::meta::field<&cs::TeamMenuTexts::tooManyTerrorists>("tooManyTerrorists"),
        nx::meta::field<&cs::TeamMenuTexts::tooManyCounterTerrorists>("tooManyCounterTerrorists"),
        nx::meta::field<&cs::TeamMenuTexts::onlyOneTeamChange>("onlyOneTeamChange"),
    };
};

template <>
struct nx::meta::Description<cs::WeaponTexts> {
    static constexpr std::string_view kName = "cs::WeaponTexts";
    static constexpr std::tuple kFields{
        nx::meta::field<&cs::WeaponTexts::semiAutomatic>("semiAutomatic"),
        nx::meta::field<&cs::WeaponTexts::fullAutomatic>("fullAutomatic"),
        nx::meta::field<&cs::WeaponTexts::burstFire>("burstFire"),
    };
};
