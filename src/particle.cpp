#include "particle.hpp"
#include <SFML/Graphics.hpp> 
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

// Setters and getters :)
float particle::get_x_vel()
{
    return motion.x_vel;
}
float particle::get_y_vel()
{
    return motion.y_vel;
}
motion_t particle::get_motion()
{
    return motion;
}
bool particle::get_alive()
{
    return alive;
}
sf::Vector2f particle::get_position()
{
    return shape.getPosition();
}

void particle::set_x_vel(float vel)
{
    motion.x_vel = vel;
}
void particle::set_y_vel(float vel)
{
    motion.y_vel = vel;
}
void particle::set_motion(motion_t inp)
{
    motion = inp;
}
// Physics
void particle::apply_drag(sf::Time dt)
{
    motion.x_vel -=
        motion.x_vel * drag * dt.asSeconds() * 0.1 * shape.getRadius();
    motion.y_vel -=
        motion.y_vel * drag * dt.asSeconds() * 0.1 * shape.getRadius();
}
void particle::apply_acc(sf::Time dt)
{
    motion.x_vel += motion.x_acc * dt.asSeconds();
    motion.y_vel += motion.y_acc * dt.asSeconds();
}
void particle::set_position(sf::Time dt)
{
    sf::Vector2f pos = get_position();
    pos.x += motion.x_vel * dt.asSeconds();
    pos.y += motion.y_vel * dt.asSeconds();
    shape.setPosition(pos);
}
// object management
void particle::kill(void)
{
    alive = false;
}
void particle::init(float size, sf::Vector2f pos, motion_t motion)
{
    shape.setRadius(size);
    shape.setPosition(pos);
    alive = true;
    motion.x_vel = motion.x_vel;
    motion.y_vel = motion.y_vel;
    motion.x_acc = motion.x_acc;
    motion.y_acc = motion.y_acc;

    mass = 2*3.14*size;
}
void particle::wall_collide(sf::Vector2u* window_bounds, sf::Time dt,
                            int height, int width)
{
    float rad = shape.getRadius();

    sf::Vector2f pos = get_position();
    float x = pos.x;
    float y = pos.y;

    bool collided_x = x < 0 || x > window_bounds->x - 2 * rad;
    bool collided_y = y < 0 || y > window_bounds->y - 2 * rad;

    if (collided_y) {
        if (pos.y >= height - 2 * rad) {
            pos.y = height - 2 * rad;
            shape.setPosition(pos);
            set_y_vel(-get_y_vel());
        }
        else if (pos.y < 0) {
            pos.y = 0;
            shape.setPosition(pos);
            set_y_vel(-get_y_vel());
        }
    }
    if (collided_x) {
        // printf("collided_x!\n");
        if (pos.x >= width - 2 * rad) {
            pos.x = width - 2 * rad;
            shape.setPosition(pos);
            set_x_vel(-get_x_vel());
        }
        else if (pos.x < 0) {
            pos.x = 0;
            shape.setPosition(pos);
            set_x_vel(-get_x_vel());
        }
    }
}

void particle::cull(sf::Vector2u* window_bounds, int* alive_particles)
{
    float x_vel = get_x_vel();
    float y_vel = get_y_vel();

    // bool out = x < -shape.getRadius() || x > window_bounds->x +
    // shape.getRadius() ||
    //            y < -shape.getRadius() || y > window_bounds->y +
    //            shape.getRadius();

    bool out = (x_vel < 0.1 && x_vel > -0.1) && (y_vel < 0.1 && y_vel > -0.1);
    if (out) {
        kill();
        (*alive_particles)--;
    }
}
