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
	float* thickness, float* radius);

static void drawTooltip(char* text, float tx, float ty, int font_size, int offset);
static void saveTooltip(char* text, float tx, float ty, int font_size, int offset, int draw);

static float getThickness(int lower_side, int n, float zoom);
static float getRadius(int lower_side, int n, float zoom);

void drawStructure(Data* data) {

	SetTraceLogLevel(LOG_NONE);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT); // msaa_4x renderiza todo con anti aliasing al parecer
	
	InitWindow(CANVAS_WIDTH, CANVAS_HEIGHT, "Analisis de Estructuras");
	MaximizeWindow();
	SetTargetFPS(60);

	// getting structure bounds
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
	
	// UpdateScale las actualiza ya ;v
	float thickness = 0.0f;
	float radius = 0.0f;

	updateScale(&sp, data, min_x, max_x, min_y, max_y, &thickness, &radius);

	if (debug.show_visual) {
		printf(FDEBUG "debug: " FRESET "empiric_thickness_factor:\t%f\n", thickness);
		printf(FDEBUG "debug: " FRESET "empiric_radius_factor:\t\t%f\n", radius);
	}

	Color color_hover_background = HexToColor(0xEEEEEE11);
	Color color_background = HexToColor(0x1F1F1FFF);
	Color color_base_bar = HexToColor(0xEDEDED40);
	Color color_node = HexToColor(0xEDEDEDFF);
	Color color_null_force = HexToColor(0xE4553FFF);
	Color color_bar_compressed = HexToColor(0x3FE4CBFF);
	Color color_bar_stressed = HexToColor(0xDB54F8FF);

	char text_buffer[64]; // legend
	int tooltip_font = 18;

	// text params
	int count_stressed_bars = 0;
	int count_compressed_bars = 0;
	int count_null_bars = 0;

	for (int i = 0; i < data->b; i++) {
		float force = data->bars[i].force;

		if (force > EPSILON) {
			count_stressed_bars++;
		} else if (-force > EPSILON) {
			count_compressed_bars++;
		} else {
			count_null_bars++;
		}
	}

	while (!WindowShouldClose()) {
		updateScale(&sp, data, min_x, max_x, min_y, max_y, &thickness, &radius);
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

		// Draw bars
		// ip : interpolation factor
		float stress_animation_speed = 3.0f;
		float compress_animation_speed = 3.0f;

		float stress_ip = 0.5 * sinf(GetTime() * stress_animation_speed) + 0.5;
		float compress_ip = 0.5 * sinf(GetTime() * compress_animation_speed + PI) + 0.5;

		for (int i = 0; i < data->b; i++) {
			Node origin = *(data->bars[i].origin);
			Node dest = *(data->bars[i].dest);
			float force = data->bars[i].force;

			Color color = color_null_force;

			if (force > EPSILON) {
				color = Interpolate(color_bar_stressed, color_base_bar, stress_ip);
			} else if (-force > EPSILON) {
				color = Interpolate(color_bar_compressed, color_base_bar, compress_ip);
			}

			origin.x = transformX(sp, origin.x);
			origin.y = transformY(sp, origin.y);

			dest.x = transformX(sp, dest.x);
			dest.y = transformY(sp, dest.y);

			DrawLineEx((Vector2){origin.x, origin.y}, (Vector2){dest.x, dest.y}, thickness, color);

			if (CheckCollisionPointLine(mouse, (Vector2){
				.x = origin.x,
				.y = origin.y
			}, (Vector2){
				.x = dest.x,
				.y = dest.y
			}, thickness)) {

				Vector2 barVector = (Vector2){
					.x = dest.x - origin.x,
					.y = dest.y - origin.y
				};

				Vector2 mouseVector = (Vector2) {
					.x = mouse.x - origin.x,
					.y = mouse.y - origin.y
				};

				float lambda = (barVector.x * mouseVector.x + barVector.y * mouseVector.y) / (barVector.x*barVector.x + barVector.y*barVector.y);
				Vector2 tooltipVector = (Vector2) {
					.x = barVector.x * lambda,
					.y = barVector.y * lambda
				};


				// printf("%f %f\n", origin.x + tooltipVector.x, origin.y + tooltipVector.y);
				snprintf(text_buffer, sizeof text_buffer, "%s%.3lf", (data->bars[i].force > EPSILON ? "+" : ""), data->bars[i].force);
				// if (data->bars[i].force <= EPSILON) printf("%.12lf\n", data->bars[i].force);
				saveTooltip(text_buffer, (origin.x + tooltipVector.x), (origin.y + tooltipVector.y), tooltip_font, thickness/2 + 8, 0);
				saved_tooltip = 1;
			}

		}

		// Draw nodes
		for (int i = 0; i < data->n; i++) {
			Node tnode = data->nodes[i];

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			DrawCircle(tx, ty, radius, color_node);
			if (CheckCollisionPointCircle(mouse, (Vector2){
				.x = tx,
				.y = ty
			}, radius)) {
				snprintf(text_buffer, sizeof text_buffer, "[%d]", i);
				saveTooltip(text_buffer, tx, ty, tooltip_font, radius + 8, 0);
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
			Vector2 v2 = {tx - radius, ty + radius * 4.0f/3};
			Vector2 v3 = {tx + radius, ty + radius * 4.0f/3};

			if (!tsupport.is_fixed) {
				DrawTriangle(v1, v2, v3, GRAY);
				Vector2 base_pos = {tx, ty + radius*2 - 4};

				// Rueditas, van en el soporte movil xd
				DrawCircle(base_pos.x, base_pos.y, radius/4, GRAY);
				DrawCircle(base_pos.x - radius*4/5, base_pos.y, radius/4, GRAY);
				DrawCircle(base_pos.x + radius*4/5, base_pos.y, radius/4, GRAY);
			} else {
				v1 = (Vector2){tx, ty};
				v2 = (Vector2){tx - radius, ty + radius * 6.0f/3};
				v3 = (Vector2){tx + radius, ty + radius * 6.0f/3};
				DrawTriangle(v1, v2, v3, GRAY);
			}
		}

		// Draw weights
		for (int i = 0; i < data->w; i++) {
			Weight tweight = data->weights[i];
			Node tnode = *(tweight.origin);

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			float head_h = radius * 8.0f/3;
			float shaft_h = radius * 5.0f;

			Vector2 v1 = {tx, ty - radius};
			Vector2 v2 = {tx + radius * 2.0f, v1.y - head_h};
			Vector2 v3 = {tx - radius * 2.0f, v1.y - head_h};

			Vector2 shaft_top = {tx, v1.y - head_h - shaft_h};
			Vector2 shaft_bot = {tx, v1.y - head_h * 0.8f};

			DrawLineEx(shaft_top, shaft_bot, thickness * 2.0f, RED);
			DrawTriangle(v1, v2, v3, RED);

			if (CheckCollisionPointLine(mouse, shaft_top, v1, thickness * 2.0f)) {
				snprintf(text_buffer, sizeof text_buffer, "-%.3lf", tweight.force);
				saveTooltip(text_buffer, tx, (shaft_top.y + v1.y)/2, tooltip_font, radius + 8, 0);
				saved_tooltip = 1;
			}
		}
		if (saved_tooltip) {
			saveTooltip("", 0.0f, 0.0f, 0, 0, 1);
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

static float transformX(ScaleParameters sp, float x) {
	return sp.screen_cx + (x - sp.origin_x) * sp.scale;
}

static float transformY(ScaleParameters sp, float y) {
	return sp.screen_cy - (y - sp.origin_y) * sp.scale;
}

static Color HexToColor(long long hex) {
	int chanells[4];

	for (int i = 0; i < 4; i++) {
		chanells[4 - 1 - i] = hex % 256;
		hex /= 256;
	}

	return (Color){chanells[0], chanells[1], chanells[2], chanells[3]};
}

static Color Interpolate(Color color_1, Color color_2, float ip) {
	Color c = (Color){
		color_1.r * ip + color_2.r * (1 - ip),
		color_1.g * ip + color_2.g * (1 - ip),
		color_1.b * ip + color_2.b * (1 - ip),
		color_1.a * ip + color_2.a * (1 - ip)};
	return c;
}

static void updateScale(ScaleParameters *sp, Data *data, float min_x, float max_x, float min_y, float max_y, float *thickness, float *radius) { // llamar solo dsps de crear la ventana
	int sw = GetScreenWidth();
	int sh = GetScreenHeight();
	int lower = (sh < sw) ? sh : sw;

	float t = getThickness(lower, data->n, sp->zoom);
	float r = getRadius(lower, data->n, sp->zoom);
	float r_base = getRadius(lower, data->n, 1.0f);
	*thickness = t;
	*radius = r;

	float ml = fmaxf(sw * 0.06f, r_base * 2.5f);
	float mr = fmaxf(sw * 0.06f, r_base * 2.5f);
	float mb = fmaxf(sh * 0.06f, r_base * 3.0f);
	float mt = fmaxf(sh * 0.08f, (data->w > 0) ? r_base * 9.5f : r_base * 2.5f);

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

static void drawTooltip(char* text, float tx, float ty, int font_size, int offset) {
	int textSize = MeasureText(text, font_size);
	int textMargin = font_size/2;
	
	// Draw Tooltip Frame
	Rectangle rectangle = {
		.height = (font_size)*2 + 2,
		.width = textMargin + (textSize) + textMargin + 2,
		.x = tx - (textMargin + (textSize) + textMargin)/2 - 1,
		.y = ty - (offset + (font_size*2)) - 1
	};

	Vector2 v1 = {
		.x = tx,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2) + 5
	};

	Vector2 v2 = {
		.x = tx + 4,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2)
	};

	Vector2 v3 = {
		.x = tx - 4,
		.y = ty - ((offset + (font_size*2)) - (font_size)*2)
	};

	DrawRectangleRounded(rectangle, 0.3f, 8, WHITE);
	DrawTriangle(v1,v2,v3, WHITE);

	// Draw Tooltip Background
	rectangle.height -= 2;
	rectangle.width -= 2;
	rectangle.x += 1;
	rectangle.y += 1;

	v1.y--;
	v2.x--;
	v3.x++;

	DrawRectangleRounded(rectangle, 0.3f, 8, DARKGRAY);
	DrawTriangle(v1,v2,v3, DARKGRAY);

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
	} else {
		drawTooltip(t, x, y, f, off);
	}
		
}

static float getThickness(int lower_side, int n, float zoom) {
	float thickness = (float) lower_side / (n * 5.0f);

	// empiric bounds
	thickness = (thickness > 10.0f) ? 10.0f : thickness;
	thickness = (thickness < 3.0f) ? 3.0f : thickness;
	thickness *= zoom;
	if (thickness < 1.5f) thickness = 1.5f;
	return thickness;
}

static float getRadius(int lower_side, int n, float zoom) {
	float radius = (float) lower_side / (n * 2.5f);

	// empiric bounds
	radius = (radius > 20.0f) ? 20.0f : radius;
	radius = (radius < 4.0f) ? 4.0f : radius;

	radius *= zoom;
	if (radius < 2.0f) radius = 2.0f;
	return radius;
}
