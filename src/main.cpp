#include <iostream>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <vector>
#include <raylib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

#include "globals.h"
#include "gamestate.h"
#include "ingame.h"
#include "mainmenu.h"
#include "leaderboard.h"

#define DEBUG_MENU 0

Camera2D camera = { Vector2{0, 0}, Vector2{0, 0}, 0.0f, 1.0f };

Texture2D tiles;
Image icon;
Font Unifont;
Sound tones[7];

GameState* CurrentState = nullptr;
GameStates StateID = GameStates::Null;
GameStates NextState = GameStates::Null;

uint32_t score = 0;
char username[17] = "Username";

void LoadAssets(void);
void UnloadAssets(void);

void CurlInit(void);
void CurlCleanup(void);
void ReadURL(void);
// Implementation of these functions lies in network.cpp
// Didn't feel like exposing them because it just wasn't necessary

#ifdef PLATFORM_DESKTOP_SDL
#include "SDL_main.h"
#endif

// Scale the game to fit the window, and center it
void UpdateCamera(void)
{
#ifdef __EMSCRIPTEN__
	// Match the canvas resolution to the size it's shown at on the page
	double width, height;
	emscripten_get_element_css_size("#canvas", &width, &height);
	const double dpi = emscripten_get_device_pixel_ratio();
	const int pixelWidth = std::lround(width * dpi);
	const int pixelHeight = std::lround(height * dpi);
	if (pixelWidth > 0 && pixelHeight > 0 && (pixelWidth != GetScreenWidth() || pixelHeight != GetScreenHeight()))
		SetWindowSize(pixelWidth, pixelHeight);
#endif

	if (GetScreenWidth() == 0 || GetScreenHeight() == 0) return; // Minimized

	camera.zoom = std::min((float)GetScreenWidth()/screenWidth, (float)GetScreenHeight()/screenHeight);
	camera.offset.x = std::floor((GetScreenWidth() - screenWidth*camera.zoom)/2);
	camera.offset.y = std::floor((GetScreenHeight() - screenHeight*camera.zoom)/2);

	// Make GetMousePosition return coordinates in the game's resolution
	SetMouseOffset(-camera.offset.x, -camera.offset.y);
	SetMouseScale(1.0f/camera.zoom, 1.0f/camera.zoom);
}

void MainLoop(void)
{
	UpdateCamera();

	if(DEBUG_MENU && IsKeyDown(KEY_TAB)) {
		switch (GetKeyPressed())
		{
		case KEY_ONE:
			SetNextState(GameStates::MainMenu);
			break;
		case KEY_TWO:
			SetNextState(GameStates::InGame);
			break;
		case KEY_THREE:
			SetNextState(GameStates::ResultsScreen);
			break;
		case KEY_FOUR:
			SetNextState(GameStates::Leaderboard);
			break;
		default:
			break;
		}
	}

	CurrentState->logic();


	BeginDrawing();

		ClearBackground(DARKGRAY);
		BeginMode2D(camera);
		CurrentState->render();
#ifdef GEKKO
		DrawCircleV(GetMousePosition(), 5.0f, RED);
#endif
		EndMode2D();

	EndDrawing();

	ChangeState();
}

int main(int argc, char** argv)
{
#ifndef __EMSCRIPTEN__ // UpdateCamera handles resizing on web, raylib doing it makes the mouse position wrong
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
#endif
	SetConfigFlags(FLAG_VSYNC_HINT);
	InitWindow(screenWidth, screenHeight, "Geometry Slash");
#ifndef GEKKO
	InitAudioDevice();
#endif
	SetWindowState(FLAG_WINDOW_ALWAYS_RUN); 	
	SetWindowMinSize(screenWidth, screenHeight);
	LoadAssets();

	UpdateCamera();
	CurrentState = new MainMenu();

#ifdef __EMSCRIPTEN__
	emscripten_set_main_loop(MainLoop, 0, 1);
#else
	while (!WindowShouldClose())
	{
		MainLoop();
	}
#endif

	UnloadAssets();
	CloseWindow();

	return 0;
}

#ifndef GEKKO
// Generate a short triangle wave, faded at both ends so it doesn't click
Sound GenerateTone(float frequency)
{
	constexpr int sampleRate = 44100;
	constexpr int sampleCount = sampleRate * 0.12f;
	constexpr float fadeIn = sampleRate * 0.003f;
	constexpr float fadeOut = sampleRate * 0.06f;

	std::vector<int16_t> samples(sampleCount);
	for (int i = 0; i < sampleCount; ++i)
	{
		const float triangle = std::asin(std::sin(2.0f*PI*frequency*i/sampleRate)) / (PI/2.0f);
		const float volume = std::min({1.0f, i/fadeIn, (sampleCount - 1 - i)/fadeOut});
		samples[i] = triangle * volume * 0.8f * INT16_MAX;
	}

	Wave wave;
	wave.frameCount = sampleCount;
	wave.sampleRate = sampleRate;
	wave.sampleSize = 16;
	wave.channels = 1;
	wave.data = samples.data();
	return LoadSoundFromWave(wave); // Copies the samples
}
#endif

void LoadAssets(void)
{
	icon = LoadImage("assets/Icon.png");
	SetWindowIcon(icon);

	tiles = LoadTexture("assets/Tiles.png");
	SetTextureFilter(tiles, TEXTURE_FILTER_POINT);

	Unifont = LoadFont("assets/Unifont.ttf");

#ifndef GEKKO
	tones[0] = GenerateTone(130.81f); // C3
	tones[1] = GenerateTone(146.83f); // D3
	tones[2] = GenerateTone(164.81f); // E3
	tones[3] = GenerateTone(174.61f); // F3
	tones[4] = GenerateTone(196.00f); // G3
	tones[5] = GenerateTone(220.00f); // A3
	tones[6] = GenerateTone(246.94f); // B3
#endif

#ifdef SUPPORT_LEADERBOARD
	CurlInit();
	ReadURL();
#endif
}

void UnloadAssets(void)
{
	UnloadImage(icon);
	UnloadTexture(tiles);
	UnloadFont(Unifont);

#ifndef GEKKO
	CloseAudioDevice();
#endif

#ifdef SUPPORT_LEADERBOARD
	CurlCleanup();
#endif
}
