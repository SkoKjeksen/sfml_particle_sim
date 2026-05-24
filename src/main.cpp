#include <SFML/Graphics.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <execution>

#define PARTICLE_RAD 40
#define WIDTH 800
#define HEIGHT 600

int alive_particles = 0;

class particle {
  public:
    sf::CircleShape shape;
    
    //Setters and getters :)
    float get_x_vel(){return x_vel;}
    float get_y_vel(){return y_vel;}
    void set_x_vel(float vel){x_vel = vel;}
    void set_y_vel(float vel){y_vel = vel;}
    bool get_alive(){return alive;}
    sf::Vector2f get_position(){return shape.getPosition();}
    
    //Physics
    void apply_drag(sf::Time dt)
    {
        x_vel -= x_vel * drag * dt.asSeconds() * 0.1*shape.getRadius();
        y_vel -= y_vel * drag * dt.asSeconds() * 0.1*shape.getRadius();
    }
    void apply_acc(sf::Time dt)
    {
        x_vel += x_acc * dt.asSeconds();
        y_vel += y_acc * dt.asSeconds();
    }
    void set_position(sf::Time dt)
    {
        sf::Vector2f pos = get_position();
        pos.x += x_vel * dt.asSeconds();
        pos.y += y_vel * dt.asSeconds();
        shape.setPosition(pos);
    }
    //object management
    void update(sf::Time dt)
    {
        apply_acc(dt);
        apply_drag(dt);
        set_position(dt);
    }
    void kill(void) {alive = false;}
    void init(float size, sf::Vector2f pos)
    {
        shape.setRadius(size);
        shape.setPosition(pos);
        alive = true;
        x_vel = 1000.0;
        y_vel = 0.0;
        x_acc = 0;
        y_acc = 9.81 * 100;

    }
    void wall_collide(sf::Vector2u* window_bounds, sf::Time dt)
    {
        float rad = shape.getRadius();

        sf::Vector2f pos = get_position();
        float x = pos.x;
        float y = pos.y;

        bool collided_x = x < 0 || x > window_bounds->x - 2 * rad;
        bool collided_y = y < 0 || y > window_bounds->y - 2 * rad;

        if (collided_y) {
            if (pos.y >= HEIGHT - 2 * rad) {
                pos.y = HEIGHT - 2 * rad;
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
            printf("collided_x!\n");
            if (pos.x >= WIDTH - 2 * rad) {
                pos.x = WIDTH - 2 * rad;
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

void cull(sf::Vector2u* window_bounds)
{
        float x_vel = get_x_vel();
        float y_vel = get_y_vel();

        // bool out = x < -shape.getRadius() || x > window_bounds->x + shape.getRadius() ||
        //            y < -shape.getRadius() || y > window_bounds->y + shape.getRadius();

          bool out = (x_vel < 0.1 && x_vel > -0.1) && (y_vel < 0.1 && y_vel > -0.1) ;
        if (out) {
            kill();
            alive_particles--;
            printf("boii obliterated!\n");
        }
}
  private:
    bool alive = false;
    float x_vel = 1000.0;
    float y_vel = 0.0;
    float x_acc = 0;
    float y_acc = 9.81 * 100;
    float drag = 0.4;
    float mass = 1;
};

const int PARTICLE_POOL_SIZE = 10;
int cycle = 0;
std::array<particle, PARTICLE_POOL_SIZE> particle_pool;

void spawn_particle(sf::RenderWindow& window, float size)
{
  sf::Vector2f mpos = (sf::Vector2f)sf::Mouse::getPosition(window);
  if (alive_particles < PARTICLE_POOL_SIZE) {
    for (int i = 0; i < PARTICLE_POOL_SIZE; i++) {
        if (!particle_pool[i].get_alive()) {
            mpos.x -= size;
            mpos.y -= size;

            particle_pool[i].init(size, mpos);
            alive_particles++;
            break;
        }
    }
  }else {
    //No free particles, steal the oldest one?

    particle_pool[cycle].init(size, mpos);
    cycle++;
    if (cycle >= PARTICLE_POOL_SIZE){ cycle = 0;}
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
                spawn_particle(*window, PARTICLE_RAD);
            }
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
                spawn_particle(*window, 10);
      }
        }
    }
}

int main()
{
    sf::Clock gameClock;
    sf::Time dt;
    sf::Time prevTime;
    sf::RenderWindow window(sf::VideoMode({WIDTH, HEIGHT}), "SFML works!");
    sf::Vector2u windowBounds = window.getSize();
    // printf("x: %d, x:%d\n", windowBounds.x, windowBounds.y);

    while (window.isOpen()) {
        sf::Time currentTime = gameClock.getElapsedTime();
        dt = currentTime - prevTime;
        prevTime = currentTime;

        poll_events(&window);

        window.clear();
        // cull(&windowBounds);
        // collide(&windowBounds, dt);
        for (int i = 0; i < particle_pool.size(); i++) {
            if (!particle_pool[i].get_alive()) {
                continue;
            }
            particle_pool[i].apply_acc(dt);
            particle_pool[i].apply_drag(dt);
            particle_pool[i].set_position(dt);
            particle_pool[i].wall_collide(&windowBounds, dt);
            particle_pool[i].cull(&windowBounds);

            window.draw(particle_pool[i].shape);
        }
        window.display();
    }
}

