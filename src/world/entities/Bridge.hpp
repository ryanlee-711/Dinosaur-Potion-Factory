#pragma once
#include "Npc.hpp"

class Bridge : public Npc {
public:
    Bridge() : Npc("bridge") {}

    void update(FrameInput const &, float, World const &) override {}
    void on_interact(Context &) override {}

    void draw(Sprites &batch) const override;
    Rect hitbox() const override;
    // the "!" and the E bubble sit just above the top middle of the bridge (its position is the sprite's top-left corner)
    glm::vec2 marker_anchor() const override;
    glm::vec2 hint_anchor() const override;
    void get_occupied(std::vector<glm::ivec2> *out) const override;

    void repair() {
        repaired = true;
        collision_layer = 0;
    }
    int bridge_num = 0;

private:
    bool repaired = false;

};