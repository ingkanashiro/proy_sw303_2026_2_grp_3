#include <stdio.h>

#include "types.h"
#include "raylib.h"

#define MY_BLACK CLITERAL(Color){30, 30, 30, 255}  
#define MY_WHITE CLITERAL(Color){238, 232, 255, 255}  
#define MY_RED CLITERAL(Color){190, 93, 234, 255}  
#define MY_CYAN CLITERAL(Color){71, 235, 221, 255}

#define CANVAS_WIDTH 800
#define CANVAS_HEIGHT 450
#define CANVAS_MARGIN 80.0f

float transform_x(float redufact, float x);
float transform_y(float redufact, float y);
float getReducFact(Data* data);

void drawStructure(Data* data) {

	float reduction_factor = getReducFact(data);

	// set transformation

	InitWindow(CANVAS_WIDTH, CANVAS_HEIGHT, "Test Raylib");
	SetTargetFPS(60);

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(MY_BLACK);

        // Draw color legend
        DrawText("[X] Compresión", 20.0f, 10.0f, 20.0f, MY_RED);
        DrawText("[X] Tracción", 20.0f, 30.0f, 20.0f, MY_CYAN );

        // need scale vars for text positions and text sizes

        // Draw bars
        for(int i = 0; i < data->b; i++) {
            Node origin = *(data->bars[i].origin);
            Node dest = *(data->bars[i].dest);
            double force = data->bars[i].force;

            Color color = MY_BLACK;

            double force_abs = (force > 0) ? force : -force;
        
            if (force_abs < 1e-6) {
                color = MY_BLACK;
            }  else if ( force > 0) {
                color = MY_RED;
            } else {
                color = MY_CYAN;
            }

            origin.x = transform_x(reduction_factor, origin.x);
            origin.y = transform_y(reduction_factor, origin.y);

            dest.x = transform_x(reduction_factor, dest.x);
            dest.y = transform_y(reduction_factor, dest.y);

            DrawLineEx((Vector2){origin.x, origin.y}, (Vector2){dest.x, dest.y}, 5, color);
            // need a scale var for thickness
        }
        
		// Draw nodes
		for (int i = 0; i < data->n; i++) {
			Node tnode = data->nodes[i];
			DrawCircle(transform_x(reduction_factor, tnode.x), transform_y(reduction_factor, tnode.y), 10.0f, MY_WHITE);
            // need a scale var for radius
        }

		EndDrawing();
	}

	CloseWindow();
}


float transform_x(float redufact, float x) {
	float tx = (x * redufact) * (CANVAS_WIDTH - 2 * CANVAS_MARGIN) + CANVAS_MARGIN;
	return tx;
}

float transform_y(float redufact, float y) {
	float ty = CANVAS_HEIGHT;
	ty -= (y * redufact) * (CANVAS_WIDTH - 2 * CANVAS_MARGIN) + CANVAS_MARGIN;
	return ty;
}

float getReducFact(Data* data) {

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

	float reduction_x = 1 / (max_x - min_x);
	float reduction_y = 1 / (max_y - min_y);

    return (reduction_x < reduction_y) ? reduction_x : reduction_y;
}