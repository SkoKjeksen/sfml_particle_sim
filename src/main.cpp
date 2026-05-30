#include <SFML/Graphics.hpp>
// #include <SFML/Graphics/CircleShape.hpp>
// #include <SFML/Graphics/Color.hpp>
// #include <SFML/Graphics/Rect.hpp>
// #include <SFML/Graphics/RectangleShape.hpp>
// #include <SFML/Graphics/RenderWindow.hpp>
#include "particle.hpp"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/WindowBase.hpp>
#include <execution>

#define COLLISION_SECTOR_ROW 10
#define COLLISION_SECTORS COLLISION_SECTOR_ROW* COLLISION_SECTOR_ROW
#define WIDTH 1200
#define HEIGHT 1200

int aliveParticles = 0;
const int PARTICLE_POOL_SIZE = 1000;
int cycle = 0;
std::array<particle, PARTICLE_POOL_SIZE> particlePool;

void spawn_particle(sf::RenderWindow& window, float size, int* alive_particles)
{
    sf::Vector2f mpos = (sf::Vector2f)sf::Mouse::getPosition(window);

    motion_t motion = {
        .x_vel = X_VEL, .y_vel = Y_VEL, .x_acc = X_ACC, .y_acc = Y_ACC};
    if (*alive_particles < PARTICLE_POOL_SIZE) {
        for (int i = 0; i < PARTICLE_POOL_SIZE; i++) {
            if (!particlePool[i].get_alive()) {
                mpos.x -= size;
                mpos.y -= size;

                particlePool[i].init(size, mpos, motion);
                (*alive_particles)++;
                break;
            }
        }
    }
    else {
        // No free particles, steal the oldest one?

        particlePool[cycle].init(size, mpos, motion);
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
                spawn_particle(*window, 20, &aliveParticles);
            }
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
                spawn_particle(*window, 10, &aliveParticles);
            }
        }
    }
}

struct Sector_t {
    sf::FloatRect bounds;
    std::vector<int> particles;
};
std::array<Sector_t, COLLISION_SECTORS> collisionSectors;
std::array<sf::RectangleShape, COLLISION_SECTORS> debugRectangles;

void init_coll_sectors(
    std::array<Sector_t, COLLISION_SECTORS>* collision_sectors,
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
            (*collision_sectors)[idx].bounds = sf::FloatRect(pos, size);

            debugRectangles[idx] = sf::RectangleShape(size);
            debugRectangles[idx].setPosition(pos);
            debugRectangles[idx].setOutlineColor(sf::Color::Green);
            debugRectangles[idx].setFillColor(sf::Color::Transparent);
            debugRectangles[idx].setOutlineThickness(1);
        }
    }
}

void check_coll_sectors(std::array<Sector_t, COLLISION_SECTORS>* coll_sectors)
{

    for (int i = 0; i < COLLISION_SECTORS; i++) {
        // Clear last frame collisions
        (*coll_sectors)[i].particles.clear();

        sf::FloatRect coll_sec = (*coll_sectors)[i].bounds;

        for (int j = 0; j < PARTICLE_POOL_SIZE; j++) {
            if (!particlePool[j].get_alive()) {
                continue;
            }
            sf::Vector2f part_pos = particlePool[j].get_position();
            float part_rad = particlePool[j].shape.getRadius();
            part_pos.x += part_rad;
            part_pos.y += part_rad;

            float sec_left = coll_sec.position.x;
            float sec_right = coll_sec.position.x + coll_sec.size.x;
            float sec_top = coll_sec.position.y;
            float sec_bottom = coll_sec.position.y + coll_sec.size.y;

            bool inside = (part_pos.x > sec_left) && (part_pos.x < sec_right) &&
                          (part_pos.y > sec_top) && (part_pos.y < sec_bottom);

            if (inside) {
                (*coll_sectors)[i].particles.push_back(j);
            }
        }
    }
}

void fine_check_coll_sectors(
    std::array<Sector_t, COLLISION_SECTORS>* coll_sectors,
    std::array<particle, PARTICLE_POOL_SIZE>* particle_pool)
{
    for (int i = 0; i < COLLISION_SECTORS; i++) {
        auto& sector = (*coll_sectors)[i];
        auto& list = (*coll_sectors)[i].particles;
        int n = list.size();

        if (n < 2) {
            continue;
        }

        for (int a = 0; a < n; a++) {
            int idxA = list[a];
            sf::Vector2f posA = (*particle_pool)[idxA].get_position();
            float radA = (*particle_pool)[idxA].shape.getRadius();
            sf::Vector2f centerA;
            centerA.x = posA.x + radA;
            centerA.y = posA.y + radA;

            for (int b = a + 1; b < n; b++) {
                int idxB = list[b];
                sf::Vector2f posB = (*particle_pool)[idxB].get_position();
                float radB = (*particle_pool)[idxB].shape.getRadius();
                sf::Vector2f centerB;
                centerB.x = posB.x + radB;
                centerB.y = posB.y + radB;

                float deltaX = centerA.x - centerB.x;
                float deltaY = centerA.y - centerB.y;
                float dist2 = deltaX * deltaX + deltaY * deltaY;
                float rad = radA + radB;
                if (dist2 < rad * rad) {
                    printf("Collision detected!\n");
                    float dist = sqrt(dist2);
          float overlap = (radA + radB) - dist;
                    sf::Vector2f normal;
                    normal.x = deltaX;
                    normal.y = deltaY;
                    normal.x /= dist;
                    normal.y /= dist;

                    motion_t motionA = (*particle_pool)[idxA].get_motion();
                    motion_t motionB = (*particle_pool)[idxB].get_motion();

                    float relativeVelX = motionA.x_vel - motionB.x_vel;
                    float relativeVelY = motionA.y_vel - motionB.y_vel;

                    // Dot products are useful???
                    float velAlongNormal =
                        relativeVelX * normal.x + relativeVelY * normal.y;

                    if (velAlongNormal > 0.0) {
                        // already moving apart
                        continue;
                    }
                    motionA.x_vel -= velAlongNormal * normal.x;
                    motionA.y_vel -= velAlongNormal * normal.y;

                    motionB.x_vel += velAlongNormal * normal.x;
                    motionB.y_vel += velAlongNormal * normal.y;
        
                    posA.x -= normal.x * overlap * 0.5f;
                    posA.y -= normal.y * overlap * 0.5f;

                    posB.x += normal.x * overlap * 0.5f;
                    posB.y += normal.y * overlap * 0.5f;

                    (*particle_pool)[idxA].set_motion(motionA);
                    (*particle_pool)[idxB].set_motion(motionB);
                      
                    (*particle_pool)[idxA].shape.setPosition(posA);
                    (*particle_pool)[idxB].shape.setPosition(posB);

                    
                }
            }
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
    init_coll_sectors(&(collisionSectors), &windowBounds);

    while (window.isOpen()) {
        sf::Time currentTime = gameClock.getElapsedTime();
        dt = currentTime - prevTime;
        prevTime = currentTime;

        poll_events(&window);

        window.clear();

        for (int i = 0; i < particlePool.size(); i++) {
            if (!particlePool[i].get_alive()) {
                continue;
            }
            particlePool[i].apply_acc(dt);
            particlePool[i].apply_drag(dt);
            particlePool[i].set_position(dt);
            particlePool[i].wall_collide(&windowBounds, dt, HEIGHT, WIDTH);
            // particle_pool[i].cull(&windowBounds, &aliveParticles);

            window.draw(particlePool[i].shape);
        }
        for (int i = 0; i < COLLISION_SECTORS; i++) {
            window.draw(debugRectangles[i]);
        }
        // collisionSector check
        check_coll_sectors(&(collisionSectors));
        fine_check_coll_sectors(&collisionSectors, &particlePool);
        window.display();
    }
}
