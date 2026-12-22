#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

namespace {
    constexpr unsigned WIDTH = 1000;
    constexpr unsigned HEIGHT = 720;
    constexpr float SHIELD_RADIUS = 48.f;
    constexpr int MOTHERSHIP_MAX_HP = 1800;

    const sf::Color BG_TOP(8, 13, 34);
    const sf::Color BG_BOTTOM(16, 24, 55);
    const sf::Color CYAN(72, 225, 255);
    const sf::Color MINT(105, 255, 190);
    const sf::Color PINK(255, 95, 145);
    const sf::Color GOLD(255, 207, 105);

    enum class BulletOwner {
        Player,
        Drone,
        Alien
    };

    struct Bullet {
        sf::RectangleShape shape;
        sf::Vector2f velocity{ 0.f, 0.f };
        BulletOwner owner = BulletOwner::Player;
        int deflections = 0;
    };

    struct Mothership {
        sf::RectangleShape hitbox{ { 140.f, 44.f } };
        int hp = MOTHERSHIP_MAX_HP;
        int maxHp = MOTHERSHIP_MAX_HP;
        float direction = 1.f;
        float speed = 115.f;
        float fireTimer = 1.3f;
        float hitFlash = 0.f;
        bool active = false;
    };

    struct Drone {
        sf::Vector2f position{ 0.f, 0.f };
        float phase = 0.f;
        float fireTimer = 0.f;
        float side = -1.f;
    };

    struct Star {
        sf::Vector2f position;
        float radius;
        float phase;
    };

    // Compact built-in bitmap font. No external font or image files are required.
    const std::array<std::string, 7>& glyph(char c) {
        static const std::array<std::string, 7> blank{};
        static const std::array<std::string, 7> digits[] = {
            {"01110","10001","10011","10101","11001","10001","01110"},
            {"00100","01100","00100","00100","00100","00100","01110"},
            {"01110","10001","00001","00010","00100","01000","11111"},
            {"11110","00001","00001","01110","00001","00001","11110"},
            {"00010","00110","01010","10010","11111","00010","00010"},
            {"11111","10000","10000","11110","00001","00001","11110"},
            {"01110","10000","10000","11110","10001","10001","01110"},
            {"11111","00001","00010","00100","01000","01000","01000"},
            {"01110","10001","10001","01110","10001","10001","01110"},
            {"01110","10001","10001","01111","00001","00001","01110"}
        };
        static const std::array<std::string, 7> letters[26] = {
            {"01110","10001","10001","11111","10001","10001","10001"},
            {"11110","10001","10001","11110","10001","10001","11110"},
            {"01111","10000","10000","10000","10000","10000","01111"},
            {"11110","10001","10001","10001","10001","10001","11110"},
            {"11111","10000","10000","11110","10000","10000","11111"},
            {"11111","10000","10000","11110","10000","10000","10000"},
            {"01111","10000","10000","10111","10001","10001","01111"},
            {"10001","10001","10001","11111","10001","10001","10001"},
            {"01110","00100","00100","00100","00100","00100","01110"},
            {"00111","00010","00010","00010","10010","10010","01100"},
            {"10001","10010","10100","11000","10100","10010","10001"},
            {"10000","10000","10000","10000","10000","10000","11111"},
            {"10001","11011","10101","10101","10001","10001","10001"},
            {"10001","11001","11001","10101","10011","10011","10001"},
            {"01110","10001","10001","10001","10001","10001","01110"},
            {"11110","10001","10001","11110","10000","10000","10000"},
            {"01110","10001","10001","10001","10101","10010","01101"},
            {"11110","10001","10001","11110","10100","10010","10001"},
            {"01111","10000","10000","01110","00001","00001","11110"},
            {"11111","00100","00100","00100","00100","00100","00100"},
            {"10001","10001","10001","10001","10001","10001","01110"},
            {"10001","10001","10001","10101","10101","10101","01010"},
            {"10001","10001","01010","00100","01010","10001","10001"},
            {"10001","10001","01010","00100","00100","00100","00100"},
            {"11111","00001","00010","00100","01000","10000","11111"}
        };
        if (c >= '0' && c <= '9') return digits[c - '0'];
        if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
        return blank;
    }

    float textWidth(const std::string& value, float scale) {
        return value.empty() ? 0.f : static_cast<float>(value.size()) * 6.f * scale - scale;
    }

    void drawText(sf::RenderTarget& target, const std::string& value, float x, float y,
        float scale, sf::Color color) {
        sf::RectangleShape pixel({ scale, scale });
        pixel.setFillColor(color);
        float cursor = x;
        for (char raw : value) {
            const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
            const auto& rows = glyph(c);
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (rows[row].size() == 5 && rows[row][col] == '1') {
                        pixel.setPosition(cursor + col * scale, y + row * scale);
                        target.draw(pixel);
                    }
                }
            }
            cursor += 6.f * scale;
        }
    }

    void drawCenteredText(sf::RenderTarget& target, const std::string& value,
        float centerX, float y, float scale, sf::Color color) {
        drawText(target, value, centerX - textWidth(value, scale) * 0.5f, y, scale, color);
    }

    void drawPanel(sf::RenderTarget& target, sf::Vector2f position,
        sf::Vector2f size, sf::Color fill, sf::Color outline) {
        sf::RectangleShape panel(size);
        panel.setPosition(position);
        panel.setFillColor(fill);
        panel.setOutlineThickness(1.f);
        panel.setOutlineColor(outline);
        target.draw(panel);
        sf::RectangleShape accent({ size.x - 2.f, 2.f });
        accent.setPosition(position.x + 1.f, position.y + 1.f);
        accent.setFillColor(outline);
        target.draw(accent);
    }

    void drawBackground(sf::RenderWindow& window, const std::vector<Star>& stars, float elapsed) {
        for (int i = 0; i < 24; ++i) {
            const float t = static_cast<float>(i) / 23.f;
            const auto mix = [t](int a, int b) { return static_cast<sf::Uint8>(a + (b - a) * t); };
            sf::RectangleShape band({ static_cast<float>(WIDTH), HEIGHT / 24.f + 1.f });
            band.setPosition(0.f, i * (HEIGHT / 24.f));
            band.setFillColor(sf::Color(mix(BG_TOP.r, BG_BOTTOM.r), mix(BG_TOP.g, BG_BOTTOM.g),
                mix(BG_TOP.b, BG_BOTTOM.b)));
            window.draw(band);
        }

        for (int i = 0; i < 9; ++i) {
            const float y = 475.f + i * i * 2.4f;
            sf::RectangleShape line({ static_cast<float>(WIDTH), 1.f });
            line.setPosition(0.f, y);
            line.setFillColor(sf::Color(65, 100, 160, 24));
            window.draw(line);
        }
        for (int i = -6; i <= 6; ++i) {
            sf::Vertex ray[] = {
                sf::Vertex(sf::Vector2f(WIDTH * 0.5f, 470.f), sf::Color(65, 100, 160, 24)),
                sf::Vertex(sf::Vector2f(WIDTH * 0.5f + i * 115.f, static_cast<float>(HEIGHT)), sf::Color(65, 100, 160, 24))
            };
            window.draw(ray, 2, sf::Lines);
        }

        for (const auto& star : stars) {
            const float pulse = 0.55f + 0.45f * std::sin(elapsed * 1.8f + star.phase);
            sf::CircleShape dot(star.radius * (0.8f + pulse * 0.35f));
            dot.setOrigin(dot.getRadius(), dot.getRadius());
            dot.setPosition(star.position);
            dot.setFillColor(sf::Color(145, 190, 255, static_cast<sf::Uint8>(90 + pulse * 130)));
            window.draw(dot);
        }
    }

    void drawPlayer(sf::RenderTarget& target, const sf::RectangleShape& hitbox, float elapsed) {
        const sf::Vector2f p = hitbox.getPosition();
        const float flame = 8.f + 5.f * std::sin(elapsed * 18.f);

        sf::ConvexShape glow(4);
        glow.setPoint(0, { 24.f, -9.f }); glow.setPoint(1, { 57.f, 26.f });
        glow.setPoint(2, { 24.f, 20.f }); glow.setPoint(3, { -9.f, 26.f });
        glow.setPosition(p.x - 4.f, p.y - 2.f);
        glow.setFillColor(sf::Color(40, 205, 255, 35));
        target.draw(glow);

        sf::ConvexShape ship(7);
        ship.setPoint(0, { 24.f, 0.f }); ship.setPoint(1, { 45.f, 18.f });
        ship.setPoint(2, { 40.f, 20.f }); ship.setPoint(3, { 34.f, 16.f });
        ship.setPoint(4, { 14.f, 16.f }); ship.setPoint(5, { 8.f, 20.f });
        ship.setPoint(6, { 3.f, 18.f });
        ship.setPosition(p.x, p.y);
        ship.setFillColor(CYAN);
        ship.setOutlineThickness(1.5f);
        ship.setOutlineColor(sf::Color(190, 250, 255));
        target.draw(ship);

        sf::ConvexShape engine(3);
        engine.setPoint(0, { 0.f, 0.f }); engine.setPoint(1, { 7.f, flame }); engine.setPoint(2, { 14.f, 0.f });
        engine.setPosition(p.x + 17.f, p.y + 16.f);
        engine.setFillColor(sf::Color(255, 160, 75, 210));
        target.draw(engine);

        sf::CircleShape cockpit(5.f);
        cockpit.setScale(0.75f, 1.35f);
        cockpit.setPosition(p.x + 20.f, p.y + 4.f);
        cockpit.setFillColor(sf::Color(235, 255, 255));
        target.draw(cockpit);
    }

    void drawMothership(sf::RenderTarget& target, const Mothership& boss, float elapsed) {
        if (!boss.active) return;

        const sf::Vector2f p = boss.hitbox.getPosition();
        const sf::Vector2f size = boss.hitbox.getSize();
        const float bob = std::sin(elapsed * 4.2f) * 3.f;
        const bool flashing = boss.hitFlash > 0.f;

        sf::CircleShape aura(82.f);
        aura.setOrigin(82.f, 82.f);
        aura.setPosition(p.x + size.x * 0.5f, p.y + size.y * 0.5f + bob);
        aura.setFillColor(flashing ? sf::Color(255, 255, 255, 45) : sf::Color(255, 95, 145, 26));
        target.draw(aura);

        sf::ConvexShape hull(8);
        hull.setPoint(0, { 28.f, 0.f });
        hull.setPoint(1, { size.x - 28.f, 0.f });
        hull.setPoint(2, { size.x, 16.f });
        hull.setPoint(3, { size.x - 16.f, size.y });
        hull.setPoint(4, { 16.f, size.y });
        hull.setPoint(5, { 0.f, 16.f });
        hull.setPoint(6, { 12.f, 8.f });
        hull.setPoint(7, { size.x - 12.f, 8.f });
        hull.setPosition(p.x, p.y + bob);
        hull.setFillColor(flashing ? sf::Color(255, 240, 245) : sf::Color(150, 36, 82));
        hull.setOutlineThickness(2.f);
        hull.setOutlineColor(flashing ? sf::Color::White : PINK);
        target.draw(hull);

        // Glowing reactor core along the center spine.
        const float ratio = std::max(0.f, static_cast<float>(boss.hp) / static_cast<float>(boss.maxHp));
        sf::RectangleShape core({ (size.x - 36.f) * ratio, 10.f });
        core.setPosition(p.x + 18.f, p.y + 17.f + bob);
        core.setFillColor(ratio > 0.35f ? GOLD : PINK);
        target.draw(core);
    }

    void drawDrone(sf::RenderTarget& target, const Drone& drone, float elapsed) {
        const float pulse = 0.7f + 0.3f * std::sin(elapsed * 12.f + drone.phase);
        sf::CircleShape aura(17.f + pulse * 3.f);
        aura.setOrigin(aura.getRadius(), aura.getRadius());
        aura.setPosition(drone.position);
        aura.setFillColor(sf::Color(80, 245, 255, 30));
        target.draw(aura);

        sf::ConvexShape body(6);
        body.setPoint(0, { 0.f, -10.f });
        body.setPoint(1, { 11.f, -3.f });
        body.setPoint(2, { 9.f, 7.f });
        body.setPoint(3, { 0.f, 11.f });
        body.setPoint(4, { -9.f, 7.f });
        body.setPoint(5, { -11.f, -3.f });
        body.setPosition(drone.position);
        body.setFillColor(sf::Color(95, 255, 210));
        body.setOutlineThickness(1.5f);
        body.setOutlineColor(sf::Color(225, 255, 255));
        target.draw(body);

        sf::CircleShape eye(3.5f);
        eye.setOrigin(3.5f, 3.5f);
        eye.setPosition(drone.position.x, drone.position.y - 1.f);
        eye.setFillColor(sf::Color::White);
        target.draw(eye);
    }

    sf::Vector2f shieldCenter(const sf::RectangleShape& player) {
        return { player.getPosition().x + 24.f, player.getPosition().y + 11.f };
    }

    bool deflectFromForceField(Bullet& bullet, const sf::RectangleShape& player, float radius) {
        if (bullet.owner != BulletOwner::Alien || bullet.deflections >= 3) return false;

        const sf::Vector2f center = shieldCenter(player);
        const sf::FloatRect bounds = bullet.shape.getGlobalBounds();
        const float closestX = std::clamp(center.x, bounds.left, bounds.left + bounds.width);
        const float closestY = std::clamp(center.y, bounds.top, bounds.top + bounds.height);

        const float dx = closestX - center.x;
        const float dy = closestY - center.y;
        const float distSq = dx * dx + dy * dy;
        if (distSq > radius * radius) return false;

        const float dist = std::sqrt(distSq);
        sf::Vector2f normal = dist > 0.0001f
            ? sf::Vector2f(dx / dist, dy / dist)
            : sf::Vector2f(0.f, -1.f);

        const float dot = bullet.velocity.x * normal.x + bullet.velocity.y * normal.y;
        if (dot < 0.f) {
            bullet.velocity.x -= 2.f * dot * normal.x;
            bullet.velocity.y -= 2.f * dot * normal.y;
        }
        else {
            const float speed = std::hypot(bullet.velocity.x, bullet.velocity.y);
            bullet.velocity = normal * speed;
        }

        const sf::Vector2f bulletCenter(bounds.left + bounds.width * 0.5f, bounds.top + bounds.height * 0.5f);
        const sf::Vector2f targetCenter = center + normal * (radius + 6.f);
        bullet.shape.move(targetCenter - bulletCenter);

        bullet.owner = BulletOwner::Player;
        ++bullet.deflections;
        return true;
    }

    void drawForceField(sf::RenderTarget& target, const sf::RectangleShape& player, float elapsed) {
        const sf::Vector2f center = shieldCenter(player);
        const float pulse = 1.f + 0.035f * std::sin(elapsed * 7.f);
        sf::CircleShape shield(SHIELD_RADIUS * pulse);
        shield.setOrigin(shield.getRadius(), shield.getRadius());
        shield.setPosition(center);
        shield.setFillColor(sf::Color(70, 190, 255, 28));
        shield.setOutlineThickness(3.f);
        shield.setOutlineColor(sf::Color(105, 225, 255, 205));
        target.draw(shield);

        sf::CircleShape inner(40.f * pulse);
        inner.setOrigin(inner.getRadius(), inner.getRadius());
        inner.setPosition(center);
        inner.setFillColor(sf::Color::Transparent);
        inner.setOutlineThickness(1.f);
        inner.setOutlineColor(sf::Color(190, 245, 255, 125));
        target.draw(inner);
    }

    void drawAlien(sf::RenderTarget& target, const sf::RectangleShape& alien, float elapsed, std::size_t index) {
        const sf::Vector2f p = alien.getPosition();
        const sf::Color c = alien.getFillColor();
        const float bob = std::sin(elapsed * 5.f + static_cast<float>(index)) * 1.4f;

        sf::CircleShape aura(17.f);
        aura.setOrigin(17.f, 17.f);
        aura.setPosition(p.x + 15.f, p.y + 10.f + bob);
        aura.setFillColor(sf::Color(c.r, c.g, c.b, 24));
        target.draw(aura);

        sf::RectangleShape body({ 26.f, 15.f });
        body.setPosition(p.x + 2.f, p.y + 2.f + bob);
        body.setFillColor(c);
        target.draw(body);

        sf::RectangleShape dome({ 18.f, 5.f });
        dome.setPosition(p.x + 6.f, p.y - 2.f + bob);
        dome.setFillColor(c);
        target.draw(dome);

        sf::RectangleShape eye({ 4.f, 5.f });
        eye.setFillColor(sf::Color(12, 22, 42));
        eye.setPosition(p.x + 8.f, p.y + 6.f + bob); target.draw(eye);
        eye.setPosition(p.x + 19.f, p.y + 6.f + bob); target.draw(eye);

        sf::RectangleShape leg({ 5.f, 5.f });
        leg.setFillColor(c);
        leg.setPosition(p.x + 4.f, p.y + 16.f + bob); target.draw(leg);
        leg.setPosition(p.x + 21.f, p.y + 16.f + bob); target.draw(leg);
    }

    void drawBullet(sf::RenderTarget& target, const Bullet& bullet) {
        const sf::Vector2f p = bullet.shape.getPosition();
        const sf::Color core = bullet.owner == BulletOwner::Alien ? PINK
            : bullet.owner == BulletOwner::Drone ? MINT : CYAN;
        sf::RectangleShape glow({ bullet.shape.getSize().x + 10.f, bullet.shape.getSize().y + 10.f });
        glow.setPosition(p.x - 5.f, p.y - 5.f);
        glow.setFillColor(sf::Color(core.r, core.g, core.b, 35));
        target.draw(glow);
        sf::RectangleShape coreShape = bullet.shape;
        coreShape.setFillColor(bullet.owner == BulletOwner::Alien ? sf::Color(255, 125, 155)
            : bullet.deflections > 0 ? GOLD : sf::Color(225, 255, 255));
        target.draw(coreShape);
    }

    void drawLaser(sf::RenderTarget& target, const sf::RectangleShape& player, float elapsed) {
        const float centerX = player.getPosition().x + player.getSize().x * 0.5f;
        const float top = 105.f;
        const float bottom = player.getPosition().y + 3.f;
        const float height = bottom - top;
        const float pulse = 0.5f + 0.5f * std::sin(elapsed * 24.f);

        sf::RectangleShape aura({ 76.f + pulse * 8.f, height });
        aura.setPosition(centerX - aura.getSize().x * 0.5f, top);
        aura.setFillColor(sf::Color(35, 190, 255, 48));
        target.draw(aura);

        sf::RectangleShape beam({ 42.f, height });
        beam.setPosition(centerX - 21.f, top);
        beam.setFillColor(sf::Color(55, 225, 255, 105));
        target.draw(beam);

        sf::RectangleShape inner({ 18.f, height });
        inner.setPosition(centerX - 9.f, top);
        inner.setFillColor(sf::Color(160, 250, 255, 190));
        target.draw(inner);

        sf::RectangleShape core({ 6.f, height });
        core.setPosition(centerX - 3.f, top);
        core.setFillColor(sf::Color(255, 255, 255, 245));
        target.draw(core);

        sf::CircleShape flare(17.f + pulse * 4.f);
        flare.setOrigin(flare.getRadius(), flare.getRadius());
        flare.setPosition(centerX, bottom - 3.f);
        flare.setFillColor(sf::Color(85, 235, 255, 100));
        target.draw(flare);
    }

    void drawHud(sf::RenderWindow& window, int score, int lives, std::size_t alienCount, const Mothership& boss) {
        drawPanel(window, { 22.f, 18.f }, { 956.f, 66.f }, sf::Color(10, 19, 43, 225), sf::Color(65, 110, 165, 150));
        drawText(window, "SCORE", 45.f, 32.f, 1.7f, sf::Color(145, 180, 220));
        drawText(window, std::to_string(score), 45.f, 54.f, 2.2f, MINT);

        if (boss.active) {
            const float ratio = std::max(0.f, static_cast<float>(boss.hp) / static_cast<float>(boss.maxHp));
            drawText(window, "MOTHERSHIP " + std::to_string(std::max(0, boss.hp)), 325.f, 28.f, 1.5f, PINK);
            sf::RectangleShape barBg({ 350.f, 16.f });
            barBg.setPosition(325.f, 53.f);
            barBg.setFillColor(sf::Color(30, 18, 36));
            barBg.setOutlineThickness(1.f);
            barBg.setOutlineColor(PINK);
            window.draw(barBg);

            sf::RectangleShape barFill({ 346.f * ratio, 12.f });
            barFill.setPosition(327.f, 55.f);
            barFill.setFillColor(ratio > 0.35f ? GOLD : PINK);
            window.draw(barFill);
        }
        else {
            drawText(window, "INVADERS", 420.f, 32.f, 1.5f, sf::Color(145, 180, 220));
            drawText(window, std::to_string(alienCount), 444.f, 54.f, 2.f, CYAN);
        }

        drawText(window, "HULL", 805.f, 32.f, 1.5f, sf::Color(145, 180, 220));
        for (int i = 0; i < 3; ++i) {
            sf::ConvexShape pip(3);
            pip.setPoint(0, { 8.f, 0.f }); pip.setPoint(1, { 16.f, 13.f }); pip.setPoint(2, { 0.f, 13.f });
            pip.setPosition(805.f + i * 25.f, 53.f);
            pip.setFillColor(i < lives ? CYAN : sf::Color(55, 70, 95));
            window.draw(pip);
        }
    }

    void drawOverlay(sf::RenderWindow& window, bool won, int score) {
        sf::RectangleShape shade({ static_cast<float>(WIDTH), static_cast<float>(HEIGHT) });
        shade.setFillColor(sf::Color(3, 7, 20, 205));
        window.draw(shade);

        drawPanel(window, { 235.f, 220.f }, { 530.f, 285.f }, sf::Color(11, 22, 48, 245),
            won ? sf::Color(90, 255, 190, 190) : sf::Color(255, 95, 145, 190));
        drawCenteredText(window, won ? "SECTOR CLEAR" : "MISSION FAILED", 500.f, 260.f, 3.f,
            won ? MINT : PINK);
        drawCenteredText(window, "FINAL SCORE", 500.f, 330.f, 1.8f, sf::Color(160, 190, 225));
        drawCenteredText(window, std::to_string(score), 500.f, 365.f, 3.f, GOLD);
        drawCenteredText(window, "PRESS ENTER TO REDEPLOY", 500.f, 445.f, 1.5f, sf::Color(220, 235, 255));
    }
} // namespace

int main() {
    sf::RenderWindow window(sf::VideoMode(WIDTH, HEIGHT), "SPACE INVADERS // DEFENSE SYSTEM",
        sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    std::vector<Star> stars;
    for (int i = 0; i < 105; ++i) {
        stars.push_back({
            {static_cast<float>(std::rand() % WIDTH), static_cast<float>(std::rand() % HEIGHT)},
            0.7f + static_cast<float>(std::rand() % 15) / 10.f,
            static_cast<float>(std::rand() % 100) / 10.f
            });
    }

    sf::RectangleShape player({ 48.f, 22.f });
    player.setFillColor(sf::Color::Transparent);
    player.setPosition(WIDTH / 2.f - 24.f, HEIGHT - 82.f);

    std::vector<sf::RectangleShape> aliens;
    auto resetAliens = [&]() {
        aliens.clear();
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 10; ++col) {
                sf::RectangleShape alien({ 30.f, 22.f });
                alien.setPosition(105.f + col * 78.f, 135.f + row * 48.f);
                alien.setFillColor(row == 0 ? PINK : row < 3 ? MINT : GOLD);
                aliens.push_back(alien);
            }
        }
    };
    resetAliens();

    Mothership mothership;
    auto resetMothership = [&]() {
        mothership.active = false;
        mothership.hp = MOTHERSHIP_MAX_HP;
        mothership.maxHp = MOTHERSHIP_MAX_HP;
        mothership.direction = 1.f;
        mothership.fireTimer = 1.3f;
        mothership.hitFlash = 0.f;
        mothership.hitbox.setPosition(WIDTH * 0.5f - mothership.hitbox.getSize().x * 0.5f, 130.f);
    };
    resetMothership();

    std::vector<Bullet> bullets;
    std::vector<Drone> drones = {
        Drone{{0.f, 0.f}, 0.4f, 0.45f, -1.f},
        Drone{{0.f, 0.f}, 2.8f, 0.9f, 1.f}
    };
    int score = 0;
    int lives = 3;
    float alienDirection = 1.f;
    float alienSpeed = 34.f;
    float enemyShootTimer = 1.1f;
    float laserDamageTimer = 0.f;
    bool gameOver = false;
    bool won = false;
    bool laserActive = false;
    bool forceFieldActive = false;
    sf::Clock clock;
    float elapsed = 0.f;

    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        elapsed += dt;

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
                window.close();
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::F && !gameOver)
                forceFieldActive = !forceFieldActive;
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter && gameOver) {
                score = 0; lives = 3; bullets.clear(); resetAliens(); resetMothership();
                alienDirection = 1.f; alienSpeed = 34.f;
                enemyShootTimer = 1.1f; laserDamageTimer = 0.f;
                gameOver = false; won = false; laserActive = false; forceFieldActive = false;
                drones[0].fireTimer = 0.45f; drones[1].fireTimer = 0.9f;
                player.setPosition(WIDTH / 2.f - 24.f, HEIGHT - 82.f);
            }
        }

        if (!gameOver) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::A))
                player.move(-390.f * dt, 0.f);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::D))
                player.move(390.f * dt, 0.f);
            player.setPosition(std::clamp(player.getPosition().x, 18.f, WIDTH - 66.f), player.getPosition().y);

            for (auto& drone : drones) {
                drone.position.x = player.getPosition().x + 24.f + drone.side * (48.f + 9.f * std::sin(elapsed * 2.1f + drone.phase));
                drone.position.y = player.getPosition().y + 10.f + 13.f * std::sin(elapsed * 3.0f + drone.phase);
                drone.fireTimer -= dt;
                if (drone.fireTimer <= 0.f) {
                    const float horizontal = (static_cast<float>(std::rand() % 241) - 120.f);
                    const float vertical = -(275.f + static_cast<float>(std::rand() % 150));
                    Bullet droneShot;
                    droneShot.shape.setSize({ 5.f, 13.f });
                    droneShot.shape.setPosition(drone.position.x - 2.5f, drone.position.y - 15.f);
                    droneShot.shape.setFillColor(MINT);
                    droneShot.velocity = { horizontal, vertical };
                    droneShot.owner = BulletOwner::Drone;
                    bullets.push_back(droneShot);
                    drone.fireTimer = 0.32f + static_cast<float>(std::rand() % 90) / 100.f;
                }
            }

            if (aliens.empty() && !mothership.active) {
                mothership.active = true;
            }

            laserActive = sf::Keyboard::isKeyPressed(sf::Keyboard::Space);
            laserDamageTimer = std::max(0.f, laserDamageTimer - dt);
            if (laserActive) {
                sf::FloatRect laserHitbox(
                    player.getPosition().x + player.getSize().x * 0.5f - 21.f,
                    105.f,
                    42.f,
                    player.getPosition().y - 105.f
                );

                for (std::size_t i = 0; i < aliens.size();) {
                    if (laserHitbox.intersects(aliens[i].getGlobalBounds())) {
                        aliens.erase(aliens.begin() + static_cast<long>(i));
                        score += 50;
                    }
                    else {
                        ++i;
                    }
                }

                if (mothership.active && laserDamageTimer <= 0.f &&
                    laserHitbox.intersects(mothership.hitbox.getGlobalBounds())) {
                    mothership.hp -= 25;
                    mothership.hitFlash = 0.08f;
                    laserDamageTimer = 0.06f;
                    if (mothership.hp <= 0) {
                        mothership.active = false;
                        score += 1000;
                    }
                }
            }

            if (mothership.active) {
                mothership.hitFlash = std::max(0.f, mothership.hitFlash - dt);
                const float nextX = mothership.hitbox.getPosition().x + mothership.direction * mothership.speed * dt;
                if (nextX < 28.f) {
                    mothership.direction = 1.f;
                }
                else if (nextX + mothership.hitbox.getSize().x > WIDTH - 28.f) {
                    mothership.direction = -1.f;
                }
                mothership.hitbox.move(mothership.direction * mothership.speed * dt, 0.f);

                mothership.fireTimer -= dt;
                if (mothership.fireTimer <= 0.f) {
                    const float baseX = mothership.hitbox.getPosition().x + mothership.hitbox.getSize().x * 0.5f;
                    const float baseY = mothership.hitbox.getPosition().y + mothership.hitbox.getSize().y;
                    for (float vx : { -110.f, 0.f, 110.f }) {
                        Bullet shot;
                        shot.shape.setSize({ 6.f, 18.f });
                        shot.shape.setPosition(baseX - 3.f, baseY);
                        shot.velocity = { vx, 270.f };
                        shot.owner = BulletOwner::Alien;
                        bullets.push_back(shot);
                    }
                    mothership.fireTimer = 1.45f;
                }
            }
            else if (!aliens.empty()) {
                bool hitEdge = false;
                for (const auto& alien : aliens) {
                    const float nextX = alien.getPosition().x + alienDirection * alienSpeed * dt;
                    if (nextX < 22.f || nextX + alien.getSize().x > WIDTH - 22.f) hitEdge = true;
                }
                if (hitEdge) {
                    alienDirection *= -1.f;
                    for (auto& alien : aliens) alien.move(0.f, 19.f);
                }
                else {
                    for (auto& alien : aliens) alien.move(alienDirection * alienSpeed * dt, 0.f);
                }
            }

            enemyShootTimer -= dt;
            if (!aliens.empty() && enemyShootTimer <= 0.f) {
                const auto& shooter = aliens[static_cast<std::size_t>(std::rand()) % aliens.size()];
                Bullet b;
                b.shape.setSize({ 4.f, 17.f });
                b.shape.setPosition(shooter.getPosition().x + 13.f, shooter.getPosition().y + 23.f);
                b.velocity = { 0.f, 285.f };
                b.owner = BulletOwner::Alien;
                bullets.push_back(b);
                enemyShootTimer = 0.7f + static_cast<float>(std::rand() % 100) / 100.f;
            }

            for (auto& bullet : bullets) {
                bullet.shape.move(bullet.velocity * dt);
            }

            for (std::size_t i = 0; i < bullets.size();) {
                Bullet& bullet = bullets[i];
                const sf::Vector2f pos = bullet.shape.getPosition();
                bool remove = pos.y < -40.f || pos.y > HEIGHT + 40.f || pos.x < -40.f || pos.x > WIDTH + 40.f;

                if (!remove && forceFieldActive) {
                    deflectFromForceField(bullet, player, SHIELD_RADIUS);
                }

                if (!remove && bullet.owner != BulletOwner::Alien) {
                    for (std::size_t j = 0; j < aliens.size() && !remove; ++j) {
                        if (bullet.shape.getGlobalBounds().intersects(aliens[j].getGlobalBounds())) {
                            aliens.erase(aliens.begin() + static_cast<long>(j));
                            score += bullet.deflections > 0 ? 25 : 10;
                            remove = true;
                        }
                    }
                    if (!remove && mothership.active &&
                        bullet.shape.getGlobalBounds().intersects(mothership.hitbox.getGlobalBounds())) {
                        mothership.hp -= bullet.deflections > 0 ? 60 : 15;
                        mothership.hitFlash = 0.08f;
                        remove = true;
                        if (mothership.hp <= 0) {
                            mothership.active = false;
                            score += 1000;
                        }
                    }
                }
                else if (!remove && bullet.shape.getGlobalBounds().intersects(player.getGlobalBounds())) {
                    remove = true;
                    --lives;
                    player.setPosition(WIDTH / 2.f - 24.f, HEIGHT - 82.f);
                    if (lives <= 0) gameOver = true;
                }

                if (remove) bullets.erase(bullets.begin() + static_cast<long>(i));
                else ++i;
            }

            alienSpeed = 34.f + (50.f - static_cast<float>(aliens.size())) * 1.65f;
            for (const auto& alien : aliens) {
                if (alien.getPosition().y + alien.getSize().y >= player.getPosition().y - 5.f)
                    gameOver = true;
            }
            if (aliens.empty() && !mothership.active && mothership.hp <= 0) {
                gameOver = true;
                won = true;
            }
        }

        window.clear();
        drawBackground(window, stars, elapsed);

        sf::RectangleShape boundary({ 956.f, 590.f });
        boundary.setPosition(22.f, 105.f);
        boundary.setFillColor(sf::Color::Transparent);
        boundary.setOutlineThickness(1.f);
        boundary.setOutlineColor(sf::Color(70, 110, 165, 55));
        window.draw(boundary);

        if (laserActive && !gameOver) drawLaser(window, player, elapsed);
        drawMothership(window, mothership, elapsed);
        for (std::size_t i = 0; i < aliens.size(); ++i) drawAlien(window, aliens[i], elapsed, i);
        for (const auto& bullet : bullets) drawBullet(window, bullet);
        drawPlayer(window, player, elapsed);
        for (const auto& drone : drones) drawDrone(window, drone, elapsed);
        if (forceFieldActive && !gameOver) drawForceField(window, player, elapsed);
        drawHud(window, score, lives, aliens.size(), mothership);

        drawText(window, "MOVE  A D OR ARROWS", 34.f, 676.f, 1.0f, sf::Color(115, 150, 195));
        drawText(window, "SPACE LAZOR", 390.f, 676.f, 1.0f,
            laserActive ? CYAN : sf::Color(115, 150, 195));
        drawText(window, "F FORCE FIELD", 735.f, 676.f, 1.0f,
            forceFieldActive ? sf::Color(125, 225, 255) : sf::Color(115, 150, 195));

        if (gameOver) drawOverlay(window, won, score);
        window.display();
    }
    return 0;
}