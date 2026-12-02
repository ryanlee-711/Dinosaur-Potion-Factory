#include "Snow.hpp"

#include "../main/Rect.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Snow {

float amount(glm::vec2 position) {
	if (position.x < LEFT) return 0.0f;
	return std::clamp((BOTTOM - position.y) / FADE, 0.0f, 1.0f);
}

// cheap repeatable "random" number in [0, 1)
static float hash01(uint32_t a, uint32_t b, uint32_t salt) {
	uint32_t h = a * 0x8DA6B343u ^ b * 0xD8163841u ^ salt * 0xCB1AB31Fu;
	h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
	return float(h & 0xFFFFFF) / float(0x1000000);
}

void draw_snow(Sprites &batch, glm::vec2 view_min, glm::vec2 view_max, float time) {
	// nothing to do if the view doesn't touch the peaks
	if (view_max.x < LEFT || view_min.y > BOTTOM) return;

	// Two layers: small slow far flakes, and bigger faster near ones.
	struct Layer { float cell; int flakes; float fall; float drift; float size; uint8_t alpha; };
	Layer const layers[] = {
		{ 64.0f, 5, 22.0f, 6.0f, 1.0f, 170 },
		{ 96.0f, 5, 40.0f, 12.0f, 2.0f, 235 },
	};

	for (uint32_t l = 0; l < 2; ++l) {
		Layer const &layer = layers[l];
		int cx0 = int(std::floor(view_min.x / layer.cell)) - 1, cx1 = int(std::floor(view_max.x / layer.cell)) + 1;
		int cy0 = int(std::floor(view_min.y / layer.cell)) - 1, cy1 = int(std::floor(view_max.y / layer.cell)) + 1;
		for (int cy = cy0; cy <= cy1; ++cy) {
			for (int cx = cx0; cx <= cx1; ++cx) {
				for (int i = 0; i < layer.flakes; ++i) {
					uint32_t id = uint32_t(i) + 16u * l;
					float speed = layer.fall * (0.75f + 0.5f * hash01(uint32_t(cx), uint32_t(cy), id * 7u + 1u));
					float phase = hash01(uint32_t(cx), uint32_t(cy), id * 7u + 2u) * 6.2831853f;
					float fx = hash01(uint32_t(cx), uint32_t(cy), id * 7u + 3u) * layer.cell;
					float fy = hash01(uint32_t(cx), uint32_t(cy), id * 7u + 4u) * layer.cell + time * speed;
					fx += std::sin(time * 1.3f + phase) * layer.drift - time * layer.drift * 0.5f; // sway + a light wind
					fx = std::fmod(fx, layer.cell); if (fx < 0.0f) fx += layer.cell;
					fy = std::fmod(fy, layer.cell); if (fy < 0.0f) fy += layer.cell;
					glm::vec2 p(float(cx) * layer.cell + fx, float(cy) * layer.cell + fy);
					if (p.x < view_min.x - 2.0f || p.x > view_max.x || p.y < view_min.y - 2.0f || p.y > view_max.y) continue;
					float a = amount(p);
					if (a <= 0.0f) continue;
					glm::vec2 at = glm::round(p);
					// a blue-grey shadow pixel under each flake, so it still shows against white snow
					batch.fill_rect(Rect{at.x + 1.0f, at.y + 1.0f, layer.size, layer.size},
						glm::u8vec4(120, 140, 170, uint8_t(float(layer.alpha) * a * 0.55f)));
					batch.fill_rect(Rect{at.x, at.y, layer.size, layer.size},
						glm::u8vec4(255, 255, 255, uint8_t(float(layer.alpha) * a)));
				}
			}
		}
	}
}

void draw_dim(Sprites &batch, glm::vec2 view_min, glm::vec2 view_max, float strength) {
	if (strength <= 0.0f) return;
	glm::vec2 size = view_max - view_min;
	batch.fill_rect(Rect{view_min.x - 1.0f, view_min.y - 1.0f, size.x + 2.0f, size.y + 2.0f},
		glm::u8vec4(16, 24, 52, uint8_t(std::clamp(strength, 0.0f, 1.0f) * 95.0f)));
}

} // namespace Snow