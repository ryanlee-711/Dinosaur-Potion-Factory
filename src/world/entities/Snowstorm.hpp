#pragma once

#include "../Entity.hpp"
#include "../../main/Rect.hpp"
#include "../../rendering/Sprites.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

// It's a wall unless the dwarf has Warmth II or better (Extended Warmth Potion, or a Flame Potion).
// It sits on water, so you also need to be floating to reach it.
// PlayMode handles the "too cold" message and puts the dwarf back outside if Warmth II runs out inside.
//
class Snowstorm : public Entity {
public:
    static constexpr int WARMTH_NEEDED = 2;

    Snowstorm();

    // Entity
    void update(FrameInput const &input, float elapsed, World const &world) override;
    auto hitbox() const -> Rect override;
    void draw(Sprites &) const override { } // drawn by draw_overlay(), on top of everything in the world
    void get_occupied(std::vector<glm::ivec2> *) const override { } // takes no tiles: things inside it stay reachable

    std::string save() const override;
    void load(std::string line) override;

    void draw_overlay(Sprites &batch) const;

    // True if a dwarf can walk through
    static bool can_enter(int warmth_level) { return warmth_level >= WARMTH_NEEDED; }

private:
    glm::ivec2 size_tiles = glm::ivec2(8, 7);
    float time = 0.0f;
};