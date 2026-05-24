#include <SFML/Graphics.hpp>
// #include <SFML/Graphics/CircleShape.hpp>
// #include <SFML/Graphics/Color.hpp>
// #include <SFML/Graphics/Rect.hpp>
// #include <SFML/Graphics/RectangleShape.hpp>
// #include <SFML/Graphics/RenderWindow.hpp>
#include "particle.hpp"
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/WindowBase.hpp>
#include <execution>

#define PARTICLE_RAD 40
#define COLLISION_SECTOR_ROW 10
#define COLLISION_SECTORS COLLISION_SECTOR_ROW* COLLISION_SECTOR_ROW
#define WIDTH 1200
#define HEIGHT 1200

int aliveParticles = 0;
const int PARTICLE_POOL_SIZE = 10;
int cycle = 0;
std::array<particle, PARTICLE_POOL_SIZE> particle_pool;

void spawn_particle(sf::RenderWindow& window, float size, int* alive_particles)
{
    sf::Vector2f mpos = (sf::Vector2f)sf::Mouse::getPosition(window);

    motion_t motion = {
        .x_vel = X_VEL, .y_vel = Y_VEL, .x_acc = X_ACC, .y_acc = Y_ACC};
    if (*alive_particles < PARTICLE_POOL_SIZE) {
        for (int i = 0; i < PARTICLE_POOL_SIZE; i++) {
            if (!particle_pool[i].get_alive()) {
                mpos.x -= size;
                mpos.y -= size;

                particle_pool[i].init(size, mpos, motion);
                (*alive_particles)++;
                break;
            }
        }
    }
    else {
        // No free particles, steal the oldest one?

        particle_pool[cycle].init(size, mpos, motion);
        cycle++;
        if (cycle >= PARTICLE_POOL_SIZE) {
            cycle = 0;
        }
    }
}

void poll_events(sf::RenderWindow* window)
{

    while (const std::optional event = window->pollEvent()) {
        if (event->is<sf::Event::Closed>() ||
            (event->is<sf::Event::KeyPressed>() &&
             event->getIf<sf::Event::KeyPressed>()->code ==
                 sf::Keyboard::Key::Escape))
            window->close();
        if (event->is<sf::Event::MouseButtonPressed>()) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                // Spawn a boii
                spawn_particle(*window, PARTICLE_RAD, &aliveParticles);
            }
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
                spawn_particle(*window, 10, &aliveParticles);
            }
        }
    }
}

std::array<sf::FloatRect, COLLISION_SECTORS> collisionSectors;
std::array<sf::RectangleShape, COLLISION_SECTORS> debugRectangles;

void init_coll_sectors(
    std::array<sf::FloatRect, COLLISION_SECTORS>* collision_sectors,
    sf::Vector2u* window_bounds)
{

    sf::Vector2f size;
    size.x = (window_bounds->x / (float)COLLISION_SECTOR_ROW);
    size.y = (window_bounds->y / (float)COLLISION_SECTOR_ROW);

    for (int i = 0; i < COLLISION_SECTOR_ROW; i++) {

        for (int j = 0; j < COLLISION_SECTOR_ROW; j++) {

            sf::Vector2f pos;
            pos.y = ((window_bounds->y / (float)COLLISION_SECTOR_ROW) * i);
            pos.x = ((window_bounds->x / (float)COLLISION_SECTOR_ROW) * j);

            int idx = i * COLLISION_SECTOR_ROW + j;

            (*collision_sectors)[idx] = sf::FloatRect(pos, size);

            debugRectangles[idx] = sf::RectangleShape(size);
            debugRectangles[idx].setPosition(pos);
            debugRectangles[idx].setOutlineColor(sf::Color::Green);
            debugRectangles[idx].setFillColor(sf::Color::Transparent);
            debugRectangles[idx].setOutlineThickness(1);
        }
    }
}

int main()
{
    sf::Clock gameClock;
    sf::Time dt, prevTime;
    sf::RenderWindow window(sf::VideoMode({WIDTH, HEIGHT}), "SFML works!");

    sf::Vector2u windowBounds = window.getSize();
    // Init collision_sectors
    init_coll_sectors(&collisionSectors, &windowBounds);

    while (window.isOpen()) {
        sf::Time currentTime = gameClock.getElapsedTime();
        dt = currentTime - prevTime;
        prevTime = currentTime;

        poll_events(&window);

        window.clear();

        for (int i = 0; i < particle_pool.size(); i++) {
            if (!particle_pool[i].get_alive()) {
                continue;
            }
            particle_pool[i].apply_acc(dt);
            particle_pool[i].apply_drag(dt);
            particle_pool[i].set_position(dt);
            particle_pool[i].wall_collide(&windowBounds, dt, HEIGHT, WIDTH);
            // particle_pool[i].cull(&windowBounds, &aliveParticles);

            window.draw(particle_pool[i].shape);
        }
        for (int i = 0; i < COLLISION_SECTORS; i++) {
            window.draw(debugRectangles[i]);
        }
        for (int i = 0; i < COLLISION_SECTORS; i++) {

            sf::FloatRect coll_sec = (collisionSectors[i]);

            for (int j = 0; j < PARTICLE_POOL_SIZE; j++) {
                if (!particle_pool[j].get_alive()) {
                    continue;
                }
                sf::Vector2f part_pos = particle_pool[j].get_position();

                float sec_left = coll_sec.position.x;
                float sec_right = coll_sec.position.x + coll_sec.size.x;
                float sec_top = coll_sec.position.y;
                float sec_bottom = coll_sec.position.y + coll_sec.size.y;

                bool inside =
                    (part_pos.x > sec_left) && (part_pos.x < sec_right) &&
                    (part_pos.y > sec_top) && (part_pos.y < sec_bottom);

                if (inside) {
                    printf("ball inside sector %d\n", i);
                }
            }
        }
        window.display();
    }
}
