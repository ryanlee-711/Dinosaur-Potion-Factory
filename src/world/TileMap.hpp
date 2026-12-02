#pragma once

#include "../main/Rect.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <cstddef>
#include <deque>
#include <functional>
#include <string>
#include <vector>

struct Sprites;
struct Texture;

// A grid of tiles loaded from a binary .map file
//
// Coordinates:
//   - tile coordinates: (column, row), (0,0) is the top-left tile
//   - world coordinates: art pixels, (0,0) is the top-left corner of the map, y grows down
//   - tile (tx, ty) covers world pixels [tx*TILE_SIZE, (tx+1)*TILE_SIZE)
struct Tilemap {
	enum Area : uint8_t {
		Cave,
		BackCave,
		Mountainside,
		Woods,
		Peaks,
	};
	static constexpr uint8_t AREA_COUNT = 5;
	using AreaRects = std::array<std::vector<Rect>, AREA_COUNT>;

	// Loads the map
	explicit Tilemap(std::string const &map_path);

	glm::uvec2 size = glm::uvec2(0);   // in tiles
	uint32_t num_layers = 0;
	std::string tileset_path;          // relative to the dist/ folder
	std::string map_path = "INVALID_PATH";

	// each layer is row-major; each entry indexes tile_types
	std::vector<std::vector< int32_t >> tile_layers;
	std::vector<float> layer_visibilities;
	AreaRects area_rects; // world pixels, indexed by Area

	// --- queries ---
	glm::vec2 size_px() const;
	bool in_bounds(glm::ivec2 tile) const;
	int32_t tile_at(glm::ivec2 tile, size_t layer) const; // tile must be in bounds
	bool is_solid(glm::ivec2 tile) const;            // outside the map counts as solid
	bool overlaps_solid(Rect const &box) const;      // does a world-space box touch any solid tile?
	uint32_t collision_layer_at(glm::ivec2 tile) const;   // outside the map counts as solid

	static glm::ivec2 tile_at_point(glm::vec2 world_px);
	static glm::vec2 tile_center(glm::ivec2 tile);
	// Bottom-center of a tile: the 'position' to give an entity that stands on that tile
	static glm::vec2 tile_base(glm::ivec2 tile);
	static glm::vec2 tile_topleft(glm::ivec2 tile);
	// The world-pixel rectangle a tile covers
	static Rect tile_rect(glm::ivec2 tile);

	// CPU copy of the tileset image, so the game can ask what the ground looks like somewhere
	void load_tileset_pixels(std::string const &png_path);
	// color of the topmost non-transparent tile pixel at a world point (alpha 0 = nothing there)
	glm::u8vec4 ground_color(glm::vec2 world_px) const;

	// Throws if any tile type points past the end of the tileset image
	void validate_tileset(Texture const &tileset) const;

	// Draws only the tiles inside [view_min, view_max)
	void draw(Sprites &batch, Texture const &tileset, glm::vec2 view_min, glm::vec2 view_max) const;

	// Used by editor
	void save();

private:
	std::vector< glm::u8vec4 > tileset_pixels; // row 0 = top of the image
	glm::uvec2 tileset_size = glm::uvec2(0);
};

struct TileHash {
	std::size_t operator()(glm::ivec2 const &tile) const {
		// https://stackoverflow.com/questions/22826326/good-hashcode-function-for-2d-coordinates

		size_t tmp = static_cast<size_t>(tile.y * 2 + tile.x + 1);
        size_t value = 4 * static_cast<size_t>(tile.x) + tmp * tmp;
		return std::hash<size_t>{}(value);
	}
};