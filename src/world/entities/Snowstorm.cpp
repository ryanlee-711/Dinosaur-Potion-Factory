#include "Snowstorm.hpp"

#include "../World.hpp"
#include "../Player.hpp"
#include "../../main/GameConfig.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>
#include <stdexcept>

using GameConfig::TILE_SIZE;

static constexpr uint32_t WALL = 0b0001;

Snowstorm::Snowstorm() {
	collision_layer = WALL; // floating only drops water/cliff/entity from the dwarf's mask, so it doesn't get through this
	collision_mask = 0;     // nothing pushes the storm around
}

void Snowstorm::update(FrameInput const &, float elapsed, World const &world) {
	time += elapsed;
	if (time > 1000.0f) time -= 1000.0f;
	collision_layer = can_enter(world.player.effect_level("warmth")) ? 0u : WALL;
}

auto Snowstorm::hitbox() const -> Rect {
	return Rect{position.x, position.y, float(size_tiles.x * TILE_SIZE), float(size_tiles.y * TILE_SIZE)};
}

// cheap repeatable "random" number in [0, 1) for flake i
static float hash01(uint32_t i, uint32_t salt) {
	uint32_t h = i * 2654435761u ^ (salt * 0x9E3779B9u);
	h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
	return float(h & 0xFFFFFF) / float(0x1000000);
}

void Snowstorm::draw_overlay(Sprites &batch) const {
	Rect box = hitbox();
	glm::vec2 center = box.min() + 0.5f * glm::vec2(box.w, box.h);
	glm::vec2 half = 0.5f * glm::vec2(box.w, box.h);

	// haze in 4px cells: thick near the walls, thin in the middle so the plant (and the dwarf) show through,
	// and fading out over a few pixels past the edge so it doesn't look like a box. Rounded corners.
	constexpr float CELL = 4.0f;
	constexpr float FRINGE = 8.0f;
	auto smooth = [](float a, float b, float x) {
		float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	};
	for (float cy = box.y - FRINGE; cy < box.y + box.h + FRINGE; cy += CELL) {
		for (float cx = box.x - FRINGE; cx < box.x + box.w + FRINGE; cx += CELL) {
			glm::vec2 p = glm::vec2(cx, cy) + glm::vec2(CELL * 0.5f);
			glm::vec2 q = glm::abs(p - center) - (half - glm::vec2(12.0f));
			float outside = glm::length(glm::max(q, glm::vec2(0.0f))) + std::min(std::max(q.x, q.y), 0.0f) - 12.0f;
			if (outside > FRINGE) continue;
			float depth = std::clamp(-outside / 24.0f, 0.0f, 1.0f);
			float swirl = 0.5f + 0.5f * std::sin(time * 1.6f + cx * 0.09f + cy * 0.13f)
			                       * std::sin(time * 0.7f - cx * 0.05f + cy * 0.07f);
			float alpha = (60.0f + 130.0f * (1.0f - smooth(0.0f, 1.0f, depth))) * (1.0f - smooth(-2.0f, FRINGE, outside));
			alpha += 25.0f * swirl * (1.0f - smooth(-2.0f, FRINGE, outside));
			batch.fill_rect(Rect{cx, cy, CELL, CELL},
				glm::u8vec4(206, 218, 234, uint8_t(std::clamp(alpha, 0.0f, 220.0f))));
		}
	}

	// flakes blowing to the lower left, wrapping around inside the storm
	uint32_t const count = uint32_t(size_tiles.x * size_tiles.y * 4);
	for (uint32_t i = 0; i < count; ++i) {
		float speed = 30.0f + 50.0f * hash01(i, 1);
		float x = hash01(i, 2) * box.w - time * speed * 0.8f;
		float y = hash01(i, 3) * box.h + time * speed;
		x += 3.0f * std::sin(time * 3.0f + hash01(i, 4) * 6.28f); // flutter
		x = std::fmod(x, box.w); if (x < 0.0f) x += box.w;
		y = std::fmod(y, box.h); if (y < 0.0f) y += box.h;
		float size = (hash01(i, 5) < 0.3f) ? 2.0f : 1.0f;
		batch.fill_rect(Rect{std::round(box.x + x), std::round(box.y + y), size, size},
			glm::u8vec4(255, 255, 255, uint8_t(170 + 80 * hash01(i, 6))));
	}
}

std::string Snowstorm::save() const {
	std::ostringstream ss;
	ss << uid << " snowstorm " << position.x << ' ' << position.y << ' ' << size_tiles.x << ' ' << size_tiles.y;
	return ss.str();
}

void Snowstorm::load(std::string line) {
	std::istringstream ss(line);
	uint32_t read_uid;
	std::string type;
	if (!(ss >> read_uid >> type)) {
		throw std::runtime_error{"UID read failure"};
	}
	if (read_uid != uid && uid != 0) {
		throw std::runtime_error{"Loaded data mismatches the entity's UID!"};
	}
	if (!(ss >> position.x >> position.y >> size_tiles.x >> size_tiles.y)) {
		throw std::runtime_error{"Didn't read snowstorm position / size"};
	}
}