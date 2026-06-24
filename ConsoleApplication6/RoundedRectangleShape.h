#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>

// =============================================================================
//  RoundedRectangleShape.h
// -----------------------------------------------------------------------------
//  WHY: SFML ships sf::RectangleShape (hard 90-degree corners only). Sharp
//  corners are the single biggest "tell" that a UI was thrown together with
//  defaults. Every modern app uses softened corners on cards, buttons and
//  inputs. SFML lets us define custom geometry by subclassing sf::Shape and
//  describing the outline as a series of points, so we approximate each corner
//  with a small arc. This one class upgrades the entire look of the app.
//
//  (Classic community implementation, cleaned up & commented. cornerPointCount
//   controls how smooth each arc is; 12 looks crisp at these sizes.)
// =============================================================================
class RoundedRectangleShape : public sf::Shape {
public:
    explicit RoundedRectangleShape(sf::Vector2f size = { 0.f, 0.f },
                                   float radius = 0.f,
                                   unsigned int cornerPointCount = 12)
        : m_size(size), m_radius(radius), m_cornerPointCount(cornerPointCount) {
        update();
    }

    void setSize(sf::Vector2f size)        { m_size = size; update(); }
    const sf::Vector2f& getSize() const    { return m_size; }

    void setCornerRadius(float radius)     { m_radius = radius; update(); }
    float getCornerRadius() const          { return m_radius; }

    void setCornerPointCount(unsigned int count) { m_cornerPointCount = count; update(); }

    // sf::Shape requires these two overrides; everything else (fill colour,
    // outline, transform, draw) is inherited for free.
    std::size_t getPointCount() const override {
        return m_cornerPointCount * 4; // four corners
    }

    sf::Vector2f getPoint(std::size_t index) const override {
        if (m_cornerPointCount < 2 || index >= m_cornerPointCount * 4)
            return { 0.f, 0.f };

        // Clamp radius so it can never exceed half of the shorter side,
        // which would otherwise produce an inverted / self-intersecting shape.
        float r = std::min(m_radius, std::min(m_size.x, m_size.y) / 2.f);

        static const float PI = 3.141592653589793f;
        float deltaAngle = 90.f / (m_cornerPointCount - 1);

        unsigned int centerIndex = static_cast<unsigned int>(index / m_cornerPointCount);
        sf::Vector2f center;
        switch (centerIndex) {
        case 0: center = { m_size.x - r, r };            break; // top-right
        case 1: center = { r,            r };            break; // top-left
        case 2: center = { r,            m_size.y - r }; break; // bottom-left
        default: center = { m_size.x - r, m_size.y - r }; break; // bottom-right
        }

        float a = deltaAngle * (index - centerIndex) * PI / 180.f;
        return { r * std::cos(a) + center.x, -r * std::sin(a) + center.y };
    }

private:
    sf::Vector2f m_size;
    float        m_radius;
    unsigned int m_cornerPointCount;
};
