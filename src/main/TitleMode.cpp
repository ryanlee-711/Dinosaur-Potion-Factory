#include "TitleMode.hpp"

#include "GameConfig.hpp"
#include "PlayMode.hpp"
#include "../starter/data_path.hpp"
#include "../world/World.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>

namespace
{
	constexpr float START_FADE_HOLD = 0.5f;
	constexpr float START_FADE_SECONDS = 1.5f;

	std::optional<glm::vec2> saved_position(char const *path)
	{
		std::ifstream save(data_path(path));
		std::string line;
		std::getline(save, line); // header
		while (std::getline(save, line))
		{
			std::istringstream row(line);
			uint32_t uid;
			std::string type;
			glm::vec2 position;
			if (row >> uid >> type && type == "player" && Player::read_save_position(row, position))
			{
				return position;
			}
		}
		return std::nullopt;
	}

	struct Layout
	{
		float scale;
		Rect title;
		Rect new_game;
		Rect resume;
	};

	Layout layout(glm::vec2 size, bool has_save)
	{
		float scale = std::min(size.x / 400.0f, size.y / 360.0f);
		float top = (size.y - (has_save ? 246.0f : 200.0f) * scale) * 0.5f;
		float middle = size.x * 0.5f;
		return {
				scale,
				{middle - 100.0f * scale, top, 200.0f * scale, 150.0f * scale},
				{middle - 87.0f * scale, top + 158.0f * scale, 174.0f * scale, 38.0f * scale},
				{middle - 87.0f * scale, top + 204.0f * scale, 174.0f * scale, 38.0f * scale},
		};
	}
}

TitleMode::TitleMode()
		: map(data_path("maps/world.map")),
			tileset(data_path("assets/tileset.png")),
			title(data_path("assets/ui/menu/title.png")),
			button(data_path("assets/ui/menu/button.png")),
			text(data_path("assets/m6x11.ttf")),
			music(std::make_shared<Music>())
{
	std::error_code error;
	has_save = std::filesystem::is_regular_file(data_path(PlayMode::savefile_path), error);
	auto position = has_save ? saved_position(PlayMode::savefile_path) : std::nullopt;

	if (!position)
		position = saved_position(PlayMode::initfile_path);

	Player listener;
	listener.position = position.value_or(map.size_px() * 0.5f);
	backdrop_center = listener.body_center();
	std::vector<std::unique_ptr<Entity>> entities;
	std::unordered_map<glm::ivec2, std::vector<Entity *>, TileHash> coords;
	std::unordered_map<uint32_t, Entity *> uids;
	std::mt19937 rng;

	music->update(World{map, entities, listener, coords, uids, rng}, false, false);
}

void TitleMode::start_game(bool new_game)
{
	if (new_game && has_save && !confirm_new_game)
	{
		confirm_new_game = true;
		message = "This replaces your current save. Esc to cancel.";
		return;
	}

	try
	{
		Mode::set_current(std::make_shared<PlayMode>(new_game, music));
	}
	catch (std::exception const &error)
	{
		std::cerr << error.what() << '\n';
		message = new_game ? "Could not start a new game." : "Could not load the save.";
	}
}

bool TitleMode::handle_event(SDL_Event const &event, glm::uvec2 const &window_size)
{
	if (event.type == SDL_EVENT_KEY_DOWN)
	{
		if (event.key.key == SDLK_ESCAPE && confirm_new_game)
		{
			confirm_new_game = false;
			message.clear();
			return true;
		}
		if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)
		{
			start_game(confirm_new_game || !has_save);
			return true;
		}
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_LEFT)
	{
		auto buttons = layout(glm::vec2(window_size), has_save);
		glm::vec2 point(event.button.x, event.button.y);
		if (buttons.new_game.contains(point))
		{
			start_game(true);
		}
		else if (has_save && buttons.resume.contains(point))
		{
			start_game(false);
		}
		return true;
	}
	return false;
}

void TitleMode::update(float elapsed)
{
	start_fade = std::min(start_fade + elapsed, START_FADE_HOLD + START_FADE_SECONDS);
}

void TitleMode::draw(glm::uvec2 const &drawable_size)
{
	if (drawable_size.x == 0 || drawable_size.y == 0)
		return;

	canvas.resize(drawable_size);
	camera.follow(backdrop_center, map.size_px(), canvas.size);
	canvas.bind();
	glClearColor(0.035f, 0.025f, 0.04f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	batch.begin(camera.world_to_clip(canvas.size));
	map.draw(batch, tileset, camera.view_min(canvas.size), camera.view_max(canvas.size));
	batch.end();
	canvas.present(batch, drawable_size);

	glm::vec2 size(drawable_size);
	auto ui = layout(size, has_save);
	glm::mat4 screen = glm::ortho(0.0f, size.x, size.y, 0.0f);
	float mx, my;

	SDL_GetMouseState(&mx, &my);
	int window_w = int(drawable_size.x), window_h = int(drawable_size.y);

	SDL_GetWindowSize(Mode::window, &window_w, &window_h);
	glm::vec2 pointer = glm::vec2(mx, my) * size / glm::max(glm::vec2(window_w, window_h), glm::vec2(1.0f));

	batch.begin(screen);
	auto darkness = static_cast<uint8_t>(255.0f * std::clamp(GameConfig::TITLE_BACKDROP_DARKNESS, 0.0f, 1.0f));
	batch.fill_rect(Rect{0.0f, 0.0f, size.x, size.y}, glm::u8vec4(0, 0, 0, darkness));
	batch.draw(title, Rect{0.0f, 0.0f, float(title.size.x), float(title.size.y)}, ui.title);
	auto draw_button = [&](Rect rect)
	{
		// Crop the transparent margins so the click target matches the stone button.
		batch.draw(button, Rect{7.0f, 26.0f, 87.0f, 19.0f}, rect,
							 rect.contains(pointer) ? glm::u8vec4(255) : glm::u8vec4(215, 215, 215, 255));
	};

	draw_button(ui.new_game);

	if (has_save)
		draw_button(ui.resume);

	std::array<GLuint, 3> labels{};
	size_t used_labels = 0;
	auto center_text = [&](std::string const &label, Rect rect, float height)
	{
		auto const &pixels = text.draw(label, std::max(1, int(std::round(height))));
		glm::uvec2 size(text.width, text.height);
		if (size.x == 0 || size.y == 0)
			return;
		GLuint &texture = labels[used_labels++];
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, size.x, size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glBindTexture(GL_TEXTURE_2D, 0);
		glm::vec2 offset = glm::round(rect.min() + (glm::vec2(rect.w, rect.h) - glm::vec2(size)) * 0.5f);
		batch.draw_raw(texture, size, Rect{0.0f, float(size.y), float(size.x), -float(size.y)},
									 Rect{offset.x, offset.y, float(size.x), float(size.y)}, glm::u8vec4(255, 238, 204, 255));
	};

	center_text(confirm_new_game ? "Replace Save?" : "New Game", ui.new_game, 25.0f * ui.scale);
	if (has_save)
		center_text("Continue", ui.resume, 25.0f * ui.scale);

	if (!message.empty())
	{
		Rect last_button = has_save ? ui.resume : ui.new_game;
		center_text(message, Rect{0.0f, last_button.y + last_button.h, size.x, 38.0f * ui.scale}, 18.0f * ui.scale);
	}
	if (start_fade < START_FADE_HOLD + START_FADE_SECONDS)
	{
		float t = std::clamp((start_fade - START_FADE_HOLD) / START_FADE_SECONDS, 0.0f, 1.0f);
		float visible = t * t * (3.0f - 2.0f * t);
		// Compensate for linear color blending to keep the fade visually even.
		float alpha = 1.0f - std::pow(visible, 2.2f);
		batch.fill_rect(Rect{0.0f, 0.0f, size.x, size.y}, glm::u8vec4(0, 0, 0, uint8_t(std::round(255.0f * alpha))));
	}
	batch.end();
	glDeleteTextures(static_cast<GLsizei>(used_labels), labels.data());
}
