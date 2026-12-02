#include "Bridge.hpp"
#include "Bridge.hpp"
#include "../World.hpp"
#include "../TileMap.hpp"
#include "../../starter/data_path.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>

void Bridge::draw(Sprites &batch) const {
	if (bridge_num == 0) batch.draw(**def->texture, Rect{64.0f * float(!repaired), 0.0f, 64.0f, 128.0f}, position);
	else  batch.draw(**def->texture, Rect{0.0f, 64.0f * float(!repaired), 128.0f, 64.0f}, position);
}

auto Bridge::hitbox() const -> Rect {
	if (bridge_num == 0)
		return Rect{position.x, position.y, 64.0f, 128.0f};
	else
		return Rect{position.x, position.y, 128.0f, 64.0f};
}

//top-center of the bridge art: bridge 1 is 64x128 (vertical, art from y 1), bridge 2 is 128x64 (horizontal, art from y 7)
static glm::vec2 bridge_top_center(glm::vec2 top_left, int bridge_num) {
	return top_left + (bridge_num == 0 ? glm::vec2(32.0f, 1.0f) : glm::vec2(64.0f, 7.0f));
}

glm::vec2 Bridge::marker_anchor() const {
	return bridge_top_center(position, bridge_num) - glm::vec2(0.0f, 2.0f); //(anchor = bottom of the "!")
}

glm::vec2 Bridge::hint_anchor() const {
	return bridge_top_center(position, bridge_num); //(anchor = tip of the bubble's tail)
}

void Bridge::get_occupied(std::vector<glm::ivec2> *ans) const {
	// temp
	ans->emplace_back(Tilemap::tile_at_point(position));
}