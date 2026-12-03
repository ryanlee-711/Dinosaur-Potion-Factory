#pragma once

#include "../Entity.hpp"
#include "../Components.hpp"
#include "../../main/Rect.hpp"
#include "../../rendering/Sprites.hpp"
#include "../../inventory/Recipe.hpp"

#include <glm/glm.hpp>

#include <vector>

class Dragon : public Entity, public IInteractable, public IInventoryHolder, public IProgress, public IHintable
{
    /* Dragon implementation for demo. */
public:
    Dragon();
    ~Dragon() = default;

    // Entity
    void update(FrameInput const &input, float elapsed, World const &world) override;
    auto hitbox() const -> Rect override;
    void draw(Sprites &batch) const override;
    void get_occupied(std::vector<glm::ivec2> *ans) const override;
    bool casts_shadow() const override { return false; };

    std::string save() const override;
    void load(std::string line) override;

    // IInteractable
    void on_interact(Context &ctx) override;

    // IInventoryHolder
    auto get_inventory() -> Inventory * override;

    // IProgress
    float get_progress() const override;

    // IHintable: the E key over its head while the dwarf faces it
    bool show_hint() const override { return true; }
    item_id_t hint_tool() const override { return ""; }
    glm::vec2 hint_anchor() const override; // between its claws

    // Where the "!" floats (bottom center of it) when the main quest is ready, world pixels
    glm::vec2 marker_anchor() const;

    // Smithing: the dragon only smiths what the dwarf picks (PlayMode's smithing panel), one per pick,
    // so shared materials (copper!) don't get used on the wrong machine.
    std::vector<Recipe const *> makeable() const; // what the two input slots have enough for (and room for)
    void request(Recipe const *recipe);           // smith one of these (replaces any unfinished pick)
    Recipe const *requested() const { return current_recipe; }

private:
    bool can_make(Recipe const &recipe) const;
    Inventory inventory;
    float processing_timer = 0.0f;
    const Recipe *current_recipe = nullptr;
};
