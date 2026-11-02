// game_object.h - base class for game objects
#ifndef GAME_OBJECT_H
#define GAME_OBJECT_H
#include <glm/glm.hpp>

class GameObject
{
public:
    // object state
    glm::vec2 Position, Size, Velocity;   // position is the bottom-left corner
    bool      Destroyed;
    // constructors
    GameObject()
        : Position(0.0f, 0.0f), Size(1.0f, 1.0f), Velocity(0.0f, 0.0f), Destroyed(false) { }
    GameObject(glm::vec2 pos, glm::vec2 size, glm::vec2 velocity = glm::vec2(0.0f, 0.0f))
        : Position(pos), Size(size), Velocity(velocity), Destroyed(false) { }
};

// checks if two boxes overlap
bool CheckCollision(GameObject& one, GameObject& two)
{
    // overlap on x
    bool collisionX = one.Position.x + one.Size.x >= two.Position.x &&
        two.Position.x + two.Size.x >= one.Position.x;
    // overlap on y
    bool collisionY = one.Position.y + one.Size.y >= two.Position.y &&
        two.Position.y + two.Size.y >= one.Position.y;
    // hit only if both overlap
    return collisionX && collisionY;
}

#endif
