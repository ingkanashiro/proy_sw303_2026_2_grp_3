#include <math.h>
#include <raylib.h>
#include <stdio.h>

#include "../include/types.h"

#define CANVAS_WIDTH 1600
#define CANVAS_HEIGHT 900
#define CANVAS_MARGIN 80.0f

typedef struct {
	float min_x;
	float min_y;
	float origin_x;
	float origin_y;
	float reduction_factor;
	int base_size;
} ScaleParameters;

float transformX(ScaleParameters sp, float x);
float transformY(ScaleParameters sp, float y);
Color HexToColor(long long hex);
Color Interpolate(Color color_1, Color color_2, float ip);

void drawStructure(Data* data) {
	SetTraceLogLevel(LOG_NONE);

	// getting origin and scale variables
	ScaleParameters sp;

	float min_x = data->nodes[0].x;
	float min_y = data->nodes[0].y;

	float max_x = data->nodes[0].x;
	float max_y = data->nodes[0].y;

	for (int i = 0; i < data->n; i++) {
		Node tnode = data->nodes[i];

		if (tnode.x < min_x) {
			min_x = tnode.x;
		}

		if (tnode.y < min_y) {
			min_y = tnode.y;
		}

		if (tnode.x > max_x) {
			max_x = tnode.x;
		}

		if (tnode.y > max_y) {
			max_y = tnode.y;
		}
	}

	sp.min_x = min_x;
	sp.min_y = min_y;

	sp.origin_x = (max_x + min_x) / 2.0f;
	sp.origin_y = (max_y + min_y) / 2.0f;

	float reduction_x = -1.0f;
	float reduction_y = -1.0f;

	if (max_x - min_x != 0) {
		reduction_x = 1.0f / (max_x - min_x);
	}

	if (max_y - min_y != 0) {
		reduction_y = 1.0f / (max_y - min_y);
	}

	int use_x = (max_x - min_y) * reduction_x * (CANVAS_WIDTH - 2 * CANVAS_MARGIN) < (CANVAS_HEIGHT - 2 * CANVAS_MARGIN);
	
	sp.base_size = (use_x) ? CANVAS_WIDTH : CANVAS_HEIGHT;
	sp.base_size -= 2 * CANVAS_MARGIN;
	sp.reduction_factor = (use_x) ? reduction_x : reduction_y;

	// drawing params
	int lower_side = (CANVAS_HEIGHT < CANVAS_WIDTH) ? CANVAS_HEIGHT : CANVAS_WIDTH;

	float empiric_thightness = (lower_side - 2 * CANVAS_MARGIN) / (data->n * 5.0f);
	float empiric_redius = (lower_side - 2 * CANVAS_MARGIN) / (data->n * 2.5f);

	empiric_thightness = (empiric_thightness > 10.0f) ? 10.0f : empiric_thightness;
	empiric_thightness = (empiric_thightness < 3.0f) ? 3.0f : empiric_thightness;

	empiric_redius = (empiric_redius > 20.0f) ? 20.0f : empiric_redius;
	empiric_redius = (empiric_redius < 4.0f) ? 4.0f : empiric_redius;

	if (debug.show_visual) {
		printf(FDEBUG "debug: " FRESET "empiric_thigtness_factor:  %f\n", empiric_thightness);
		printf(FDEBUG "debug: " FRESET "empiric_radius_factor:  %f\n", empiric_redius);
	}

	Color color_hover_background = HexToColor(0xEEEEEE11);
	Color color_background = HexToColor(0x1F1F1FFF);
	Color color_base_bar = HexToColor(0xEDEDED40);
	Color color_node = HexToColor(0xEDEDEDFF);
	Color color_null_force = HexToColor(0xE4553FFF);
	Color color_bar_compressed = HexToColor(0x3FE4CBFF);
	Color color_bar_stressed = HexToColor(0xDB54F8FF);

	float stress_animation_speed = 0.8f;
	float compress_animation_speed = 0.8f;

	char text_buffer[64];

	// text params
	int count_stressed_bars = 0;
	int count_compressed_bars = 0;
	int count_null_bars = 0;

	for (int i = 0; i < data->b; i++) {
		float force = data->bars[i].force;

		if (force > 1e-6) {
			count_stressed_bars++;
		} else if (-force > 1e-6) {
			count_compressed_bars++;
		} else {
			count_null_bars++;
		}
	}

	InitWindow(CANVAS_WIDTH, CANVAS_HEIGHT, "Test Raylib");
	SetTargetFPS(60);

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(color_background);

		// ip : interpolation factor
		float stress_ip = sinf(GetTime() * stress_animation_speed);
		if (stress_ip < 0) {
			stress_ip *= -1;
		}

		float compress_ip = cosf(GetTime() * compress_animation_speed);
		if (compress_ip < 0) {
			compress_ip *= -1;
		}

		// Draw bars
		for (int i = 0; i < data->b; i++) {
			Node origin = *(data->bars[i].origin);
			Node dest = *(data->bars[i].dest);
			float force = data->bars[i].force;

			Color color = color_null_force;

			if (force > 1e-6) {
				color = Interpolate(color_bar_stressed, color_base_bar, stress_ip);
			} else if (-force > 1e-6) {
				color = Interpolate(color_bar_compressed, color_base_bar, compress_ip);
			}

			origin.x = transformX(sp, origin.x);
			origin.y = transformY(sp, origin.y);

			dest.x = transformX(sp, dest.x);
			dest.y = transformY(sp, dest.y);

			DrawLineEx((Vector2){origin.x, origin.y}, (Vector2){dest.x, dest.y}, empiric_thightness, color);
		}

		// Draw nodes
		for (int i = 0; i < data->n; i++) {
			Node tnode = data->nodes[i];

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			DrawCircle(tx, ty, empiric_redius, color_node);
		}

		// Draw supports
		for (int i = 0; i < data->s; i++) {
			Support tsupport = data->supports[i];
			Node tnode = *(tsupport.target);

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			Vector2 v1 = {tx, ty};
			Vector2 v2 = {tx - 15.0f, ty + 20.0f};
			Vector2 v3 = {tx + 15.0f, ty + 20.0f};

			DrawTriangle(v1, v2, v3, WHITE);

			Vector2 base_pos = {tx, ty + 30.0f};

			if (tsupport.is_fixed) {
				DrawCircle(base_pos.x, base_pos.y, 4.0f, WHITE);
				DrawCircle(base_pos.x - 12.0f, base_pos.y, 4.0f, WHITE);
				DrawCircle(base_pos.x + 12.0f, base_pos.y, 4.0f, WHITE);
			}
		}

		// Draw color legend
		DrawRectangle(5.0f, 5.0f, 230.0f, 110.0f, color_hover_background);

		snprintf(text_buffer, sizeof text_buffer, "[X] %s: %d", "Tracción", count_stressed_bars);
		DrawText(text_buffer, 20.0f, 10.0f, 20.0f, color_bar_stressed);

		snprintf(text_buffer, sizeof text_buffer, "[X] %s: %d", "Sin fuerzas", count_null_bars);
		DrawText(text_buffer, 20.0f, 30.0f, 20.0f, color_null_force);

		snprintf(text_buffer, sizeof text_buffer, "[X] %s: %d", "Compresión", count_compressed_bars);
		DrawText(text_buffer, 20.0f, 50.0f, 20.0f, color_bar_compressed);

		snprintf(text_buffer, sizeof text_buffer, "N° %s: %d", "Nodos", data->n);
		DrawText(text_buffer, 20.0f, 70.0f, 20.0f, WHITE);

		snprintf(text_buffer, sizeof text_buffer, "N° %s: %d", "Barras", data->b);
		DrawText(text_buffer, 20.0f, 90.0f, 20.0f, WHITE);

		EndDrawing();
	}

	CloseWindow();
}

float transformX(ScaleParameters sp, float x) {
	float tx = (CANVAS_WIDTH / 2) + (x - sp.origin_x) * sp.reduction_factor * sp.base_size;
	return tx;
}

float transformY(ScaleParameters sp, float y) {
	float ty = (CANVAS_HEIGHT / 2) - (y - sp.origin_y) * sp.reduction_factor * sp.base_size;
	return ty;
}

Color HexToColor(long long hex) {
	int chanels[4];

	for (int i = 0; i < 4; i++) {
		chanels[4 - 1 - i] = hex % 256;
		hex /= 256;
	}

	return (Color){chanels[0], chanels[1], chanels[2], chanels[3]};
}

Color Interpolate(Color color_1, Color color_2, float ip) {
	Color c = (Color){
		color_1.r * ip + color_2.r * (1 - ip),
		color_1.g * ip + color_2.g * (1 - ip),
		color_1.b * ip + color_2.b * (1 - ip),
		color_1.a * ip + color_2.a * (1 - ip)};

	return c;
}