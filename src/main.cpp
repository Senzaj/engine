#include "raylib.h"

int main()
{
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);

	InitWindow(800, 600, "engine");

	Vector2 ballPosition = {
		-100, -100};
	Color ballColor = DARKBLUE;

	while (!WindowShouldClose())
	{
		if (IsKeyPressed(KEY_H))
		{
			if (IsCursorHidden())
				ShowCursor();
			else
				HideCursor();
		}

		ballPosition = GetMousePosition();

		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			ballColor = MAROON;
		else if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE))
			ballColor = LIME;
		else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
			ballColor = DARKBLUE;
		else if (IsMouseButtonPressed(MOUSE_BUTTON_SIDE))
			ballColor = PURPLE;
		else if (IsMouseButtonPressed(MOUSE_BUTTON_EXTRA))
			ballColor = YELLOW;
		else if (IsMouseButtonPressed(MOUSE_BUTTON_FORWARD))
			ballColor = ORANGE;
		else if (IsMouseButtonPressed(MOUSE_BUTTON_BACK))
			ballColor = BEIGE;

		BeginDrawing();

		ClearBackground(BLACK);

		DrawCircleV(ballPosition, 40, ballColor);

		DrawText("Raylib", 8, 8, 20, WHITE);

		EndDrawing();
	}

	CloseWindow();
	return 0;
}