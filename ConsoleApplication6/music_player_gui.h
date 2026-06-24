#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "music_player_logic.h"
#include "Theme.h"
#include "RoundedRectangleShape.h"
#include "UIWidgets.h"

// =============================================================================
//  music_player_gui.h  --  the redesigned presentation layer
// -----------------------------------------------------------------------------
//  WHAT CHANGED vs the original header
//
//  The old header declared ~50 raw sf::RectangleShape / sf::Text members and a
//  parallel set of std::string + bool "isActive" flags for every text box. All
//  layout, hover and centering logic lived as copy-pasted code in the .cpp.
//
//  This version keeps the SAME public surface (constructor + isWindowOpen /
//  handleEvents / render) so main.cpp barely changes, but the internals are
//  rebuilt around the reusable widgets in UIWidgets.h (Button, IconButton,
//  InputField). Each widget owns its own look, hit-testing and hover state, so
//  this class is mostly *layout + wiring to the logic API* rather than hundreds
//  of manual setPosition / setFillColor calls.
//
//  It also talks to the NEW logic API (selectView / getDisplaySongs /
//  playFromDisplay / addToQueue / setOffsetNormalized / ...) which cleanly
//  separates "what is on screen" from "what is playing".
// =============================================================================

// A single button inside the right-click "add song" modal. We rebuild this list
// whenever the modal opens so it always reflects the user's current playlists.
struct ModalButton {
    ui::Button button;
    int         type;       // 0 = add to queue, 1 = add to playlist, 2 = cancel
    std::string playlist;   // target playlist name when type == 1
};

class MusicPlayerGUI {
public:
    explicit MusicPlayerGUI(MusicPlayerLogic* appLogic);

    bool isWindowOpen() const { return window.isOpen(); }
    void handleEvents();
    void render();

private:
    // ---- core ------------------------------------------------------------
    sf::RenderWindow   window;
    MusicPlayerLogic*  logic;
    sf::Font           fontRegular;
    sf::Font           fontBold;

    // hardware cursors (swap to a hand over clickable things -> "designed" feel)
    sf::Cursor handCursor;
    sf::Cursor arrowCursor;
    bool       cursorsLoaded = false;
    bool       handActive    = false;

    // ---- login widgets ---------------------------------------------------
    ui::InputField loginUser;
    ui::InputField loginPass;
    ui::Button     loginButton;
    sf::Text       loginTitle;
    sf::Text       loginSubtitle;
    sf::Text       loginSwitch;     // "New here? Create an account"

    // ---- signup widgets --------------------------------------------------
    ui::InputField suUser;
    ui::InputField suPass;
    ui::InputField suConfirm;
    ui::Button     signupButton;
    sf::Text       signupTitle;
    sf::Text       signupSubtitle;
    sf::Text       signupSwitch;    // "Already have an account? Log in"

    // ---- main-app widgets ------------------------------------------------
    ui::InputField searchField;       // header search box
    ui::InputField newPlaylistField;  // sidebar "new playlist" box
    ui::Button     createButton;      // sidebar "Add"
    ui::Button     logoutButton;      // sidebar bottom (danger)
    ui::IconButton prevButton;        // transport
    ui::IconButton playButton;        // transport (green, filled)
    ui::IconButton nextButton;        // transport

    std::string searchQuery;          // mirrors searchField.value
    int  songScroll     = 0;          // first visible song row index
    int  playlistScroll = 0;          // first visible sidebar playlist index
    bool draggingProgress = false;
    bool draggingVolume   = false;

    // ---- right-click "add to..." modal -----------------------------------
    bool                     showModal = false;
    Song                     modalSong;
    std::vector<ModalButton> modalButtons;
    sf::FloatRect            modalPanelRect;

    // ---- setup helpers ---------------------------------------------------
    void loadFontsAndCursors();
    void setupLogin();
    void setupSignup();
    void setupMainApp();

    // ---- per-frame hover / cursor ----------------------------------------
    void updateHover(sf::Vector2f mouse);
    void setHandCursor(bool wantHand);

    // ---- drawing ---------------------------------------------------------
    void drawLogin();
    void drawSignup();
    void drawSidebar(sf::Vector2f mouse);
    void drawContent(sf::Vector2f mouse, const std::vector<Song>& songs);
    void drawPlayerBar(sf::Vector2f mouse);
    void drawModal(sf::Vector2f mouse);
    void drawToast();

    // ---- event helpers ---------------------------------------------------
    void onTextEntered(sf::Uint32 unicode);
    void onMousePressed(sf::Vector2f m, sf::Mouse::Button btn);
    void focusOnly(ui::InputField* keep);   // login/signup field focus mgmt

    // ---- modal helpers ---------------------------------------------------
    void buildModal(const Song& s);

    // ---- geometry (single source of truth, used by draw AND hit-testing) -
    sf::FloatRect sidebarRect()  const;
    sf::FloatRect contentRect()  const;
    sf::FloatRect playerRect()   const;
    sf::FloatRect navAllRect()   const;
    sf::FloatRect navQueueRect() const;
    sf::FloatRect playlistItemRect(int visibleIndex) const;
    sf::FloatRect songRowRect(int visibleIndex)      const;
    sf::FloatRect progressTrackRect() const;
    sf::FloatRect volumeTrackRect()   const;

    // ---- misc ------------------------------------------------------------
    std::string formatTime(sf::Time t) const;
    int  visiblePlaylistCount() const;
    int  visibleSongRows()      const;
};
