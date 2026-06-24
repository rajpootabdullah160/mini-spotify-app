#pragma once
#include <SFML/Graphics.hpp>

// =============================================================================
//  Theme.h  --  Centralised design tokens
// -----------------------------------------------------------------------------
//  WHY THIS FILE EXISTS (architectural improvement):
//  The original code hard-coded colours like sf::Color(60,60,60) in ~40
//  different places. Changing the look meant hunting through the whole GUI.
//  A single source of truth for colour / spacing / type-scale is how real
//  design systems work, so the whole app can be re-skinned from one place.
//
//  PALETTE: a dark, "streaming-app" aesthetic inspired by modern music players
//  (deep neutral greys + a single vivid green accent). Using ONE saturated
//  accent against a restrained neutral background is what makes an interface
//  read as "intentional" rather than "default grey boxes".
// =============================================================================
namespace Theme {

    // ---- Surfaces (darkest -> lightest) -------------------------------------
    inline const sf::Color Background   { 18,  18,  18  }; // app canvas
    inline const sf::Color Sidebar      { 9,   9,   11  }; // near-black rail
    inline const sf::Color Surface      { 24,  24,  24  }; // main content card
    inline const sf::Color SurfaceAlt   { 32,  32,  34  }; // elevated panels
    inline const sf::Color SurfaceHover { 42,  42,  46  }; // row / item hover
    inline const sf::Color PlayerBar    { 14,  14,  16  }; // bottom now-playing
    inline const sf::Color Field        { 44,  44,  48  }; // input background
    inline const sf::Color FieldFocus   { 52,  52,  58  }; // input when focused
    inline const sf::Color Overlay      { 0,   0,   0, 190 }; // modal dimmer

    // ---- Accent -------------------------------------------------------------
    inline const sf::Color Accent       { 30,  215, 96  }; // primary green
    inline const sf::Color AccentHover  { 53,  235, 120 }; // brighter on hover
    inline const sf::Color AccentDim     { 24,  160, 74 };

    // ---- Text ---------------------------------------------------------------
    inline const sf::Color TextPrimary  { 255, 255, 255 };
    inline const sf::Color TextSecondary{ 179, 179, 179 }; // artists, captions
    inline const sf::Color TextFaint    { 110, 110, 114 }; // placeholders
    inline const sf::Color TextOnAccent {  0,   0,   0  }; // text on green

    // ---- Semantic -----------------------------------------------------------
    inline const sf::Color Danger       { 226, 33,  52  }; // logout / errors
    inline const sf::Color DangerHover  { 244, 67,  84  };
    inline const sf::Color Divider      { 38,  38,  42  };

    // ---- Spacing scale (8pt grid) ------------------------------------------
    constexpr float S1 = 8.f;
    constexpr float S2 = 12.f;
    constexpr float S3 = 16.f;
    constexpr float S4 = 24.f;
    constexpr float S5 = 32.f;

    // ---- Corner radii -------------------------------------------------------
    constexpr float RadiusSm = 6.f;
    constexpr float RadiusMd = 10.f;
    constexpr float RadiusLg = 16.f;
    constexpr float RadiusPill = 999.f; // clamped to half-height = full pill

    // ---- Type scale (px) ----------------------------------------------------
    constexpr unsigned FontDisplay = 34; // login/big headers
    constexpr unsigned FontH1      = 26; // page titles
    constexpr unsigned FontH2      = 19; // section headers
    constexpr unsigned FontBody    = 15; // table rows, inputs
    constexpr unsigned FontSmall   = 13; // captions
    constexpr unsigned FontMicro   = 11; // column labels, timestamps
}
