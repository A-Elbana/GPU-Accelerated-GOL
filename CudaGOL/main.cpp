#include "utils.h"
#include "GOL.h"
#include "sysinfo.h"
#include "ui.h"
#include <cmath>
#include <string>


int main()
{
	constexpr float cellSize = 3;
	constexpr float frameRate = 20;
	constexpr float raylibFrameRate = 120;


	InitWindow(ui::SCREEN_WIDTH, ui::SCREEN_HEIGHT, "Conway's Game Of Life");
	SetTargetFPS(raylibFrameRate);

	const SystemInfo systemInfo = QuerySystemInfo();

	GOL Game(GRIDSIZE, cellSize);
	Game.setLivingCells(LoadPairsFromCSV("save.csv"));

	bool onHomePage = true;
	State state = PAUSED;
	double timer = 0;
	bool showSaveNotification = false;
	float saveNotificationTimer = 0.0f;
	constexpr float saveNotificationDuration = 2.0f;

	// Camera: the grid starts just below the top bar
	constexpr float minZoom = 0.2f;
	constexpr float maxZoom = 5.0f;

	Camera2D camera = { 0 };
	camera.target = { 0.0f, 0.0f };
	camera.offset = { 8.0f, ui::TOP_BAR_HEIGHT + 8.0f };
	camera.rotation = 0.0f;
	camera.zoom = 1.0f;

	PerformancePanel performance(systemInfo.hasGpu);

	while (!WindowShouldClose()) // ESC or X
	{
		if (onHomePage)
		{
			BeginDrawing();
			ClearBackground(ui::BACKGROUND);
			const bool startClicked = DrawHomePage(systemInfo, GRIDSIZE);
			const bool enterPressed = IsKeyPressed(KEY_ENTER);
			EndDrawing();
			if (startClicked || enterPressed) onHomePage = false;
			continue;
		}

		// INPUT
		const Vector2 mouse = GetMousePosition();
		const bool overUi = mouse.y < ui::TOP_BAR_HEIGHT || performance.contains(mouse);

		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
			if (CheckCollisionPointRec(mouse, performance.buttonBounds())) {
				performance.toggle();
			}
			else if (!overUi && state == PAUSED) {
				Vector2 worldPos = GetScreenToWorld2D(mouse, camera);
				int x = static_cast<int>(std::floor(worldPos.x / cellSize));
				int y = static_cast<int>(std::floor(worldPos.y / cellSize));
				Game.toggleCell(y, x);
			}
		}
		if (IsKeyPressed(KEY_P))
		{
			performance.toggle();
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
			performance.reset();
		}

		// UPDATE
		timer += GetFrameTime();
		if (state == RUNNING && timer >= 1/frameRate)
		{
			timer = 0;
			// Without a GPU the CPU step updates the grid itself
			const cpu_metrics cpuMetrics = Game.advanceGeneration(!systemInfo.hasGpu);
			const gpu_metrics gpuMetrics = systemInfo.hasGpu ? Game.advanceGenerationCUDA() : gpu_metrics{};
			performance.add(cpuMetrics, gpuMetrics);
		}
		performance.update(GetFrameTime());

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
		if (wheel != 0 && !overUi) {
			// Zoom towards the cursor: keep the point under it where it is
			camera.target = GetScreenToWorld2D(mouse, camera);
			camera.offset = mouse;
			camera.zoom += wheel * 0.1f;
			if (camera.zoom < minZoom) camera.zoom = minZoom;
			if (camera.zoom > maxZoom) camera.zoom = maxZoom;
		}


		// Draw
		BeginDrawing();
		ClearBackground(BLACK);

		BeginMode2D(camera);
		//Game.drawGrid();
		Game.drawGridGPU();
		DrawGridLines(cellSize, GRIDSIZE, GRIDSIZE, Color{ 30, 30, 30, 255 });
		EndMode2D();


		Vector2 mouseWorld = GetScreenToWorld2D(mouse, camera);
		int hoverX = static_cast<int>(std::floor(mouseWorld.x / cellSize));
		int hoverY = static_cast<int>(std::floor(mouseWorld.y / cellSize));
		DrawTopBar(Game.getGeneration(), state == RUNNING, hoverX, hoverY);
		performance.draw();

		if (showSaveNotification)
		{
			DrawFadedText(saveNotificationTimer / saveNotificationDuration);
		}
		EndDrawing();
	}

	CloseWindow();

	return 0;
}
