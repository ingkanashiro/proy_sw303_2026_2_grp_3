#include <math.h>
#include <raylib.h>
#include <stdio.h>

#include "../include/types.h"

#define CANVAS_WIDTH 1280
#define CANVAS_HEIGHT 720

typedef struct {
	float screen_cx;
	float screen_cy;
	float origin_x;
	float origin_y;
	float scale;
	float zoom;
	float pan_x;
	float pan_y;
} ScaleParameters;

static float transformX(ScaleParameters sp, float x);
static float transformY(ScaleParameters sp, float y);
static Color HexToColor(long long hex);
static Color Interpolate(Color color_1, Color color_2, float ip);
static void updateScale(ScaleParameters* sp, Data* data, float min_x,
	float max_x, float min_y, float max_y,
	float* emp_thick, float* emp_rad);

static void drawTooltip(char* text, float tx, float ty, int font_size, int offset) {
	int textSize = MeasureText(text, font_size);
	int textMargin = font_size/2;
	DrawRectangleRounded((Rectangle){
		.height = (font_size)*2 + 2,
		.width = textMargin + (textSize) + textMargin + 2,
		.x = tx - (textMargin + (textSize) + textMargin)/2 - 1,
		.y = ty - (offset + (font_size*2)) - 1
	}, 0.3f, 8, WHITE);
	DrawTriangle((Vector2){
		.x = tx,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2) + 5
	},(Vector2){
		.x = tx + 4,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2)
	},(Vector2){
		.x = tx - 4,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2)
	}, WHITE);

	DrawRectangleRounded((Rectangle){
		.height = (font_size)*2,
		.width = textMargin + (textSize) + textMargin,
		.x = tx - (textMargin + (textSize) + textMargin)/2,
		.y = ty - (offset + (font_size*2))
	}, 0.3f, 8, DARKGRAY);
	DrawTriangle((Vector2){
		.x = tx,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2) + 4
	},(Vector2){
		.x = tx + 3,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2)
	},(Vector2){
		.x = tx - 3,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2)
	}, DARKGRAY);

	DrawText(text, tx - ((textMargin + textSize + textMargin)/2) + font_size/2, ty - ((offset + 2 + (font_size*2)) - font_size*3.0f/4), font_size, WHITE);
}

static void saveTooltip(char* text, float tx, float ty, int font_size, int offset, int draw) {
	static char* t;
	static float x;
	static float y;
	static int f;
	static int off;
	if (!draw) {
		t = text;
		x = tx;
		y = ty;
		f = font_size;
		off = offset;
	} else
		drawTooltip(t, x, y, f, off);
}

void drawStructure(Data* data) {
	SetTraceLogLevel(LOG_NONE);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT); // msaa_4x renderiza todo con anti aliasing al parecer
	
	InitWindow(CANVAS_WIDTH, CANVAS_HEIGHT, "Analisis de Estructuras");
	MaximizeWindow();
	SetTargetFPS(60);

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

	sp.origin_x = (max_x + min_x) / 2.0f;
	sp.origin_y = (max_y + min_y) / 2.0f;
	sp.zoom = 1.0f;
	sp.pan_x = 0.0f;
	sp.pan_y = 0.0f;

	int canvas_margin = (GetScreenHeight() + GetScreenWidth())/(2*8);

	// drawing params
	int lower_side = (GetScreenHeight() < GetScreenWidth()) ? GetScreenHeight() : GetScreenWidth();

	float empiric_thickness = (lower_side - 2 * canvas_margin) / (data->n * 5.0f);
	float empiric_radius = (lower_side - 2 * canvas_margin) / (data->n * 2.5f);

	empiric_thickness = (empiric_thickness > 10.0f) ? 10.0f : empiric_thickness;
	empiric_thickness = (empiric_thickness < 3.0f) ? 3.0f : empiric_thickness;

	empiric_radius = (empiric_radius > 20.0f) ? 20.0f : empiric_radius;
	empiric_radius = (empiric_radius < 4.0f) ? 4.0f : empiric_radius;

	updateScale(&sp, data, min_x, max_x, min_y, max_y, &empiric_thickness, &empiric_radius);

	if (debug.show_visual) {
		printf(FDEBUG "debug: " FRESET "empiric_thickness_factor:\t%f\n", empiric_thickness);
		printf(FDEBUG "debug: " FRESET "empiric_radius_factor:\t\t%f\n", empiric_radius);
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
	int tooltip_font = 18;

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


	while (!WindowShouldClose()) {
		updateScale(&sp, data, min_x, max_x, min_y, max_y, &empiric_thickness, &empiric_radius);
		BeginDrawing();
		ClearBackground(color_background);
		
		Vector2 mouse = GetMousePosition();
		int saved_tooltip = 0;

		if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
			Vector2 d = GetMouseDelta(); // como q no puedo usar ∆ como nombre de variable
			sp.pan_x += d.x;
			sp.pan_y += d.y;
		}

		float wheel = GetMouseWheelMove();
		if (wheel != 0.0f) {
			Vector2 m = GetMousePosition();
			float base_cx = sp.screen_cx - sp.pan_x;
			float base_cy = sp.screen_cy - sp.pan_y;
			float old_zoom = sp.zoom;

			sp.zoom *= (wheel > 0.0f) ? 1.12f : (1.0f / 1.12f);
			if (sp.zoom < 0.2f) sp.zoom = 0.2f;
			if (sp.zoom > 25.0f) sp.zoom = 25.0f;

			sp.pan_x = (m.x - base_cx) - (m.x - base_cx - sp.pan_x) * sp.zoom / old_zoom;
			sp.pan_y = (m.y - base_cy) - (m.y - base_cy - sp.pan_y) * sp.zoom / old_zoom;
			
		}
		
		if (IsKeyPressed(KEY_R)) {
			sp.zoom = 1.0f;
			sp.pan_x = 0.0f;
			sp.pan_y = 0.0f;
		}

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

			DrawLineEx((Vector2){origin.x, origin.y}, (Vector2){dest.x, dest.y}, empiric_thickness, color);

			if (CheckCollisionPointLine(mouse, (Vector2){
				.x = origin.x,
				.y = origin.y
			}, (Vector2){
				.x = dest.x,
				.y = dest.y
			}, empiric_thickness)) {
				snprintf(text_buffer, sizeof text_buffer, "%s%.3lf", (data->bars[i].force > 0 ? "+" : ""), data->bars[i].force);
				saveTooltip(text_buffer, (origin.x + dest.x)/2, (origin.y + dest.y)/2, tooltip_font, empiric_thickness/2 + 8, 0);
				saved_tooltip = 1;
			}

		}

		// Draw nodes
		for (int i = 0; i < data->n; i++) {
			Node tnode = data->nodes[i];

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			DrawCircle(tx, ty, empiric_radius, color_node);
			if (CheckCollisionPointCircle(mouse, (Vector2){
				.x = tx,
				.y = ty
			}, empiric_radius)) {
				snprintf(text_buffer, sizeof text_buffer, "[%d]", i);
				saveTooltip(text_buffer, tx, ty, tooltip_font, empiric_radius + 8, 0);
				saved_tooltip = 1;
			}
		}

		// Draw supports
		for (int i = 0; i < data->s; i++) {
			Support tsupport = data->supports[i];
			Node tnode = *(tsupport.target);

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			Vector2 v1 = {tx, ty};
			Vector2 v2 = {tx - empiric_radius, ty + empiric_radius * 4.0f/3};
			Vector2 v3 = {tx + empiric_radius, ty + empiric_radius * 4.0f/3};

			if (tsupport.is_fixed) {
				DrawTriangle(v1, v2, v3, GRAY);
				Vector2 base_pos = {tx, ty + empiric_radius*2 - 4};
				DrawCircle(base_pos.x, base_pos.y, empiric_radius/4, GRAY);
				DrawCircle(base_pos.x - empiric_radius*4/5, base_pos.y, empiric_radius/4, GRAY);
				DrawCircle(base_pos.x + empiric_radius*4/5, base_pos.y, empiric_radius/4, GRAY);
			} else {
				v1 = (Vector2){tx, ty};
				v2 = (Vector2){tx - empiric_radius, ty + empiric_radius * 6.0f/3};
				v3 = (Vector2){tx + empiric_radius, ty + empiric_radius * 6.0f/3};
				DrawTriangle(v1, v2, v3, GRAY);

			}
		}

		// draw weights
		for (int i = 0; i < data->w; i++) {
			Weight tweight = data->weights[i];
			Node tnode = *(tweight.origin);

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			float head_h = empiric_radius * 8.0f/3;
			float shaft_h = empiric_radius * 5.0f;

			Vector2 v1 = {tx, ty - empiric_radius};
			Vector2 v2 = {tx + empiric_radius * 2.0f, v1.y - head_h};
			Vector2 v3 = {tx - empiric_radius * 2.0f, v1.y - head_h};

			Vector2 shaft_top = {tx, v1.y - head_h - shaft_h};
			Vector2 shaft_bot = {tx, v1.y - head_h * 0.8f};

			DrawLineEx(shaft_top, shaft_bot, empiric_thickness * 2.0f, RED);
			DrawTriangle(v1, v2, v3, RED);

			if (CheckCollisionPointLine(mouse, shaft_top, v1, empiric_thickness * 2.0f)) {
				snprintf(text_buffer, sizeof text_buffer, "-%.3lf", tweight.force);
				saveTooltip(text_buffer, tx, (shaft_top.y + v1.y)/2, tooltip_font, empiric_radius + 8, 0);
				saved_tooltip = 1;
			}
		}
		if (saved_tooltip)
		saveTooltip("", 0.0f, 0.0f, 0, 0, 1);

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

static float transformX(ScaleParameters sp, float x) {
	return sp.screen_cx + (x - sp.origin_x) * sp.scale;
}

static float transformY(ScaleParameters sp, float y) {
	return sp.screen_cy - (y - sp.origin_y) * sp.scale;
}

static Color HexToColor(long long hex) {
	int chanels[4];

	for (int i = 0; i < 4; i++) {
		chanels[4 - 1 - i] = hex % 256;
		hex /= 256;
	}

	return (Color){chanels[0], chanels[1], chanels[2], chanels[3]};
}

static Color Interpolate(Color color_1, Color color_2, float ip) {
	Color c = (Color){
		color_1.r * ip + color_2.r * (1 - ip),
		color_1.g * ip + color_2.g * (1 - ip),
		color_1.b * ip + color_2.b * (1 - ip),
		color_1.a * ip + color_2.a * (1 - ip)};
	return c;
}

static void updateScale(ScaleParameters *sp, Data *data, float min_x, float max_x, float min_y, float max_y, float *emp_thick, float *emp_rad) { // llamar solo dsps de crear la ventana
	int sw = GetScreenWidth();
	int sh = GetScreenHeight();
	int lower = (sh < sw) ? sh : sw;

	float t = (lower * 0.84f) / (data->n * 5.0f);
	float r = (lower * 0.84f) / (data->n * 2.5f);
	if (t > 10.0f) t = 10.0f;
	if (t < 3.0f) t = 3.0f;
	if (r > 20.0f) r = 20.0f;
	if (r < 4.0f) r = 4.0f;
	*emp_thick = t;
	*emp_rad = r;

	float ml = fmaxf(sw * 0.06f, r * 2.5f);
	float mr = fmaxf(sw * 0.06f, r * 2.5f);
	float mb = fmaxf(sh * 0.06f, r * 3.0f);
	float mt = fmaxf(sh * 0.08f, (data->w > 0) ? r * 9.5f : r * 2.5f);

	if (mt + mb > sh * 0.65f) {
		float k = (sh * 0.65f) / (mt + mb);
		mt *= k;
		mb *= k;
	}

	float avail_w = fmaxf(1.0f, sw - ml - mr);
	float avail_h = fmaxf(1.0f, sh - mt - mb);

	float base_cx = ml + avail_w * 0.5f;
	float base_cy = mt + avail_h * 0.5f;

	float span_x = max_x - min_x;
	float span_y = max_y - min_y;
	float base_scale = 1.0f;

	if (span_x >= 1e-5 || span_y >= 1e-5) {
		float sx = (span_x > 1e-5) ? (avail_w / span_x) : 1e9;
		float sy = (span_y > 1e-5) ? (avail_h / span_y) : 1e9;
		base_scale = fminf(sx, sy);
	}
	sp->origin_x = (max_x + min_x) * 0.5f;
	sp->origin_y = (max_y + min_y) * 0.5f;
	sp->screen_cx = base_cx + sp->pan_x;
	sp->screen_cy = base_cy + sp->pan_y;
	sp->scale = base_scale * sp->zoom;
}