#pragma once

#include "../starter/Mode.hpp"
#include "../rendering/Camera2D.hpp"
#include "../rendering/PixelCanvas.hpp"
#include "../rendering/Sprites.hpp"
#include "../rendering/TextRenderer.hpp"
#include "../world/TileMap.hpp"

#include <string>

class Music;

class TitleMode : public Mode
{
public:
	TitleMode();
	bool handle_event(SDL_Event const &event, glm::uvec2 const &window_size) override;
	void update(float elapsed) override;
	void draw(glm::uvec2 const &drawable_size) override;

private:
	void start_game(bool new_game);

	Tilemap map;
	Texture tileset;
	Texture title;
	Texture button;
	TextBuffer text;
	PixelCanvas canvas;
	Sprites batch;
	Camera2D camera;
	glm::vec2 backdrop_center{0.0f};
	std::shared_ptr<Music> music;
	bool has_save = false;
	bool confirm_new_game = false;
	float start_fade = 0.0f;
	std::string message;
};
