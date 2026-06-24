#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Theme.h"
#include "RoundedRectangleShape.h"

// =============================================================================
//  UIWidgets.h  --  Reusable, self-contained UI components
// -----------------------------------------------------------------------------
//  WHY THIS FILE EXISTS (the biggest architectural win):
//  The original GUI declared ~50 individual sf::RectangleShape + sf::Text
//  members and positioned every one of them by hand. There was no concept of
//  a "Button" or an "InputField", so styling, hover feedback and centering
//  logic were copy-pasted dozens of times.
//
//  Here we build small components that each own their look and behaviour:
//    * They CENTER their own labels.
//    * They expose contains() for hit-testing and update(mouse) for hover.
//    * They render themselves, including hover/focus visual states.
//
//  Result: the GUI shrinks dramatically and every button/input looks and
//  behaves consistently -- the foundation of a "designed" feel.
// =============================================================================

namespace ui {

    // ----- tiny convenience: build a configured sf::Text in one line ---------
    inline sf::Text makeText(const sf::Font& font, const std::string& str,
                             unsigned size, sf::Color color) {
        sf::Text t;
        t.setFont(font);
        t.setString(str);
        t.setCharacterSize(size);
        t.setFillColor(color);
        return t;
    }

    // center a text's origin on its visual middle (accounts for SFML's
    // local-bounds offset so centering is pixel-accurate, not approximate)
    inline void centerOrigin(sf::Text& t) {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    }

    // ------------------------------------------------------------------------
    //  Vector icons drawn from primitives.
    //  WHY: relying on a font glyph for "play"/"pause" is fragile (Arial has
    //  no media glyphs, so the old UI used "||" and ">>|" text). Drawing icons
    //  from triangles/rectangles is font-independent and always crisp.
    // ------------------------------------------------------------------------
    enum class Icon { Play, Pause, Next, Prev, Plus, Minus, Search, Music, Queue, VolumeHigh };

    inline void drawIcon(sf::RenderTarget& rt, Icon icon, sf::Vector2f c,
                         float s, sf::Color col) {
        switch (icon) {
        case Icon::Play: {
            sf::ConvexShape tri; tri.setPointCount(3);
            tri.setPoint(0, { c.x - s * 0.32f, c.y - s * 0.5f });
            tri.setPoint(1, { c.x - s * 0.32f, c.y + s * 0.5f });
            tri.setPoint(2, { c.x + s * 0.5f,  c.y });
            tri.setFillColor(col); rt.draw(tri);
            break;
        }
        case Icon::Pause: {
            float w = s * 0.24f, h = s, gap = s * 0.22f;
            sf::RectangleShape bar({ w, h });
            bar.setFillColor(col);
            bar.setPosition(c.x - gap - w, c.y - h / 2.f); rt.draw(bar);
            bar.setPosition(c.x + gap,     c.y - h / 2.f); rt.draw(bar);
            break;
        }
        case Icon::Next:
        case Icon::Prev: {
            float dir = (icon == Icon::Next) ? 1.f : -1.f;
            sf::ConvexShape t1; t1.setPointCount(3);
            t1.setPoint(0, { c.x - dir * s * 0.45f, c.y - s * 0.42f });
            t1.setPoint(1, { c.x - dir * s * 0.45f, c.y + s * 0.42f });
            t1.setPoint(2, { c.x + dir * s * 0.05f, c.y });
            sf::ConvexShape t2 = t1;
            t2.move(dir * s * 0.45f, 0.f);
            sf::RectangleShape bar({ s * 0.16f, s * 0.84f });
            bar.setFillColor(col);
            bar.setPosition(c.x + dir * s * 0.46f - s * 0.08f, c.y - s * 0.42f);
            t1.setFillColor(col); t2.setFillColor(col);
            rt.draw(t1); rt.draw(t2); rt.draw(bar);
            break;
        }
        case Icon::Plus: {
            sf::RectangleShape v({ s * 0.18f, s }); v.setFillColor(col);
            v.setPosition(c.x - s * 0.09f, c.y - s / 2.f); rt.draw(v);
            sf::RectangleShape h({ s, s * 0.18f }); h.setFillColor(col);
            h.setPosition(c.x - s / 2.f, c.y - s * 0.09f); rt.draw(h);
            break;
        }
        case Icon::Minus: {
            sf::RectangleShape h({ s, s * 0.18f }); h.setFillColor(col);
            h.setPosition(c.x - s / 2.f, c.y - s * 0.09f); rt.draw(h);
            break;
        }
        case Icon::Search: {
            sf::CircleShape ring(s * 0.34f); ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(s * 0.14f); ring.setOutlineColor(col);
            ring.setOrigin(s * 0.34f, s * 0.34f);
            ring.setPosition(c.x - s * 0.12f, c.y - s * 0.12f); rt.draw(ring);
            sf::RectangleShape handle({ s * 0.14f, s * 0.42f }); handle.setFillColor(col);
            handle.setOrigin(s * 0.07f, 0.f);
            handle.setPosition(c.x + s * 0.22f, c.y + s * 0.18f);
            handle.setRotation(-45.f); rt.draw(handle);
            break;
        }
        case Icon::Music: {
            sf::CircleShape head(s * 0.22f); head.setFillColor(col);
            head.setOrigin(s * 0.22f, s * 0.22f);
            head.setPosition(c.x - s * 0.18f, c.y + s * 0.34f); rt.draw(head);
            sf::RectangleShape stem({ s * 0.13f, s * 0.85f }); stem.setFillColor(col);
            stem.setPosition(c.x - s * 0.05f, c.y - s * 0.42f); rt.draw(stem);
            sf::RectangleShape flag({ s * 0.3f, s * 0.16f }); flag.setFillColor(col);
            flag.setPosition(c.x - s * 0.05f, c.y - s * 0.42f); rt.draw(flag);
            break;
        }
        case Icon::Queue: {
            for (int i = 0; i < 3; ++i) {
                sf::RectangleShape line({ s * (i == 2 ? 0.6f : 1.f), s * 0.16f });
                line.setFillColor(col);
                line.setPosition(c.x - s / 2.f, c.y - s * 0.4f + i * s * 0.34f);
                rt.draw(line);
            }
            break;
        }
        case Icon::VolumeHigh: {
            sf::ConvexShape spk; spk.setPointCount(4);
            spk.setPoint(0, { c.x - s * 0.5f, c.y - s * 0.18f });
            spk.setPoint(1, { c.x - s * 0.2f, c.y - s * 0.18f });
            spk.setPoint(2, { c.x + s * 0.05f, c.y - s * 0.45f });
            spk.setPoint(3, { c.x + s * 0.05f, c.y + s * 0.45f });
            spk.setFillColor(col); rt.draw(spk);
            sf::ConvexShape spk2; spk2.setPointCount(3);
            spk2.setPoint(0, { c.x - s * 0.2f, c.y + s * 0.18f });
            spk2.setPoint(1, { c.x - s * 0.5f, c.y + s * 0.18f });
            spk2.setPoint(2, { c.x + s * 0.05f, c.y + s * 0.45f });
            spk2.setFillColor(col); rt.draw(spk2);
            for (int i = 1; i <= 2; ++i) {
                sf::CircleShape wave(s * 0.18f * i);
                wave.setFillColor(sf::Color::Transparent);
                wave.setOutlineThickness(s * 0.08f); wave.setOutlineColor(col);
                wave.setOrigin(s * 0.18f * i, s * 0.18f * i);
                wave.setPosition(c.x + s * 0.18f, c.y); rt.draw(wave);
            }
            break;
        }
        }
    }

    // a soft vertical gradient (top -> bottom). Used behind the page title for
    // that signature streaming-app "colour wash" at the top of a playlist.
    inline void drawVerticalGradient(sf::RenderTarget& rt, sf::FloatRect area,
                                     sf::Color top, sf::Color bottom) {
        sf::VertexArray q(sf::Quads, 4);
        q[0].position = { area.left, area.top };
        q[1].position = { area.left + area.width, area.top };
        q[2].position = { area.left + area.width, area.top + area.height };
        q[3].position = { area.left, area.top + area.height };
        q[0].color = q[1].color = top;
        q[2].color = q[3].color = bottom;
        rt.draw(q);
    }

    // ========================================================================
    //  Button -- rounded, label-centered, colour change on hover
    // ========================================================================
    class Button {
    public:
        RoundedRectangleShape box;
        sf::Text label;
        sf::Color base = Theme::SurfaceAlt, hover = Theme::SurfaceHover, textColor = Theme::TextPrimary;
        bool hovered = false, enabled = true;

        void init(const sf::Font& font, const std::string& text, sf::Vector2f size,
                  unsigned charSize, sf::Color baseCol, sf::Color hoverCol,
                  sf::Color txtCol, float radius = Theme::RadiusMd) {
            base = baseCol; hover = hoverCol; textColor = txtCol;
            box.setSize(size); box.setCornerRadius(radius); box.setFillColor(base);
            label = makeText(font, text, charSize, txtCol);
            centerOrigin(label);
        }
        void setPosition(float x, float y) {
            box.setPosition(x, y);
            label.setPosition(x + box.getSize().x / 2.f, y + box.getSize().y / 2.f);
        }
        void setLabel(const std::string& s) { label.setString(s); centerOrigin(label); }
        bool contains(sf::Vector2f p) const { return enabled && box.getGlobalBounds().contains(p); }
        void update(sf::Vector2f mouse) {
            hovered = contains(mouse);
            box.setFillColor(hovered ? hover : base);
            label.setFillColor(enabled ? textColor : Theme::TextFaint);
        }
        void draw(sf::RenderTarget& rt) const { rt.draw(box); rt.draw(label); }
    };

    // ========================================================================
    //  IconButton -- circular button with a vector glyph (transport controls)
    // ========================================================================
    class IconButton {
    public:
        sf::CircleShape circle;
        Icon icon = Icon::Play;
        sf::Color base = Theme::SurfaceAlt, hover = Theme::SurfaceHover, glyph = Theme::TextPrimary;
        float radius = 18.f, glyphScale = 0.42f;
        bool hovered = false, filled = true; // filled=false -> transparent bg, glyph only

        void init(Icon ic, float r, sf::Color baseCol, sf::Color hoverCol,
                  sf::Color glyphCol, bool hasBg = true) {
            icon = ic; radius = r; base = baseCol; hover = hoverCol; glyph = glyphCol; filled = hasBg;
            circle.setRadius(r); circle.setOrigin(r, r);
            circle.setFillColor(hasBg ? base : sf::Color::Transparent);
        }
        void setCenter(float x, float y) { circle.setPosition(x, y); }
        sf::Vector2f center() const { return circle.getPosition(); }
        bool contains(sf::Vector2f p) const {
            sf::Vector2f d = p - circle.getPosition();
            return (d.x * d.x + d.y * d.y) <= radius * radius;
        }
        void update(sf::Vector2f mouse) {
            hovered = contains(mouse);
            if (filled) circle.setFillColor(hovered ? hover : base);
        }
        void draw(sf::RenderTarget& rt) const {
            if (filled) rt.draw(circle);
            sf::Color gc = glyph;
            if (!filled && hovered) gc = Theme::TextPrimary; // glyph brightens on hover
            drawIcon(rt, icon, circle.getPosition(), radius * 2.f * glyphScale, gc);
        }
    };

    // ========================================================================
    //  InputField -- rounded text input with placeholder, focus ring,
    //                 password masking and a blinking caret.
    // ========================================================================
    class InputField {
    public:
        RoundedRectangleShape box;
        sf::Text textDisplay;
        std::string value, placeholder;
        bool focused = false, password = false;

        void init(const sf::Font& font, const std::string& placeholderText,
                  sf::Vector2f size, unsigned charSize, bool isPassword = false) {
            placeholder = placeholderText; password = isPassword;
            box.setSize(size); box.setCornerRadius(Theme::RadiusSm);
            box.setFillColor(Theme::Field);
            box.setOutlineThickness(2.f);
            box.setOutlineColor(Theme::Field); // invisible until focused
            textDisplay = makeText(font, placeholderText, charSize, Theme::TextFaint);
        }
        void setPosition(float x, float y) {
            box.setPosition(x, y);
            // vertically centre the text inside the field
            float ty = y + (box.getSize().y - textDisplay.getCharacterSize()) / 2.f - 3.f;
            textDisplay.setPosition(x + Theme::S2, ty);
        }
        bool contains(sf::Vector2f p) const { return box.getGlobalBounds().contains(p); }
        void clear() { value.clear(); }

        // feed a typed character (handles backspace, ignores control chars)
        void handleText(sf::Uint32 unicode) {
            if (unicode == '\b') { if (!value.empty()) value.pop_back(); }
            else if (unicode >= 32 && unicode < 127) value += static_cast<char>(unicode);
        }

        // call every frame so the caret blinks and colours reflect focus state
        void update(sf::Vector2f mouse) {
            box.setFillColor(focused ? Theme::FieldFocus : Theme::Field);
            box.setOutlineColor(focused ? Theme::Accent : Theme::Field);

            std::string shown = password ? std::string(value.size(), 0xE2 ? '*' : '*') : value;
            // ^ keep masking simple & portable: always '*' for password chars
            if (password) shown = std::string(value.size(), '*');

            bool caretOn = focused && (m_caret.getElapsedTime().asMilliseconds() % 1000) < 500;

            if (value.empty() && !focused) {
                textDisplay.setString(placeholder);
                textDisplay.setFillColor(Theme::TextFaint);
            } else {
                textDisplay.setString(shown + (caretOn ? "|" : ""));
                textDisplay.setFillColor(Theme::TextPrimary);
            }
        }
        void draw(sf::RenderTarget& rt) const { rt.draw(box); rt.draw(textDisplay); }

    private:
        sf::Clock m_caret;
    };

} // namespace ui
