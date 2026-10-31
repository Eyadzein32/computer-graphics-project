// game_object.h - base class for every object in the game world, following
// learnopengl: In Practice -> 2D Game (GameObject). Player and Enemy inherit
// from it, the same way the book's BallObject inherits from GameObject.
#pragma once
#include <glm/glm.hpp>

class GameObject
{
public:
    // object state
    glm::vec2 Position, Size, Velocity;   // Position = bottom-left corner (our y goes up)
    bool      Destroyed;
    // constructor(s)
    GameObject()
        : Position(0.0f, 0.0f), Size(1.0f, 1.0f), Velocity(0.0f, 0.0f), Destroyed(false) { }
    GameObject(glm::vec2 pos, glm::vec2 size, glm::vec2 velocity = glm::vec2(0.0f, 0.0f))
        : Position(pos), Size(size), Velocity(velocity), Destroyed(false) { }
};

// AABB - AABB collision (learnopengl: In Practice -> 2D Game -> Collisions -> Collision detection)
bool CheckCollision(GameObject& one, GameObject& two) // AABB - AABB collision
{
    // collision x-axis?
    bool collisionX = one.Position.x + one.Size.x >= two.Position.x &&
        two.Position.x + two.Size.x >= one.Position.x;
    // collision y-axis?
    bool collisionY = one.Position.y + one.Size.y >= two.Position.y &&
        two.Position.y + two.Size.y >= one.Position.y;
    // collision only if on both axes
    return collisionX && collisionY;
}
