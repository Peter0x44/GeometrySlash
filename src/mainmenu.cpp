#include <raylib.h>
#include "mainmenu.h"

void MainMenu::logic(void) 
{	
	//Determine size and position of Title Text
	TitleFontSize = screenHeight/10;
	TitleDims = MeasureTextEx(Unifont, "Geometry Slash " VERSION_NUMBER, TitleFontSize, 0);
	TitlePos.x = screenWidth/2 - TitleDims.x/2;
	TitlePos.y = screenHeight/5 - TitleDims.y/2;

	StartButton->logic();

	if (StartButton->clicked())
	{
		SetNextState(GameStates::InGame);
	}

	if (GetTime() > Timer)
	{
		// Add new shape to queue every spawnTime seconds. spawnTime is chosen so there is a gap of SpriteSize pixels between each one.
		scroller scroll;
		q.push_back(scroll);
		Timer += spawnTime;
	}

	if (!q.empty())
	{
		if (q.front().dest.x > GetScreenToWorld2D(Vector2{(float)GetScreenWidth(), 0}, camera).x)
		{
			q.pop_front();
			// Delete from queue if the front shape goes offscreen
		}
	}

	int y = screenHeight/3;

	for (scroller& scroller: q)
	{
		scroller.dest.x += scrollSpeed * GetFrameTime() * 60;
		// Move every shape by scrollSpeed pixels
		scroller.dest.y = y;
		// Set Y position of all of them, so it the positions stay correct when the window is resized
	}
}

void MainMenu::render(void)
{
	DrawTextEx(Unifont, "Geometry Slash " VERSION_NUMBER, TitlePos, TitleFontSize, 0, RED);

	StartButton->draw();

	// Draw all shapes in scrolling line
	for (const scroller& bruh: q)
	{
		DrawTexturePro(tiles, bruh.source, bruh.dest, Vector2{0,0}, 0.0f, WHITE);
	}
} 

MainMenu::MainMenu(void)
{
	StartButton = new Button (
		[](void)
		{
			Rectangle tmp;
			tmp.width = (screenWidth/6)*4;
			tmp.height = (screenHeight/4);
			tmp.x = screenWidth/2 - tmp.width/2;
			tmp.y = (screenHeight/3)*2 - tmp.height/2;
			return tmp;
		},
		[](void)
		{
			return screenHeight/10.0f;
		},
		"Start"
	);
}

MainMenu::~MainMenu(void)
{
	delete StartButton;
}
