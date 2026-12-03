#include "Dragon.hpp"
#include "../World.hpp"
#include "../TileMap.hpp"
#include "../../starter/Load.hpp"
#include "../../starter/data_path.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

static Load< Texture > dragon_texture(LoadTagDefault, []() -> Texture const * {
    return new Texture(data_path("assets/sprites/entities/dragon.png")); //96x112, was tiles in the old tileset
});

//the sprite's top-left, relative to the dragon's position (it used to sit on map tiles (133,42)-(138,48))
static glm::vec2 const SPRITE_OFFSET = glm::vec2(16.0f, -112.0f);


Dragon::Dragon() : inventory(3) {
    inventory.set_rule(0, Inventory::SlotRule{ .required_tags = 0u });
    inventory.set_rule(1, Inventory::SlotRule{ .required_tags = 0u });
    inventory.set_rule(2, Inventory::SlotRule{ .can_insert = false });
}


//enough of each input in the two input slots (other things in them don't matter), and room in the output slot
bool Dragon::can_make(Recipe const &recipe) const {
    for (ItemRecord const &item : recipe.items_in) {
        int count = 0;
        for (int slot = 0; slot < 2; ++slot) {
            if (inventory.get_slot_id(slot) == item.first) count += inventory.get_slot_count(slot);
        }
        if (count < item.second) return false;
    }
    for (ItemRecord const &item : recipe.items_out) {
        if (inventory.space_for_in_slot_range(item.first, 2, 3) < item.second) return false;
    }
    return true;
}

std::vector< Recipe const * > Dragon::makeable() const {
    std::vector< Recipe const * > list;
    if (auto recipes = Recipe::get_recipes("dragon")) {
        for (Recipe const &recipe : *recipes) {
            if (can_make(recipe)) list.push_back(&recipe);
        }
    }
    return list;
}

void Dragon::request(Recipe const *recipe) {
    if (recipe == nullptr || !can_make(*recipe)) return;
    current_recipe = recipe;
    processing_timer = recipe->time_cost;
}

void Dragon::update(FrameInput const &, float elapsed, World const &world) {
    // smiths only the recipe the dwarf picked, once; drops the pick if its materials were taken out
    if (current_recipe == nullptr) return;
    if (!can_make(*current_recipe)) {
        current_recipe = nullptr;
        processing_timer = 0.0f;
        return;
    }
    processing_timer -= elapsed;
    if (processing_timer > 0.0f) return;

    for (ItemRecord const &item : current_recipe->items_in) {
        inventory.remove(item.first, item.second);
    }
    for (ItemRecord const &item : current_recipe->items_out) {
        inventory.add_to_slot_range(item.first, item.second, 2, 3);
        if (world.made_items) world.made_items->insert(item.first);
    }
    current_recipe = nullptr;
    processing_timer = 0.0f;
}

void Dragon::draw(Sprites &batch) const {
    batch.draw(*dragon_texture, Rect{0.0f, 0.0f, 96.0f, 112.0f}, glm::round(position) + SPRITE_OFFSET);
}

glm::vec2 Dragon::hint_anchor() const {
    return position + SPRITE_OFFSET + glm::vec2(48.0f, 80.0f);
}

glm::vec2 Dragon::marker_anchor() const {
    return hint_anchor(); //same spot as the E key (over its horns would be off screen up close)
}

auto Dragon::hitbox() const -> Rect {
    return Rect{position.x, position.y - 32.0f, 128.0f, 48.0f};
}

void Dragon::get_occupied(std::vector<glm::ivec2> *ans) const {
    auto tile = Tilemap::tile_at_point(position + glm::vec2{GameConfig::TILE_SIZE / 2.0f});
    for (int y = 0; y < 3; ++y) {
        for (int x = 0; x < 8; ++x) {
            ans->emplace_back(tile + glm::ivec2{x, -y});
        }
    }
}

void Dragon::on_interact(Context &ctx) {
    // should trigger inventory display through some mechanism
    ctx.open_container = &inventory;
}

auto Dragon::get_inventory() -> Inventory* {
    return &inventory;
}


float Dragon::get_progress() const {
    if (current_recipe == nullptr || current_recipe->time_cost <= 0.0f) return 0.0f;
    return std::clamp(1.0f - processing_timer / current_recipe->time_cost, 0.0f, 1.0f);
}

std::string Dragon::save() const {
    std::ostringstream ss;
    ss << uid;
    ss << ' ' << "dragon";
    ss << ' ' << position.x << ' ' << position.y;
    for (size_t idx = 0; idx < inventory.size(); ++idx) {
        item_id_t id = inventory.get_slot_id(int(idx));
        ss << ' ' << (id.empty() ? "null" : id) << ' ' << inventory.get_slot_count(int(idx));
    }
    Recipe::save_progress(ss, current_recipe, processing_timer);
    return ss.str();
}

void Dragon::load(std::string line) {
    std::istringstream ss(line);

    /**
     * Store Format:
     *   <uid> dragon <pos.x> <pos.y> [<slot id> <count>] x3
     */
    uint32_t read_uid;
    std::string entity_type;

    if (!(ss >> read_uid >> entity_type)) {
        throw std::runtime_error{"UID read failure"};
    }
    if (read_uid != uid && uid != 0) {
        throw std::runtime_error{"Loaded data mismatches the entity's UID!"};
    }

    if (!(ss >> position.x >> position.y)) {
        throw std::runtime_error{"Didn't read position"};
    }
    // its smithing slots (optional: older saves don't have them)
    for (size_t idx = 0; idx < inventory.size(); ++idx) {
        item_id_t id;
        int count = 0;
        if (!(ss >> id >> count)) break;
        if (id == "null") id = "";
        inventory.set_slot(idx, id, count);
    }
    current_recipe = Recipe::load_progress(ss, "dragon", processing_timer);
}
