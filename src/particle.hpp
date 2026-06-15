
#ifndef PARTICLE_HPP
#define PARTICLE_HPP

#include <SFML/Graphics.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#define X_VEL 1000
#define Y_VEL 0
#define X_ACC 0
#define Y_ACC 9.81 * 100

typedef struct {
    float x_vel, y_vel, x_acc, y_acc;
} motion_t;

class particle {
  public:
    sf::CircleShape shape;

    motion_t& get_motion();

    void set_motion(motion_t inp);
    bool get_alive();
    void apply_drag(sf::Time dt);
    void apply_acc(sf::Time dt);
    void set_position(sf::Time dt);
    void kill(void);
    void init(float size, sf::Vector2f pos, motion_t motion);
    void reset(float size, sf::Vector2f pos, motion_t m);
    void wall_collide(sf::Vector2u& window_bounds, sf::Time dt, int height,
                      int width);
    void cull(sf::Vector2u& window_bounds, int& alive_particles);

  private:
    bool alive = false;
    motion_t motion = {
        .x_vel = X_VEL, .y_vel = Y_VEL, .x_acc = X_ACC, .y_acc = Y_ACC};
    float drag = 0.4;
    float mass;
};

#endif
