#include "music_player_gui.h"
#include <sstream>
#include <iomanip>
#include <cmath>
#include <cctype>
#include <algorithm>

// =============================================================================
//  music_player_gui.cpp  --  redesigned, component-based presentation layer
// =============================================================================

// ---- layout constants: ONE place that defines the geometry ------------------
// The original code scattered magic numbers (50.f, 120.f, ...) across hundreds
// of setPosition calls. Naming the grid here means the whole layout can be
// reasoned about and tweaked centrally.
namespace {
    constexpr float WIN_W = 1280.f;
    constexpr float WIN_H = 820.f;

    constexpr float PAD       = 8.f;
    constexpr float PLAYER_H  = 92.f;
    constexpr float SIDEBAR_W = 232.f;

    const float CARD_Y    = PAD;                              // 8
    const float CARD_H    = WIN_H - PLAYER_H - PAD * 2.f;     // 712
    const float CONTENT_X = PAD + SIDEBAR_W + PAD;            // 248
    const float CONTENT_W = WIN_W - CONTENT_X - PAD;          // 1024
    const float PLAYER_Y  = WIN_H - PLAYER_H;                 // 728

    const float SIDEBAR_X = PAD;                              // 8

    // content song table
    const float COLS_Y    = CARD_Y + 150.f;                  // column labels
    const float LIST_TOP  = CARD_Y + 182.f;                  // first row top
    const float ROW_H     = 48.f;
    const float LIST_BOT  = CARD_Y + CARD_H - 14.f;

    // transport / player bar
    const float TP_Y      = PLAYER_Y + 30.f;                 // transport row
    const float PROG_W    = 460.f;
    const float PROG_X    = WIN_W / 2.f - PROG_W / 2.f;
    const float PROG_Y    = PLAYER_Y + 60.f;
    const float VOL_W     = 120.f;
    const float VOL_X     = WIN_W - 48.f - VOL_W;
    const float VOL_Y     = PLAYER_Y + 44.f;

    inline float clamp01(float v) { return std::max(0.f, std::min(1.f, v)); }

    // left-aligned text, vertically centred on centerY
    void drawLV(sf::RenderTarget& rt, sf::Text& t, float x, float centerY) {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(0.f, b.top + b.height / 2.f);
        t.setPosition(x, centerY);
        rt.draw(t);
    }
    // right-aligned text, vertically centred on centerY
    void drawRV(sf::RenderTarget& rt, sf::Text& t, float xRight, float centerY) {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width, b.top + b.height / 2.f);
        t.setPosition(xRight, centerY);
        rt.draw(t);
    }
    std::string ellipsize(const std::string& s, std::size_t n) {
        if (s.size() <= n) return s;
        return s.substr(0, n) + "...";
    }
}

// =============================================================================
//  Construction / setup
// =============================================================================
MusicPlayerGUI::MusicPlayerGUI(MusicPlayerLogic* appLogic)
    : window(sf::VideoMode(static_cast<unsigned>(WIN_W), static_cast<unsigned>(WIN_H)),
             "Resonance  -  Music Player",
             sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize),   // allow window resizing
      logic(appLogic) {
    window.setFramerateLimit(60);
    loadFontsAndCursors();
    setupLogin();
    setupSignup();
    setupMainApp();
}

void MusicPlayerGUI::loadFontsAndCursors() {
    // Prefer Segoe UI (clean, modern, ships with Windows). Fall back to Arial,
    // then a local file, so the app still runs if a font path differs.
    const char* regularCandidates[] = {
        "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf", "arial.ttf"
    };
    const char* boldCandidates[] = {
        "C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf", "arial.ttf"
    };
    for (const char* p : regularCandidates) if (fontRegular.loadFromFile(p)) break;
    for (const char* p : boldCandidates)    if (fontBold.loadFromFile(p))    break;

    // Hardware cursor swap: arrow normally, hand over clickable elements.
    bool h = handCursor.loadFromSystem(sf::Cursor::Hand);
    bool a = arrowCursor.loadFromSystem(sf::Cursor::Arrow);
    cursorsLoaded = h && a;
    if (cursorsLoaded) window.setMouseCursor(arrowCursor);
}

void MusicPlayerGUI::setupLogin() {
    loginTitle    = ui::makeText(fontBold, "Resonance", Theme::FontDisplay, Theme::TextPrimary);
    ui::centerOrigin(loginTitle);    loginTitle.setPosition(WIN_W / 2.f, 214.f);

    loginSubtitle = ui::makeText(fontRegular, "Log in to your library", Theme::FontBody, Theme::TextSecondary);
    ui::centerOrigin(loginSubtitle); loginSubtitle.setPosition(WIN_W / 2.f, 254.f);

    loginUser.init(fontRegular, "Username", { 360.f, 46.f }, Theme::FontBody);
    loginUser.setPosition(WIN_W / 2.f - 180.f, 300.f);
    loginPass.init(fontRegular, "Password", { 360.f, 46.f }, Theme::FontBody, /*password*/ true);
    loginPass.setPosition(WIN_W / 2.f - 180.f, 360.f);

    loginButton.init(fontBold, "Log In", { 360.f, 48.f }, 18,
                     Theme::Accent, Theme::AccentHover, Theme::TextOnAccent, Theme::RadiusPill);
    loginButton.setPosition(WIN_W / 2.f - 180.f, 432.f);

    loginSwitch = ui::makeText(fontRegular, "New here?  Create an account", Theme::FontSmall, Theme::TextSecondary);
    ui::centerOrigin(loginSwitch);   loginSwitch.setPosition(WIN_W / 2.f, 508.f);
}

void MusicPlayerGUI::setupSignup() {
    signupTitle    = ui::makeText(fontBold, "Create account", Theme::FontDisplay, Theme::TextPrimary);
    ui::centerOrigin(signupTitle);    signupTitle.setPosition(WIN_W / 2.f, 150.f);

    signupSubtitle = ui::makeText(fontRegular, "Join Resonance in a few seconds", Theme::FontBody, Theme::TextSecondary);
    ui::centerOrigin(signupSubtitle); signupSubtitle.setPosition(WIN_W / 2.f, 190.f);

    suUser.init(fontRegular, "Username (min 3 chars)", { 360.f, 46.f }, Theme::FontBody);
    suUser.setPosition(WIN_W / 2.f - 180.f, 238.f);
    suPass.init(fontRegular, "Password (min 6 chars)", { 360.f, 46.f }, Theme::FontBody, true);
    suPass.setPosition(WIN_W / 2.f - 180.f, 298.f);
    suConfirm.init(fontRegular, "Confirm password", { 360.f, 46.f }, Theme::FontBody, true);
    suConfirm.setPosition(WIN_W / 2.f - 180.f, 358.f);

    signupButton.init(fontBold, "Create account", { 360.f, 48.f }, 18,
                      Theme::Accent, Theme::AccentHover, Theme::TextOnAccent, Theme::RadiusPill);
    signupButton.setPosition(WIN_W / 2.f - 180.f, 430.f);

    signupSwitch = ui::makeText(fontRegular, "Already have an account?  Log in", Theme::FontSmall, Theme::TextSecondary);
    ui::centerOrigin(signupSwitch);   signupSwitch.setPosition(WIN_W / 2.f, 506.f);
}

void MusicPlayerGUI::setupMainApp() {
    searchField.init(fontRegular, "Search", { 240.f, 38.f }, Theme::FontBody);
    searchField.setPosition(CONTENT_X + CONTENT_W - 28.f - 240.f, CARD_Y + 26.f);

    newPlaylistField.init(fontRegular, "New playlist", { 132.f, 38.f }, Theme::FontSmall);
    newPlaylistField.setPosition(SIDEBAR_X + 12.f, 556.f);

    createButton.init(fontBold, "Add", { 60.f, 38.f }, Theme::FontSmall,
                      Theme::Accent, Theme::AccentHover, Theme::TextOnAccent, Theme::RadiusSm);
    createButton.setPosition(SIDEBAR_X + 152.f, 556.f);

    logoutButton.init(fontBold, "Log out", { 208.f, 40.f }, Theme::FontSmall,
                      Theme::SurfaceAlt, Theme::Danger, Theme::TextPrimary, Theme::RadiusSm);
    logoutButton.setPosition(SIDEBAR_X + 12.f, 664.f);

    // transport controls
    prevButton.init(ui::Icon::Prev, 16.f, Theme::SurfaceAlt, Theme::SurfaceHover,
                    Theme::TextSecondary, /*hasBg*/ false);
    playButton.init(ui::Icon::Play, 22.f, Theme::Accent, Theme::AccentHover,
                    Theme::TextOnAccent, /*hasBg*/ true);
    nextButton.init(ui::Icon::Next, 16.f, Theme::SurfaceAlt, Theme::SurfaceHover,
                    Theme::TextSecondary, /*hasBg*/ false);
    prevButton.setCenter(WIN_W / 2.f - 56.f, TP_Y);
    playButton.setCenter(WIN_W / 2.f,        TP_Y);
    nextButton.setCenter(WIN_W / 2.f + 56.f, TP_Y);
}

// =============================================================================
//  Geometry helpers (shared by drawing and hit-testing -> they can't drift)
// =============================================================================
sf::FloatRect MusicPlayerGUI::sidebarRect() const { return { SIDEBAR_X, CARD_Y, SIDEBAR_W, CARD_H }; }
sf::FloatRect MusicPlayerGUI::contentRect() const { return { CONTENT_X, CARD_Y, CONTENT_W, CARD_H }; }
sf::FloatRect MusicPlayerGUI::playerRect()  const { return { 0.f, PLAYER_Y, WIN_W, PLAYER_H }; }

sf::FloatRect MusicPlayerGUI::navAllRect()   const { return { SIDEBAR_X + 12.f, 80.f,  SIDEBAR_W - 24.f, 40.f }; }
sf::FloatRect MusicPlayerGUI::navQueueRect() const { return { SIDEBAR_X + 12.f, 128.f, SIDEBAR_W - 24.f, 40.f }; }

sf::FloatRect MusicPlayerGUI::playlistItemRect(int v) const {
    return { SIDEBAR_X + 12.f, 216.f + v * 40.f, SIDEBAR_W - 24.f, 38.f };
}
sf::FloatRect MusicPlayerGUI::songRowRect(int v) const {
    return { CONTENT_X + 14.f, LIST_TOP + v * ROW_H, CONTENT_W - 28.f, ROW_H - 6.f };
}
sf::FloatRect MusicPlayerGUI::progressTrackRect() const { return { PROG_X, PROG_Y, PROG_W, 5.f }; }
sf::FloatRect MusicPlayerGUI::volumeTrackRect()   const { return { VOL_X, VOL_Y, VOL_W, 5.f }; }

int MusicPlayerGUI::visiblePlaylistCount() const { return 8; }                 // PLAYLIST list area
int MusicPlayerGUI::visibleSongRows()      const { return static_cast<int>((LIST_BOT - LIST_TOP) / ROW_H); }

std::string MusicPlayerGUI::formatTime(sf::Time t) const {
    int total = static_cast<int>(t.asSeconds());
    if (total < 0) total = 0;
    int m = total / 60, s = total % 60;
    std::ostringstream o; o << m << ":" << std::setw(2) << std::setfill('0') << s;
    return o.str();
}

// =============================================================================
//  Event handling
// =============================================================================
void MusicPlayerGUI::handleEvents() {
    searchQuery = searchField.value;  // keep the query in sync with the field

    sf::Event e;
    while (window.pollEvent(e)) {
        if (e.type == sf::Event::Closed) { window.close(); return; }

        AppState st = logic->getAppState();

        if (e.type == sf::Event::TextEntered) {
            onTextEntered(e.text.unicode);
        }
        else if (e.type == sf::Event::KeyPressed) {
            if (st == AppState::Login) {
                if (e.key.code == sf::Keyboard::Enter)
                    logic->attemptLogin(loginUser.value, loginPass.value);
                else if (e.key.code == sf::Keyboard::Tab)
                    focusOnly(loginUser.focused ? &loginPass : &loginUser);
            }
            else if (st == AppState::Signup) {
                if (e.key.code == sf::Keyboard::Enter)
                    logic->attemptSignup(suUser.value, suPass.value, suConfirm.value);
                else if (e.key.code == sf::Keyboard::Tab)
                    focusOnly(suUser.focused ? &suPass : suPass.focused ? &suConfirm : &suUser);
            }
            else { // MainApp
                if (e.key.code == sf::Keyboard::Enter && newPlaylistField.focused) {
                    logic->createPlaylist(newPlaylistField.value);
                    newPlaylistField.clear();
                }
            }
        }
        else if (e.type == sf::Event::MouseButtonPressed) {
            sf::Vector2f m = window.mapPixelToCoords({ e.mouseButton.x, e.mouseButton.y });
            onMousePressed(m, e.mouseButton.button);
        }
        else if (e.type == sf::Event::MouseButtonReleased) {
            draggingProgress = draggingVolume = false;
        }
        else if (e.type == sf::Event::MouseMoved) {
            sf::Vector2f m = window.mapPixelToCoords({ e.mouseMove.x, e.mouseMove.y });
            if (draggingProgress) {
                auto tr = progressTrackRect();
                logic->setOffsetNormalized(clamp01((m.x - tr.left) / tr.width));
            }
            if (draggingVolume) {
                auto tr = volumeTrackRect();
                logic->setVolumeNormalized(clamp01((m.x - tr.left) / tr.width));
            }
        }
        else if (e.type == sf::Event::MouseWheelScrolled) {
            if (st == AppState::MainApp && !showModal) {
                sf::Vector2f m = window.mapPixelToCoords(
                    { e.mouseWheelScroll.x, e.mouseWheelScroll.y });
                int delta = static_cast<int>(std::round(e.mouseWheelScroll.delta));
                if (contentRect().contains(m)) {
                    int count = static_cast<int>(logic->getDisplaySongs(searchQuery).size());
                    int maxOff = std::max(0, count - visibleSongRows());
                    songScroll = std::max(0, std::min(maxOff, songScroll - delta));
                }
                else if (sidebarRect().contains(m)) {
                    int count = static_cast<int>(logic->getUserPlaylists().size());
                    int maxOff = std::max(0, count - visiblePlaylistCount());
                    playlistScroll = std::max(0, std::min(maxOff, playlistScroll - delta));
                }
            }
        }
    }
}

void MusicPlayerGUI::onTextEntered(sf::Uint32 u) {
    AppState st = logic->getAppState();
    if (st == AppState::Login) {
        if (loginUser.focused) loginUser.handleText(u);
        else if (loginPass.focused) loginPass.handleText(u);
    }
    else if (st == AppState::Signup) {
        if (suUser.focused) suUser.handleText(u);
        else if (suPass.focused) suPass.handleText(u);
        else if (suConfirm.focused) suConfirm.handleText(u);
    }
    else {
        if (searchField.focused) { searchField.handleText(u); searchQuery = searchField.value; songScroll = 0; }
        else if (newPlaylistField.focused) newPlaylistField.handleText(u);
    }
}

// clear focus on every text field, then optionally focus one
void MusicPlayerGUI::focusOnly(ui::InputField* keep) {
    ui::InputField* all[] = { &loginUser, &loginPass, &suUser, &suPass, &suConfirm,
                              &searchField, &newPlaylistField };
    for (auto* f : all) f->focused = false;
    if (keep) keep->focused = true;
}

void MusicPlayerGUI::onMousePressed(sf::Vector2f m, sf::Mouse::Button btn) {
    AppState st = logic->getAppState();

    // ---- modal always wins -------------------------------------------------
    if (st == AppState::MainApp && showModal) {
        for (auto& mb : modalButtons) {
            if (mb.button.contains(m)) {
                if (mb.type == 0)      logic->addToQueue(modalSong);
                else if (mb.type == 1) logic->addToPlaylist(modalSong, mb.playlist);
                showModal = false;
                return;
            }
        }
        if (!modalPanelRect.contains(m)) showModal = false; // click the dimmer to dismiss
        return;
    }

    if (st == AppState::Login) {
        if (loginUser.contains(m))        focusOnly(&loginUser);
        else if (loginPass.contains(m))   focusOnly(&loginPass);
        else if (loginButton.contains(m)) logic->attemptLogin(loginUser.value, loginPass.value);
        else if (loginSwitch.getGlobalBounds().contains(m)) { logic->setAppState(AppState::Signup); focusOnly(nullptr); }
        else focusOnly(nullptr);
        return;
    }

    if (st == AppState::Signup) {
        if (suUser.contains(m))            focusOnly(&suUser);
        else if (suPass.contains(m))       focusOnly(&suPass);
        else if (suConfirm.contains(m))    focusOnly(&suConfirm);
        else if (signupButton.contains(m)) logic->attemptSignup(suUser.value, suPass.value, suConfirm.value);
        else if (signupSwitch.getGlobalBounds().contains(m)) { logic->setAppState(AppState::Login); focusOnly(nullptr); }
        else focusOnly(nullptr);
        return;
    }

    // ---- MainApp -----------------------------------------------------------
    // transport
    if (prevButton.contains(m)) { logic->playPrev(); return; }
    if (playButton.contains(m)) { logic->togglePlayPause(); return; }
    if (nextButton.contains(m)) { logic->playNext(); return; }

    // progress / volume scrub (inflate the thin tracks for an easy grab target)
    sf::FloatRect pr = progressTrackRect(); pr.top -= 9.f; pr.height += 18.f;
    if (logic->hasNowPlaying() && pr.contains(m)) {
        draggingProgress = true;
        logic->setOffsetNormalized(clamp01((m.x - progressTrackRect().left) / progressTrackRect().width));
        return;
    }
    sf::FloatRect vr = volumeTrackRect(); vr.top -= 9.f; vr.height += 18.f;
    if (vr.contains(m)) {
        draggingVolume = true;
        logic->setVolumeNormalized(clamp01((m.x - volumeTrackRect().left) / volumeTrackRect().width));
        return;
    }

    // sidebar text fields / buttons
    if (searchField.contains(m))      { focusOnly(&searchField); return; }
    if (newPlaylistField.contains(m)) { focusOnly(&newPlaylistField); return; }
    if (createButton.contains(m)) {
        logic->createPlaylist(newPlaylistField.value);
        newPlaylistField.clear();
        return;
    }
    if (logoutButton.contains(m)) {
        logic->logout();
        focusOnly(nullptr);
        searchField.clear(); newPlaylistField.clear();
        searchQuery.clear(); songScroll = playlistScroll = 0;
        showModal = false;
        return;
    }

    // sidebar navigation
    if (navAllRect().contains(m))   { logic->selectView("All Songs"); songScroll = 0; focusOnly(nullptr); return; }
    if (navQueueRect().contains(m)) { logic->selectView("Queue");     songScroll = 0; focusOnly(nullptr); return; }

    // sidebar playlist rows
    const auto& playlists = logic->getUserPlaylists();
    for (int v = 0; v < visiblePlaylistCount(); ++v) {
        int idx = playlistScroll + v;
        if (idx >= static_cast<int>(playlists.size())) break;
        if (playlistItemRect(v).contains(m)) {
            logic->selectView(playlists[idx].name);
            songScroll = 0; focusOnly(nullptr);
            return;
        }
    }

    // song rows: left-click plays, right-click opens the add-to modal
    std::vector<Song> songs = logic->getDisplaySongs(searchQuery);
    for (int v = 0; v < visibleSongRows(); ++v) {
        int idx = songScroll + v;
        if (idx >= static_cast<int>(songs.size())) break;
        if (songRowRect(v).contains(m)) {
            if (btn == sf::Mouse::Left)       logic->playFromDisplay(idx, searchQuery);
            else if (btn == sf::Mouse::Right) buildModal(songs[idx]);
            return;
        }
    }

    focusOnly(nullptr); // clicking empty space blurs inputs
}

// =============================================================================
//  Modal construction
// =============================================================================
void MusicPlayerGUI::buildModal(const Song& s) {
    modalSong = s;
    modalButtons.clear();

    const auto& playlists = logic->getUserPlaylists();
    int plCount = std::min<int>(static_cast<int>(playlists.size()), 7); // cap for layout
    int rows = 1 /*queue*/ + plCount + 1 /*cancel*/;

    const float pw = 380.f, bh = 44.f, gap = 10.f, headerH = 64.f;
    const float ph = headerH + rows * (bh + gap) + 8.f;
    const float px = (WIN_W - pw) / 2.f;
    const float py = (WIN_H - ph) / 2.f;
    modalPanelRect = { px, py, pw, ph };

    float y = py + headerH;
    auto place = [&](const std::string& label, int type, const std::string& pl,
                     sf::Color base, sf::Color hover, sf::Color txt) {
        ModalButton mb;
        mb.type = type; mb.playlist = pl;
        mb.button.init(fontRegular, label, { pw - 32.f, bh }, Theme::FontBody,
                       base, hover, txt, Theme::RadiusSm);
        mb.button.setPosition(px + 16.f, y);
        modalButtons.push_back(mb);
        y += bh + gap;
    };

    place("Add to Queue", 0, "", Theme::SurfaceAlt, Theme::SurfaceHover, Theme::TextPrimary);
    for (int i = 0; i < plCount; ++i)
        place("Add to:  " + ellipsize(playlists[i].name, 28), 1, playlists[i].name,
              Theme::SurfaceAlt, Theme::SurfaceHover, Theme::TextPrimary);
    place("Cancel", 2, "", Theme::Surface, Theme::SurfaceHover, Theme::TextSecondary);

    showModal = true;
}

// =============================================================================
//  Per-frame hover + cursor
// =============================================================================
void MusicPlayerGUI::setHandCursor(bool wantHand) {
    if (!cursorsLoaded || wantHand == handActive) return;
    window.setMouseCursor(wantHand ? handCursor : arrowCursor);
    handActive = wantHand;
}

void MusicPlayerGUI::updateHover(sf::Vector2f m) {
    AppState st = logic->getAppState();
    bool hand = false;

    if (st == AppState::Login) {
        loginUser.update(m); loginPass.update(m); loginButton.update(m);
        hand = loginUser.contains(m) || loginPass.contains(m) || loginButton.contains(m)
            || loginSwitch.getGlobalBounds().contains(m);
    }
    else if (st == AppState::Signup) {
        suUser.update(m); suPass.update(m); suConfirm.update(m); signupButton.update(m);
        hand = suUser.contains(m) || suPass.contains(m) || suConfirm.contains(m)
            || signupButton.contains(m) || signupSwitch.getGlobalBounds().contains(m);
    }
    else {
        // keep the play/pause glyph in sync with playback
        playButton.icon = logic->getIsPlaying() ? ui::Icon::Pause : ui::Icon::Play;

        searchField.update(m); newPlaylistField.update(m);
        createButton.update(m); logoutButton.update(m);
        prevButton.update(m); playButton.update(m); nextButton.update(m);

        if (showModal) {
            for (auto& mb : modalButtons) { mb.button.update(m); hand = hand || mb.button.contains(m); }
        }
        else {
            hand = searchField.contains(m) || newPlaylistField.contains(m)
                || createButton.contains(m) || logoutButton.contains(m)
                || prevButton.contains(m) || playButton.contains(m) || nextButton.contains(m)
                || navAllRect().contains(m) || navQueueRect().contains(m);

            sf::FloatRect pr = progressTrackRect(); pr.top -= 9.f; pr.height += 18.f;
            sf::FloatRect vr = volumeTrackRect();   vr.top -= 9.f; vr.height += 18.f;
            hand = hand || (logic->hasNowPlaying() && pr.contains(m)) || vr.contains(m);

            const auto& pls = logic->getUserPlaylists();
            for (int v = 0; v < visiblePlaylistCount(); ++v) {
                int idx = playlistScroll + v;
                if (idx >= static_cast<int>(pls.size())) break;
                if (playlistItemRect(v).contains(m)) hand = true;
            }
            int songCount = static_cast<int>(logic->getDisplaySongs(searchQuery).size());
            for (int v = 0; v < visibleSongRows(); ++v) {
                int idx = songScroll + v;
                if (idx >= songCount) break;
                if (songRowRect(v).contains(m)) hand = true;
            }
        }
    }
    setHandCursor(hand);
}

// =============================================================================
//  Rendering
// =============================================================================
void MusicPlayerGUI::render() {
    if (!window.isOpen()) return;
    searchQuery = searchField.value;

    sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    updateHover(mouse);

    window.clear(Theme::Background);

    if (logic->getAppState() == AppState::Login)       drawLogin();
    else if (logic->getAppState() == AppState::Signup) drawSignup();
    else {
        std::vector<Song> songs = logic->getDisplaySongs(searchQuery);
        // clamp scroll if the visible list shrank (e.g. search filtered it)
        int maxOff = std::max(0, static_cast<int>(songs.size()) - visibleSongRows());
        if (songScroll > maxOff) songScroll = maxOff;

        drawSidebar(mouse);
        drawContent(mouse, songs);
        drawPlayerBar(mouse);
        if (showModal) drawModal(mouse);
    }

    drawToast();
    window.display();
}

// ---- login / signup ---------------------------------------------------------
void MusicPlayerGUI::drawLogin() {
    // a soft top-to-bottom wash gives the auth screen depth (vs the old flat grey)
    ui::drawVerticalGradient(window, { 0.f, 0.f, WIN_W, WIN_H },
                             sf::Color(34, 38, 44), Theme::Background);
    window.draw(loginTitle);
    window.draw(loginSubtitle);
    loginUser.draw(window);
    loginPass.draw(window);
    loginButton.draw(window);
    window.draw(loginSwitch);
}

void MusicPlayerGUI::drawSignup() {
    ui::drawVerticalGradient(window, { 0.f, 0.f, WIN_W, WIN_H },
                             sf::Color(34, 38, 44), Theme::Background);
    window.draw(signupTitle);
    window.draw(signupSubtitle);
    suUser.draw(window);
    suPass.draw(window);
    suConfirm.draw(window);
    signupButton.draw(window);
    window.draw(signupSwitch);
}

// ---- sidebar ----------------------------------------------------------------
void MusicPlayerGUI::drawSidebar(sf::Vector2f mouse) {
    RoundedRectangleShape card({ SIDEBAR_W, CARD_H }, Theme::RadiusLg);
    card.setPosition(SIDEBAR_X, CARD_Y);
    card.setFillColor(Theme::Sidebar);
    window.draw(card);

    // brand
    ui::drawIcon(window, ui::Icon::Music, { SIDEBAR_X + 30.f, 44.f }, 26.f, Theme::Accent);
    sf::Text brand = ui::makeText(fontBold, "Resonance", Theme::FontH2, Theme::TextPrimary);
    drawLV(window, brand, SIDEBAR_X + 50.f, 44.f);

    ViewMode vm = logic->getViewMode();

    // a single helper for a nav row (icon + label, active/hover states)
    auto navRow = [&](sf::FloatRect r, ui::Icon ic, const std::string& label, bool active) {
        bool hover = r.contains(mouse);
        if (active || hover) {
            RoundedRectangleShape bg({ r.width, r.height }, Theme::RadiusSm);
            bg.setPosition(r.left, r.top);
            bg.setFillColor(active ? Theme::SurfaceHover : Theme::SurfaceAlt);
            window.draw(bg);
        }
        sf::Color fg = active ? Theme::TextPrimary : Theme::TextSecondary;
        ui::drawIcon(window, ic, { r.left + 22.f, r.top + r.height / 2.f }, 18.f,
                     active ? Theme::Accent : fg);
        sf::Text t = ui::makeText(active ? fontBold : fontRegular, label, Theme::FontBody, fg);
        drawLV(window, t, r.left + 44.f, r.top + r.height / 2.f);
    };

    navRow(navAllRect(),   ui::Icon::Music, "All Songs", vm == ViewMode::AllSongs);
    std::string qlabel = "Queue (" + std::to_string(logic->getQueueSize()) + ")";
    navRow(navQueueRect(), ui::Icon::Queue, qlabel, vm == ViewMode::Queue);

    // section label
    sf::Text plLabel = ui::makeText(fontBold, "PLAYLISTS", Theme::FontMicro, Theme::TextFaint);
    plLabel.setLetterSpacing(1.4f);
    drawLV(window, plLabel, SIDEBAR_X + 16.f, 196.f);

    // playlist rows
    const auto& playlists = logic->getUserPlaylists();
    std::string viewed = logic->getViewedTitle();
    for (int v = 0; v < visiblePlaylistCount(); ++v) {
        int idx = playlistScroll + v;
        if (idx >= static_cast<int>(playlists.size())) break;
        sf::FloatRect r = playlistItemRect(v);
        bool active = (vm == ViewMode::Custom && playlists[idx].name == viewed);
        bool hover  = r.contains(mouse);
        if (active || hover) {
            RoundedRectangleShape bg({ r.width, r.height }, Theme::RadiusSm);
            bg.setPosition(r.left, r.top);
            bg.setFillColor(active ? Theme::SurfaceHover : Theme::SurfaceAlt);
            window.draw(bg);
        }
        sf::Text t = ui::makeText(fontRegular, ellipsize(playlists[idx].name, 24),
                                  Theme::FontBody, active ? Theme::TextPrimary : Theme::TextSecondary);
        drawLV(window, t, r.left + 14.f, r.top + r.height / 2.f);
    }

    // create-playlist controls
    newPlaylistField.draw(window);
    createButton.draw(window);

    // divider
    sf::RectangleShape div({ SIDEBAR_W - 32.f, 1.f });
    div.setPosition(SIDEBAR_X + 16.f, 612.f);
    div.setFillColor(Theme::Divider);
    window.draw(div);

    // user chip
    std::string user = logic->getCurrentUser();
    sf::CircleShape avatar(16.f);
    avatar.setPosition(SIDEBAR_X + 14.f, 626.f);
    avatar.setFillColor(Theme::AccentDim);
    window.draw(avatar);
    if (!user.empty()) {
        char up = static_cast<char>(std::toupper(static_cast<unsigned char>(user[0])));
        sf::Text initial = ui::makeText(fontBold, std::string(1, up),
                                        Theme::FontSmall, Theme::TextOnAccent);
        ui::centerOrigin(initial);
        initial.setPosition(SIDEBAR_X + 30.f, 642.f);
        window.draw(initial);
    }
    sf::Text uname = ui::makeText(fontBold, ellipsize(user, 18), Theme::FontBody, Theme::TextPrimary);
    drawLV(window, uname, SIDEBAR_X + 56.f, 642.f);

    logoutButton.draw(window);
}

// ---- content (song table) ---------------------------------------------------
void MusicPlayerGUI::drawContent(sf::Vector2f mouse, const std::vector<Song>& songs) {
    RoundedRectangleShape card({ CONTENT_W, CARD_H }, Theme::RadiusLg);
    card.setPosition(CONTENT_X, CARD_Y);
    card.setFillColor(Theme::Surface);
    window.draw(card);

    // gradient header wash (inset by the corner radius so the rounded corners
    // of the card stay clean)
    ui::drawVerticalGradient(window,
        { CONTENT_X + Theme::RadiusLg, CARD_Y, CONTENT_W - 2.f * Theme::RadiusLg, 150.f },
        sf::Color(40, 70, 54), Theme::Surface);

    // title + subtitle
    sf::Text title = ui::makeText(fontBold, logic->getViewedTitle(), Theme::FontH1, Theme::TextPrimary);
    drawLV(window, title, CONTENT_X + 30.f, CARD_Y + 70.f);

    std::string sub;
    ViewMode vm = logic->getViewMode();
    if (vm == ViewMode::Queue)        sub = std::to_string(songs.size()) + " in queue";
    else if (vm == ViewMode::AllSongs) sub = std::to_string(songs.size()) + " songs in your library";
    else                               sub = std::to_string(songs.size()) + " songs";
    sf::Text subt = ui::makeText(fontRegular, sub, Theme::FontSmall, Theme::TextSecondary);
    drawLV(window, subt, CONTENT_X + 30.f, CARD_Y + 108.f);

    // search box
    searchField.draw(window);

    // column headers
    sf::Text c1 = ui::makeText(fontBold, "#",        Theme::FontMicro, Theme::TextFaint);
    sf::Text c2 = ui::makeText(fontBold, "TITLE",    Theme::FontMicro, Theme::TextFaint);
    sf::Text c3 = ui::makeText(fontBold, "ARTIST",   Theme::FontMicro, Theme::TextFaint);
    sf::Text c4 = ui::makeText(fontBold, "DURATION", Theme::FontMicro, Theme::TextFaint);
    const float numX    = CONTENT_X + 30.f;
    const float titleX  = CONTENT_X + 70.f;
    const float artistX = CONTENT_X + CONTENT_W * 0.56f;
    const float durX    = CONTENT_X + CONTENT_W - 30.f;
    drawLV(window, c1, numX,    COLS_Y);
    drawLV(window, c2, titleX,  COLS_Y);
    drawLV(window, c3, artistX, COLS_Y);
    drawRV(window, c4, durX,    COLS_Y);

    sf::RectangleShape div({ CONTENT_W - 56.f, 1.f });
    div.setPosition(CONTENT_X + 28.f, COLS_Y + 16.f);
    div.setFillColor(Theme::Divider);
    window.draw(div);

    // empty-state message
    if (songs.empty()) {
        std::string msg = (vm == ViewMode::Queue) ? "Your queue is empty."
                        : (vm == ViewMode::Custom) ? "This playlist has no songs yet."
                        : "No songs found. Drop audio files into the 'assets' folder.";
        sf::Text e = ui::makeText(fontRegular, msg, Theme::FontBody, Theme::TextFaint);
        ui::centerOrigin(e);
        e.setPosition(CONTENT_X + CONTENT_W / 2.f, LIST_TOP + 120.f);
        window.draw(e);
        return;
    }

    // song rows
    std::string nowPath = logic->getNowPath();
    int rows = visibleSongRows();
    for (int v = 0; v < rows; ++v) {
        int idx = songScroll + v;
        if (idx >= static_cast<int>(songs.size())) break;
        const Song& s = songs[idx];
        sf::FloatRect r = songRowRect(v);
        float cy = r.top + r.height / 2.f;
        bool hover    = r.contains(mouse);
        bool isCurrent = !nowPath.empty() && s.filePath == nowPath;

        if (hover || isCurrent) {
            RoundedRectangleShape bg({ r.width, r.height }, Theme::RadiusSm);
            bg.setPosition(r.left, r.top);
            bg.setFillColor(hover ? Theme::SurfaceHover : Theme::SurfaceAlt);
            window.draw(bg);
        }

        sf::Color titleCol  = isCurrent ? Theme::Accent : Theme::TextPrimary;
        sf::Color artistCol = isCurrent ? Theme::Accent : Theme::TextSecondary;

        // index column: show a play glyph on the hovered row, else the number
        if (hover) {
            ui::drawIcon(window, ui::Icon::Play, { numX + 4.f, cy }, 12.f, Theme::TextPrimary);
        } else if (isCurrent) {
            ui::drawIcon(window, ui::Icon::VolumeHigh, { numX + 4.f, cy }, 13.f, Theme::Accent);
        } else {
            sf::Text num = ui::makeText(fontRegular, std::to_string(idx + 1), Theme::FontSmall, Theme::TextFaint);
            drawLV(window, num, numX, cy);
        }

        sf::Text t = ui::makeText(isCurrent ? fontBold : fontRegular,
                                  ellipsize(s.title, 46), Theme::FontBody, titleCol);
        drawLV(window, t, titleX, cy);

        sf::Text a = ui::makeText(fontRegular, ellipsize(s.artist, 28), Theme::FontSmall, artistCol);
        drawLV(window, a, artistX, cy);

        if (s.duration > sf::Time::Zero) {
            sf::Text d = ui::makeText(fontRegular, formatTime(s.duration), Theme::FontSmall, Theme::TextSecondary);
            drawRV(window, d, durX, cy);
        }
    }
}

// ---- player bar -------------------------------------------------------------
void MusicPlayerGUI::drawPlayerBar(sf::Vector2f mouse) {
    sf::RectangleShape bar({ WIN_W, PLAYER_H });
    bar.setPosition(0.f, PLAYER_Y);
    bar.setFillColor(Theme::PlayerBar);
    window.draw(bar);
    sf::RectangleShape topLine({ WIN_W, 1.f });
    topLine.setPosition(0.f, PLAYER_Y);
    topLine.setFillColor(Theme::Divider);
    window.draw(topLine);

    // --- left: now-playing -------------------------------------------------
    RoundedRectangleShape art({ 56.f, 56.f }, Theme::RadiusSm);
    art.setPosition(24.f, PLAYER_Y + 18.f);
    art.setFillColor(Theme::SurfaceAlt);
    window.draw(art);
    ui::drawIcon(window, ui::Icon::Music, { 52.f, PLAYER_Y + 46.f }, 26.f, Theme::TextFaint);

    if (logic->hasNowPlaying()) {
        sf::Text nt = ui::makeText(fontBold, ellipsize(logic->getNowTitle(), 30), Theme::FontBody, Theme::TextPrimary);
        drawLV(window, nt, 92.f, PLAYER_Y + 34.f);
        sf::Text na = ui::makeText(fontRegular, ellipsize(logic->getNowArtist(), 34), Theme::FontSmall, Theme::TextSecondary);
        drawLV(window, na, 92.f, PLAYER_Y + 58.f);
    } else {
        sf::Text nt = ui::makeText(fontRegular, "Nothing playing", Theme::FontBody, Theme::TextFaint);
        drawLV(window, nt, 92.f, PLAYER_Y + 46.f);
    }

    // --- center: transport + progress -------------------------------------
    prevButton.draw(window);
    playButton.draw(window);
    nextButton.draw(window);

    sf::FloatRect tr = progressTrackRect();
    float dur = logic->getDuration().asSeconds();
    float off = logic->getOffset().asSeconds();
    float frac = (logic->hasNowPlaying() && dur > 0.f) ? clamp01(off / dur) : 0.f;
    bool progHover = (mouse.y > tr.top - 9.f && mouse.y < tr.top + 14.f &&
                      mouse.x > tr.left - 4.f && mouse.x < tr.left + tr.width + 4.f);

    RoundedRectangleShape trackBg({ tr.width, tr.height }, tr.height / 2.f);
    trackBg.setPosition(tr.left, tr.top);
    trackBg.setFillColor(Theme::Field);
    window.draw(trackBg);

    RoundedRectangleShape played({ tr.width * frac + 0.001f, tr.height }, tr.height / 2.f);
    played.setPosition(tr.left, tr.top);
    played.setFillColor((progHover || draggingProgress) ? Theme::Accent : Theme::TextSecondary);
    window.draw(played);

    if (logic->hasNowPlaying() && (progHover || draggingProgress)) {
        sf::CircleShape knob(6.f);
        knob.setOrigin(6.f, 6.f);
        knob.setPosition(tr.left + tr.width * frac, tr.top + tr.height / 2.f);
        knob.setFillColor(Theme::TextPrimary);
        window.draw(knob);
    }

    sf::Text cur = ui::makeText(fontRegular, formatTime(logic->getOffset()), Theme::FontMicro, Theme::TextSecondary);
    drawRV(window, cur, tr.left - 12.f, tr.top + tr.height / 2.f);
    sf::Text tot = ui::makeText(fontRegular, formatTime(logic->getDuration()), Theme::FontMicro, Theme::TextSecondary);
    drawLV(window, tot, tr.left + tr.width + 12.f, tr.top + tr.height / 2.f);

    // --- right: volume -----------------------------------------------------
    ui::drawIcon(window, ui::Icon::VolumeHigh, { VOL_X - 22.f, VOL_Y + 2.f }, 16.f, Theme::TextSecondary);
    sf::FloatRect vrr = volumeTrackRect();
    float vfrac = clamp01(logic->getVolume() / 100.f);
    bool volHover = (mouse.y > vrr.top - 9.f && mouse.y < vrr.top + 14.f &&
                     mouse.x > vrr.left - 4.f && mouse.x < vrr.left + vrr.width + 4.f);

    RoundedRectangleShape vBg({ vrr.width, vrr.height }, vrr.height / 2.f);
    vBg.setPosition(vrr.left, vrr.top);
    vBg.setFillColor(Theme::Field);
    window.draw(vBg);
    RoundedRectangleShape vLevel({ vrr.width * vfrac + 0.001f, vrr.height }, vrr.height / 2.f);
    vLevel.setPosition(vrr.left, vrr.top);
    vLevel.setFillColor((volHover || draggingVolume) ? Theme::Accent : Theme::TextSecondary);
    window.draw(vLevel);
    if (volHover || draggingVolume) {
        sf::CircleShape knob(6.f);
        knob.setOrigin(6.f, 6.f);
        knob.setPosition(vrr.left + vrr.width * vfrac, vrr.top + vrr.height / 2.f);
        knob.setFillColor(Theme::TextPrimary);
        window.draw(knob);
    }
}

// ---- modal ------------------------------------------------------------------
void MusicPlayerGUI::drawModal(sf::Vector2f /*mouse*/) {
    sf::RectangleShape dim({ WIN_W, WIN_H });
    dim.setFillColor(Theme::Overlay);
    window.draw(dim);

    RoundedRectangleShape panel({ modalPanelRect.width, modalPanelRect.height }, Theme::RadiusLg);
    panel.setPosition(modalPanelRect.left, modalPanelRect.top);
    panel.setFillColor(Theme::SurfaceAlt);
    window.draw(panel);

    sf::Text header = ui::makeText(fontBold, "Add to...", Theme::FontH2, Theme::TextPrimary);
    drawLV(window, header, modalPanelRect.left + 16.f, modalPanelRect.top + 26.f);
    sf::Text songName = ui::makeText(fontRegular, ellipsize(modalSong.title, 36), Theme::FontSmall, Theme::TextSecondary);
    drawLV(window, songName, modalPanelRect.left + 16.f, modalPanelRect.top + 48.f);

    for (auto& mb : modalButtons) mb.button.draw(window);
}

// ---- toast ------------------------------------------------------------------
void MusicPlayerGUI::drawToast() {
    std::string msg = logic->getMessage();
    if (msg.empty()) return;
    float age = logic->getMessageAge();
    float dur = logic->getMessageDuration();
    if (age > dur) return;

    // fade out over the final 0.6s
    float alpha = 255.f;
    if (age > dur - 0.6f) alpha = 255.f * std::max(0.f, (dur - age) / 0.6f);
    sf::Uint8 a = static_cast<sf::Uint8>(alpha);

    sf::Text t = ui::makeText(fontRegular, msg, Theme::FontSmall, sf::Color(255, 255, 255, a));
    ui::centerOrigin(t);
    sf::FloatRect b = t.getLocalBounds();

    float padX = 18.f, h = 38.f;
    float w = b.width + padX * 2.f;
    bool inApp = (logic->getAppState() == AppState::MainApp);
    float cx = inApp ? CONTENT_X + CONTENT_W / 2.f : WIN_W / 2.f;
    float cy = inApp ? PLAYER_Y - 30.f : WIN_H - 90.f;

    RoundedRectangleShape pill({ w, h }, h / 2.f);
    pill.setOrigin(w / 2.f, h / 2.f);
    pill.setPosition(cx, cy);
    pill.setFillColor(sf::Color(40, 40, 44, static_cast<sf::Uint8>(alpha * 0.96f)));
    pill.setOutlineThickness(1.f);
    pill.setOutlineColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(alpha * 0.10f)));
    window.draw(pill);

    t.setPosition(cx, cy);
    window.draw(t);
}
