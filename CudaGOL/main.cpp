#include "utils.h"
#include "GOL.h"
#include <string>


int main()
{
	constexpr int screenWidth = 600;
	constexpr int screenHeight = 600;
	constexpr int gridSize = GRIDSIZE;
	constexpr float cellSize = 3;
	constexpr float frameRate = 10;
	constexpr float raylibFrameRate = 120;
	constexpr bool isGPUgen = false;


	InitWindow(screenWidth, screenHeight, "Conway's Game Of Life");
	SetTargetFPS(raylibFrameRate);

	GOL Game(gridSize, cellSize);
	Game.setLivingCells(LoadPairsFromCSV("save.csv"));

	State state = PAUSED;
	double timer = 0;
	bool showSaveNotification = false;
	float saveNotificationTimer = 0.0f;
	constexpr float saveNotificationDuration = 2.0f;
	
	// Camera
	constexpr float minZoom = 0.2f;
	constexpr float maxZoom = 5.0f;

	Camera2D camera = { 0 };
	camera.target = { screenWidth / 2.0f, screenHeight / 2.0f };
	camera.offset = { screenWidth / 2.0f, screenHeight / 2.0f };
	camera.rotation = 0.0f;
	camera.zoom = 1.0f;


	double generationUpdateTime = 0, generationUpdateTimeCUDA = 0;
	while (!WindowShouldClose()) // ESC or X
	{
		// INPUT
		if (IsMouseButtonPressed(0) && state == PAUSED) {
			Vector2 worldPos = GetScreenToWorld2D(GetMousePosition(), camera);
			int x = worldPos.x / cellSize;
			int y = worldPos.y / cellSize;
			Game.toggleCell(y, x);
		}
		if (IsKeyPressed(KEY_SPACE)) {
			if (state == RUNNING)
			{
				state = PAUSED;
			}
			else if (state == PAUSED) {
				state = RUNNING;
			}
		}
		if (IsKeyPressed(KEY_S) && state == PAUSED)
		{
			SavePairsToCSV(Game.getLivingCells(), "save.csv");
			showSaveNotification = true;
			saveNotificationTimer = saveNotificationDuration;
		}

		if (IsKeyPressed(KEY_R) && state == PAUSED)
		{
			Game.resetGrid();
		}

		// UPDATE
		timer += GetFrameTime();
		if (state == RUNNING && timer >= 1/frameRate)
		{
			timer = 0;
			//generationUpdateTime = Game.advanceGeneration(false);
			generationUpdateTimeCUDA = Game.advanceGenerationCUDA();
		}

		if (showSaveNotification)
		{
			saveNotificationTimer -= GetFrameTime();
			if (saveNotificationTimer <= 0.0f) showSaveNotification = false;
			
		}
		
		if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
			Vector2 delta = GetMouseDelta();
			camera.target.x -= delta.x / camera.zoom;
			camera.target.y -= delta.y / camera.zoom;
		}
		float wheel = GetMouseWheelMove();
		if (wheel != 0) {
			float prevZoom = camera.zoom;
			camera.zoom += wheel * 0.1f;
			if (camera.zoom < minZoom) camera.zoom = minZoom;
			if (camera.zoom > maxZoom) camera.zoom = maxZoom;
			Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), camera);
			camera.target.x = mouse.x - (GetMousePosition().x - screenWidth / 2.0f) / camera.zoom;
			camera.target.y = mouse.y - (GetMousePosition().y - screenHeight / 2.0f) / camera.zoom;
		}


		// Draw
		BeginDrawing();
		ClearBackground(BLACK);

		BeginMode2D(camera);
		//Game.drawGrid();
		Game.drawGridGPU();
		DrawGridLines(cellSize, GRIDSIZE, GRIDSIZE, Color{ 30, 30, 30, 255 });
		EndMode2D();


	
		Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
		int hoverX = static_cast<int>(mouseWorld.x / cellSize);
		int hoverY = static_cast<int>(mouseWorld.y / cellSize);
		std::string hoverText = "(" + std::to_string(hoverX) + ", " + std::to_string(hoverY) + ")";
		int textWidth = MeasureText(hoverText.c_str(), 16);
		std::string generationUpdateTimeText = std::to_string((int)(generationUpdateTime)) + " us";
		std::string generationUpdateCUDATimeText = std::to_string((int)(generationUpdateTimeCUDA)) + " us";
		DrawText(hoverText.c_str(), screenWidth - textWidth - 10, 10, 16, DARKGRAY);
		DrawText(generationUpdateTimeText.c_str(), screenWidth - 60, 30, 16, BLUE);
		DrawText(generationUpdateCUDATimeText.c_str(), screenWidth - 60, 45, 16, GREEN);


		DrawText("Conway's Game Of Life", 10, 10, 20, DARKGRAY);
		string generationText = "Generation: " + to_string(Game.getGeneration());
		DrawText(generationText.c_str(), 10, 30, 16, DARKGRAY);
		DrawText(state == PAUSED ? "PAUSED" : "RUNNING", 10, 50, 16, DARKGRAY);
		if (state == PAUSED)
		{
			DrawText("S to save.", 10, 70, 16, DARKGRAY);
			DrawText("R to reset.", 10, 90, 16, DARKGRAY);
		}
		if (showSaveNotification)
		{
			DrawFadedText(saveNotificationTimer / saveNotificationDuration);
		}
		EndDrawing();
	}

	CloseWindow();

	return 0;
}