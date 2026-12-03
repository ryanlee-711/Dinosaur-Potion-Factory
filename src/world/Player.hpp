#pragma once

#include "../main/Rect.hpp"
#include "Entity.hpp"
#include "../inventory/Effect.hpp"

#include <glm/glm.hpp>
#include <iosfwd>
#include <map>

struct World;
struct Tilemap;
struct ParticlePreset;

// The dwarf: movement, collision and drawing.
//
// 'position' is the point under the player's feet (bottom-center of the sprite),
struct Player : Entity {
public:
	glm::ivec2 facing = glm::ivec2(0, 1);  // last direction moved: (0,1)=down, (0,-1)=up, (+-1,0)=right/left
	bool moving = false;
	float dust_distance = 0.0f;
	static constexpr float DUST_STEP = 10.0f;
	float hover_time = 0.0f; // keeps counting, for the floating bob

	static constexpr float WALK_SPEED = 80.0f; // pixels per second (5 tiles/second)
	static constexpr float SPRINT_MULTIPLIER = 1.5f; // holding Shift multiplies walking speed by this
	static constexpr float SPEED_PER_LEVEL = 0.5f; // +50% speed per level

	// Collision box around the feet. Smaller than the sprite on purpose so only the feet collide
	static constexpr float HITBOX_W = 14.0f;
	static constexpr float HITBOX_H = 14.0f;

	// How far in front of the feet the dwarf can reach to interact (pixels).
	static constexpr float REACH = 8.0f;

	// Moves the player by input.direction and stops at solid tiles and solid entities.
	void update(FrameInput const &input, float elapsed, World const &world) override;


	Rect hitbox() const override;
	glm::vec2 body_center() const;
	void draw(Sprites &batch) const override;

	// footstep dust that fits the ground at 'feet' (grass, snow, or plain)
	static ParticlePreset const &step_dust_for(Tilemap const &map, glm::vec2 feet);
	void get_occupied(std::vector<glm::ivec2> *ans) const override;
	bool casts_shadow() const override { return false; }

	std::string save() const override;
    void load(std::string line) override;
	// Consumes both coordinate fields and keeps the fallback position if they are invalid.
	static bool read_save_position(std::istream &in, glm::vec2 &position);

	// The area right in front of the feet, in the facing direction.
	// Whatever entity this overlaps is what pressing E interacts with.
	Rect interact_box() const;

	// The tile directly in front of the dwarf (for tile-based things later, like placing machines).
	glm::ivec2 facing_tile() const;

	// ---- effects (speed, strength, ... see Effect.cpp) ----
	struct ActiveEffect {
		float time_left = 0.0f; // seconds
		int level = 0;
	};

	// Give an effect. Same effect again: a higher level replaces it, the same level keeps the
	// longer of the two timers, a lower level is ignored (the stronger one keeps running).
	void add_effect(effect_id_t const &id, float seconds, int level);

	// Level of an active effect, 0 if the player doesn't have it.
	int effect_level(effect_id_t const &id) const;

	std::map< effect_id_t, ActiveEffect > const &active_effects() const { return effects; }
	ItemRecord held_item = ItemRecord{"", 0};

private:
	void move_axis(int axis, float amount, World const &world);
	std::map< effect_id_t, ActiveEffect > effects; // active effects by id
	float animation_timer = 0.0f;
};
