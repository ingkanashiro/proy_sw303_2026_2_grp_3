#include <raylib.h>
#include <stdio.h>

#include "../include/types.h"

#define MY_BLACK CLITERAL(Color){30, 30, 30, 255}
#define MY_BLACK_ALPHA CLITERAL(Color){30, 30, 30, 255}
#define MY_WHITE CLITERAL(Color){238, 232, 255, 255}
#define MY_RED CLITERAL(Color){234, 98, 114, 255}
#define MY_ORANGE CLITERAL(Color){229, 140, 98, 255}
#define MY_GREEN CLITERAL(Color){163, 234, 91, 255}

#define CANVAS_WIDTH 800
#define CANVAS_HEIGHT 450
#define CANVAS_MARGIN 40.0f

typedef struct {
	float min_x;
	float min_y;
	float mid_x;
	float mid_y;
	float reduction_factor;
	int base_size;
} ScaleParameters;

float transformX(ScaleParameters sp, float x);
float transformY(ScaleParameters sp, float y);

void drawStructure(Data* data) {
	SetTraceLogLevel(LOG_NONE);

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

	// worklflow for div by zero

	sp.min_x = min_x;
	sp.min_y = min_y;

	sp.mid_x = (max_x - min_x) / 2;
	sp.mid_y = (max_y - min_y) / 2;

	float reduction_x = 1 / (max_x - min_x);
	float reduction_y = 1 / (max_y - min_y);

	sp.base_size = (reduction_x < reduction_y) ? CANVAS_WIDTH : CANVAS_HEIGHT;
	sp.base_size -= 2 * CANVAS_MARGIN;
	sp.reduction_factor = (reduction_x < reduction_y) ? reduction_x : reduction_y;

	// set transformation

	InitWindow(CANVAS_WIDTH, CANVAS_HEIGHT, "Test Raylib");
	SetTargetFPS(60);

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

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(MY_BLACK);


		// Draw bars
		for (int i = 0; i < data->b; i++) {
			Node origin = *(data->bars[i].origin);
			Node dest = *(data->bars[i].dest);
			double force = data->bars[i].force;

			Color color = MY_BLACK;

			double force_abs = (force > 0) ? force : -force;

			if (force_abs < 1e-6) {
				color = MY_ORANGE;
			} else if (force > 0) {
				color = MY_RED;
			} else {
				color = MY_GREEN;
			}

			origin.x = transformX(sp, origin.x);
			origin.y = transformY(sp, origin.y);

			dest.x = transformX(sp, dest.x);
			dest.y = transformY(sp, dest.y);

			DrawLineEx((Vector2){origin.x, origin.y}, (Vector2){dest.x, dest.y}, empiric_thightness, color);
			// need a scale var for thickness
		}

		// Draw nodes
		for (int i = 0; i < data->n; i++) {
			Node tnode = data->nodes[i];

			float tx = transformX(sp, tnode.x);
			float ty = transformY(sp, tnode.y);

			DrawCircle(tx, ty, empiric_redius, MY_WHITE);

			// need a scale var for radius
		}

		// Draw color legend
		DrawRectangle(5.0f, 5.0f, 180.0f, 70.0f, MY_BLACK_ALPHA);

		DrawText("[X] Tracción", 20.0f, 10.0f, 20.0f, MY_RED);
		DrawText("[X] Sin fuerzas", 20.0f, 30.0f, 20.0f, MY_ORANGE);
		DrawText("[X] Compresión", 20.0f, 50.0f, 20.0f, MY_GREEN);

		// need scale vars for text positions and text sizes

		EndDrawing();
	}

	CloseWindow();
}

float transformX(ScaleParameters sp, float x) {
	float tx = (x - sp.mid_x) * sp.reduction_factor;
	tx *= (sp.base_size - 2 * CANVAS_MARGIN);
	tx = CANVAS_WIDTH / 2 - tx;
	return tx;
}

float transformY(ScaleParameters sp, float y) {
	float ty = (y - sp.mid_y) * sp.reduction_factor;
	ty *= (sp.base_size - 2 * CANVAS_MARGIN);
	ty = CANVAS_HEIGHT / 2 - ty;
	return ty;
}
