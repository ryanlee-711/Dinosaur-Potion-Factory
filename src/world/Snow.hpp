#pragma once

#include "../rendering/Sprites.hpp"

#include <glm/glm.hpp>

// Snow falling in the peaks
namespace Snow {
	// the peaks, in world pixels: east of the cave (x >= 184 tiles), above this line.
	// Snow fades out over the last FADE pixels above BOTTOM, so it doesn't stop at a hard edge.
	constexpr float LEFT = 184.0f * 16.0f;
	constexpr float BOTTOM = 55.0f * 16.0f;
	constexpr float FADE = 160.0f;

	// same line the cold slow-down starts at (Player::update)
	constexpr float COLD_LINE = 750.0f;

	float amount(glm::vec2 position);

	void draw_snow(Sprites &batch, glm::vec2 view_min, glm::vec2 view_max, float time);

	// darkens the whole view; 'strength' 0..1 (0 draws nothing)
	void draw_dim(Sprites &batch, glm::vec2 view_min, glm::vec2 view_max, float strength);
}