#include "raylib.h"
#include "resource_dir.h"

const int ScreenWidth = 800;
const int ScreenHeight = 800;

bool ExitWindow;
int AppState;
bool IsPlayingGame;
int GameState;
int CurrPlayer;

int StateGrid[11][11];
Vector2 MousePosition;
Music music;
int isPausing;

Texture2D MenuBgTex;
Texture2D GameBgTex;
Texture2D PieceOTex;
Texture2D PieceXTex;
Texture2D BtnNormalTex;
Texture2D BtnHoverTex;
Texture2D BtnPressedTex;
Texture2D BtnDisabledTex;
Font GameFont;

void DrawGameText(const char *text, float x, float y, float fontSize,
                  Color color) {
  if (GameFont.texture.id != 0)
    DrawTextEx(GameFont, text, (Vector2){x, y}, fontSize, 1.0f, color);
  else
    DrawText(text, (int)x, (int)y, (int)fontSize, color);
}

void DrawGameTextCentered(const char *text, float cx, float cy, float maxWidth,
                          float fontSize, Color color) {
  Font font = (GameFont.texture.id != 0) ? GameFont : GetFontDefault();
  float spacing = (GameFont.texture.id != 0) ? 1.0f : (fontSize / 10.0f);
  Vector2 size = MeasureTextEx(font, text, fontSize, spacing);
  if (maxWidth > 0.0f && size.x > maxWidth) {
    fontSize *= maxWidth / size.x;
    size = MeasureTextEx(font, text, fontSize, spacing);
  }
  DrawTextEx(font, text, (Vector2){cx - size.x * 0.5f, cy - size.y * 0.5f},
             fontSize, spacing, color);
}

void DrawBorderBoard();
bool CheckCursorOnRect(float, float, float, float);
void ButtonProcessing(const char *, int, int, int, int, int, int);
bool CheckCursorOnGrid(int, int);
void DisplayGridContent(int, int);
void DisplayBoardContent();
void DisplayBoardGame();
void DisplayCurrentPlayer();
void DisplayOWins();
void DisplayXWins();
void DisplayDraw();
void ResetBoard();
void ShowMainMenu();
void PlayingGame();
void LoadGame();
void ShowSettings();
void ShowCredit();
void ChoosingMode();

void DrawBorderBoard() {
  for (int i = 0; i <= 10; ++i)
    DrawLine(100, 100 + 60 * i, 700, 100 + 60 * i, BLACK);
  for (int i = 0; i <= 10; ++i)
    DrawLine(100 + 60 * i, 100, 100 + 60 * i, 700, BLACK);
}

bool CheckCursorOnRect(float X1, float Y1, float X2, float Y2) {
  return X1 <= MousePosition.x && MousePosition.x < X2 &&
         Y1 <= MousePosition.y && MousePosition.y < Y2;
}

void ButtonProcessing(const char *text, int X1, int Y1, int X2, int Y2, int Xt,
                      int Yt) {
  bool isHovered =
      CheckCursorOnRect((float)X1, (float)Y1, (float)X2, (float)Y2) &&
      !IsPlayingGame;
  bool isPressed = isHovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

  Texture2D btnTex = BtnNormalTex;
  if (IsPlayingGame)
    btnTex = BtnDisabledTex;
  else if (isPressed)
    btnTex = BtnPressedTex;
  else if (isHovered)
    btnTex = BtnHoverTex;

  if (btnTex.id != 0) {
    NPatchInfo patch = {(Rectangle){0, 0, (float)btnTex.width,
                                    (float)btnTex.height},
                        16, 12, 16, 12, NPATCH_NINE_PATCH};
    Rectangle dest = {(float)X1, (float)Y1, (float)(X2 - X1), (float)(Y2 - Y1)};
    DrawTextureNPatch(btnTex, patch, dest, (Vector2){0, 0}, 0.0f, WHITE);
    int textOffsetY = isPressed ? 1 : 0;
    Color textColor = IsPlayingGame ? DARKGRAY : BLACK;
    float fontSize = (float)((Y2 - Y1) * 3 / 5);
    if (GameFont.texture.id != 0) {
      DrawGameTextCentered(text, (X1 + X2) * 0.5f,
                           (Y1 + Y2) * 0.5f + textOffsetY,
                           (float)(X2 - X1 - 18), fontSize, textColor);
    } else {
      DrawText(text, X1 + Xt, Y1 + Yt + textOffsetY, (int)fontSize, textColor);
    }
    return;
  }

  DrawRectangleLines(X1, Y1, X2 - X1, Y2 - Y1, BLACK);
  DrawText(text, X1 + Xt, Y1 + Yt, (Y2 - Y1) * 3 / 5, BLACK);

  if (IsPlayingGame) {
    DrawRectangle(X1, Y1, X2 - X1, Y2 - Y1, LIGHTGRAY);
    DrawRectangleLines(X1, Y1, X2 - X1, Y2 - Y1, BLACK);
    DrawText(text, X1 + Xt, Y1 + Yt, (Y2 - Y1) * 3 / 5, BLACK);
  }

  if (isHovered) {
    DrawRectangle(X1, Y1, X2 - X1, Y2 - Y1, GOLD);
    DrawRectangleLines(X1, Y1, X2 - X1, Y2 - Y1, BLACK);
    DrawText(text, X1 + Xt, Y1 + Yt, (Y2 - Y1) * 3 / 5, BLACK);

    if (isPressed) {
      DrawRectangle(X1, Y1, X2 - X1, Y2 - Y1, ORANGE);
      DrawRectangleLines(X1, Y1, X2 - X1, Y2 - Y1, BLACK);
      DrawText(text, X1 + Xt, Y1 + Yt, (Y2 - Y1) * 3 / 5, BLACK);
    }
  }
}

bool CheckCursorOnGrid(int i, int j) {
  return CheckCursorOnRect(40.0f + 60.0f * i, 40.0f + 60.0f * j,
                           100.0f + 60.0f * i, 100.0f + 60.0f * j);
}

void DisplayGridContent(int i, int j) {
  if (StateGrid[i][j]) {
    if (StateGrid[i][j] == 1) {
      if (PieceOTex.id != 0)
        DrawTexture(PieceOTex, 40 + 60 * i, 40 + 60 * j, WHITE);
      else
        DrawText("O", 52 + 60 * i, 46 + 60 * j, 60, RED);
    } else {
      if (PieceXTex.id != 0)
        DrawTexture(PieceXTex, 40 + 60 * i, 40 + 60 * j, WHITE);
      else
        DrawText("X", 52 + 60 * i, 46 + 60 * j, 60, BLUE);
    }
  }
}

void DisplayBoardContent() {
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j)
      DisplayGridContent(i, j);
  }

  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      if (CheckCursorOnGrid(i, j) && IsPlayingGame) {
        DrawRectangle(40 + 60 * i, 40 + 60 * j, 60, 60, LIGHTGRAY);
        DisplayGridContent(i, j);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !StateGrid[i][j]) {
          StateGrid[i][j] = CurrPlayer;
          CurrPlayer ^= 3;
          DisplayGridContent(i, j);

          bool ok;
          int CntUsedGrid = 0;

          for (int i = 1; i <= 10; ++i) {
            for (int j = 1; j <= 6; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i][j + k] != 1)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 1;
                return;
              }
            }
          }

          for (int i = 1; i <= 6; ++i) {
            for (int j = 1; j <= 10; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i + k][j] != 1)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 1;
                return;
              }
            }
          }

          for (int i = 1; i <= 6; ++i) {
            for (int j = 1; j <= 6; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i + k][j + k] != 1)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 1;
                return;
              }
            }
          }

          for (int i = 1; i <= 6; ++i) {
            for (int j = 5; j <= 10; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i + k][j - k] != 1)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 1;
                return;
              }
            }
          }

          for (int i = 1; i <= 10; ++i) {
            for (int j = 1; j <= 6; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i][j + k] != 2)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 2;
                return;
              }
            }
          }

          for (int i = 1; i <= 6; ++i) {
            for (int j = 1; j <= 10; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i + k][j] != 2)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 2;
                return;
              }
            }
          }

          for (int i = 1; i <= 6; ++i) {
            for (int j = 1; j <= 6; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i + k][j + k] != 2)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 2;
                return;
              }
            }
          }

          for (int i = 1; i <= 6; ++i) {
            for (int j = 5; j <= 10; ++j) {
              ok = true;
              for (int k = 0; k <= 4; ++k) {
                if (StateGrid[i + k][j - k] != 2)
                  ok = false;
              }

              if (ok) {
                IsPlayingGame = false;
                GameState = 2;
                return;
              }
            }
          }

          for (int ii = 1; ii <= 10; ++ii) {
            for (int jj = 1; jj <= 10; ++jj) {
              CntUsedGrid += (StateGrid[ii][jj] != 0);
            }
          }

          if (CntUsedGrid == 100) {
            IsPlayingGame = false;
            GameState = 3;
            return;
          }
        }
      }
    }
  }
}

void DisplayBoardGame() {
  DrawBorderBoard();
  DisplayBoardContent();
}

void DisplayCurrentPlayer() {
  if (GameFont.texture.id != 0) {
    const char *label = "Current player:";
    float fontSize = 46.0f;
    float spacing = 1.0f;
    Vector2 textSize = MeasureTextEx(GameFont, label, fontSize, spacing);
    float iconSize = 60.0f;
    float gap = 12.0f;
    float totalW = textSize.x + gap + iconSize;
    float startX = (ScreenWidth - totalW) * 0.5f;
    float centerY = 755.0f;
    DrawTextEx(GameFont, label,
               (Vector2){startX, centerY - textSize.y * 0.5f}, fontSize,
               spacing, BLACK);
    int iconX = (int)(startX + textSize.x + gap);
    int iconY = (int)(centerY - iconSize * 0.5f);
    if (CurrPlayer == 1) {
      if (PieceOTex.id != 0)
        DrawTexture(PieceOTex, iconX, iconY, WHITE);
      else
        DrawGameTextCentered("O", iconX + iconSize * 0.5f, centerY, 0.0f,
                             fontSize, RED);
    } else {
      if (PieceXTex.id != 0)
        DrawTexture(PieceXTex, iconX, iconY, WHITE);
      else
        DrawGameTextCentered("X", iconX + iconSize * 0.5f, centerY, 0.0f,
                             fontSize, BLUE);
    }
    return;
  }

  DrawText("Current player: ", 100, 732, 52, BLACK);
  if (CurrPlayer == 1) {
    if (PieceOTex.id != 0)
      DrawTexture(PieceOTex, 570, 728, WHITE);
    else
      DrawText("O", 570, 732, 52, RED);
  } else {
    if (PieceXTex.id != 0)
      DrawTexture(PieceXTex, 570, 728, WHITE);
    else
      DrawText("X", 570, 732, 52, BLUE);
  }
}

void DisplayOWins() {
  if (GameFont.texture.id != 0)
    DrawGameTextCentered("The 'O' wins!", ScreenWidth * 0.5f, 755.0f, 700.0f,
                         48.0f, RED);
  else
    DrawText("The 'O' wins!", 100, 732, 52, RED);
}

void DisplayXWins() {
  if (GameFont.texture.id != 0)
    DrawGameTextCentered("The 'X' wins!", ScreenWidth * 0.5f, 755.0f, 700.0f,
                         48.0f, BLUE);
  else
    DrawText("The 'X' wins!", 100, 732, 52, BLUE);
}

void DisplayDraw() {
  if (GameFont.texture.id != 0)
    DrawGameTextCentered("Draw!", ScreenWidth * 0.5f, 755.0f, 700.0f, 48.0f,
                         BLACK);
  else
    DrawText("Draw!", 100, 732, 52, BLACK);
}

void ResetBoard() {
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j)
      StateGrid[i][j] = 0;
  }
}

void ShowMainMenu() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessing("New Game", 300, 400, 500, 450, 30, 10);
  if (CheckCursorOnRect(300.0f, 400.0f, 500.0f, 450.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 6;
  }

  ButtonProcessing("Load Game", 300, 470, 500, 520, 25, 10);
  if (CheckCursorOnRect(300.0f, 470.0f, 500.0f, 520.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 3;
  }

  ButtonProcessing("Settings", 300, 540, 500, 590, 40, 10);
  if (CheckCursorOnRect(300.0f, 540.0f, 500.0f, 590.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 4;
  }

  ButtonProcessing("Credit", 300, 610, 500, 660, 55, 10);
  if (CheckCursorOnRect(300.0f, 610.0f, 500.0f, 660.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 5;
  }

  ButtonProcessing("Exit", 300, 680, 500, 730, 75, 10);
  if (CheckCursorOnRect(300.0f, 680.0f, 500.0f, 730.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    ExitWindow = true;
}

void PlayingGame() {
  if (GameBgTex.id != 0)
    DrawTexture(GameBgTex, 0, 0, WHITE);

  ButtonProcessing("Main menu", 0, 0, 170, 50, 10, 10);
  if (CheckCursorOnRect(0.0f, 0.0f, 170.0f, 50.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 1;
  }

  ButtonProcessing("Restart", 170, 0, 310, 50, 10, 10);
  if (CheckCursorOnRect(170.0f, 0.0f, 310.0f, 50.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    ResetBoard();
    IsPlayingGame = true;
    GameState = 0;
    CurrPlayer = 1;
  }

  DisplayBoardGame();

  if (IsPlayingGame)
    DisplayCurrentPlayer();
  else {
    if (GameState == 1)
      DisplayOWins();
    else if (GameState == 2)
      DisplayXWins();
    else if (GameState == 3)
      DisplayDraw();
  }
}

void LoadGame() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessing("Main menu", 0, 750, 170, 800, 10, 10);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 1;
  }
}

void ShowSettings() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessing("Main menu", 0, 750, 170, 800, 10, 10);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 1;
  }

  DrawRectangle(200, 400, 150, 50, Fade(WHITE, 0.9f));
  DrawRectangleLines(200, 400, 150, 50, BLACK);
  if (GameFont.texture.id != 0)
    DrawGameTextCentered("Audio", 275.0f, 425.0f, 130.0f, 30.0f, BLACK);
  else
    DrawText("Audio", 240, 410, 30, BLACK);

  if (isPausing) {
    ButtonProcessing("OFF", 450, 400, 550, 450, 20, 10);
    if (CheckCursorOnRect(450.0f, 400.0f, 550.0f, 450.0f) && !IsPlayingGame &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      isPausing ^= 1;
      ResumeMusicStream(music);
    }
  } else {
    ButtonProcessing("ON", 450, 400, 550, 450, 30, 10);
    if (CheckCursorOnRect(450.0f, 400.0f, 550.0f, 450.0f) && !IsPlayingGame &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      isPausing ^= 1;
      PauseMusicStream(music);
    }
  }
}

void ShowCredit() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessing("Main menu", 0, 750, 170, 800, 10, 10);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 1;
  }
}

void ChoosingMode() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessing("Main menu", 0, 750, 170, 800, 10, 10);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 1;
  }

  DrawRectangleRounded((Rectangle){30.0f, 8.0f, 740.0f, 232.0f}, 0.08f, 8,
                       Fade(WHITE, 0.92f));
  DrawRectangleRoundedLinesEx((Rectangle){30.0f, 8.0f, 740.0f, 232.0f}, 0.08f,
                              8, 2.0f, GOLD);

  DrawGameText("PvP: Player vs Player", 50, 16, 30, BLACK);
  DrawGameText("PvE: Player vs Computer", 50, 62, 30, BLACK);
  DrawGameText("The first player will always be 'O'", 50, 108, 30, BLACK);
  DrawGameText("If you choose PvE, the computer will always", 50, 154, 30,
               BLACK);
  DrawGameText("play 'X'", 50, 192, 30, BLACK);

  ButtonProcessing("PvP", 50, 300, 350, 500, 40, 40);
  if (CheckCursorOnRect(50.0f, 300.0f, 350.0f, 500.0f) && !IsPlayingGame &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    AppState = 2;
    ResetBoard();
    IsPlayingGame = true;
    GameState = 0;
    CurrPlayer = 1;
  }

  ButtonProcessing("PvE", 450, 300, 750, 500, 40, 40);
}

int main() {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(ScreenWidth, ScreenHeight, "Caro Game");

  int mon = GetCurrentMonitor();
  int monW = GetMonitorWidth(mon);
  int monH = GetMonitorHeight(mon);
  int maxFit = (monW - 80 < monH - 90) ? (monW - 80) : (monH - 90);
  if (maxFit < ScreenWidth && maxFit >= 400) {
    SetWindowSize(maxFit, maxFit);
    int posX = (monW - maxFit) / 2;
    int posY = (monH - maxFit - 40) / 2;
    if (posY < 10)
      posY = 10;
    SetWindowPosition(posX, posY);
  }

  RenderTexture2D target = LoadRenderTexture(ScreenWidth, ScreenHeight);
  SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

  SearchAndSetResourceDir("resources");
  InitAudioDevice();
  music = LoadMusicStream("ueotan - Mario Paint.mp3");
  PlayMusicStream(music);

  MenuBgTex = LoadTexture("menu_bg.png");
  GameBgTex = LoadTexture("game_bg.png");
  PieceOTex = LoadTexture("piece_o.png");
  PieceXTex = LoadTexture("piece_x.png");
  BtnNormalTex = LoadTexture("btn_normal.png");
  BtnHoverTex = LoadTexture("btn_hover.png");
  BtnPressedTex = LoadTexture("btn_pressed.png");
  BtnDisabledTex = LoadTexture("btn_disabled.png");
  GameFont = LoadFontEx("game_font.ttf", 64, 0, 0);
  if (GameFont.texture.id != 0)
    SetTextureFilter(GameFont.texture, TEXTURE_FILTER_BILINEAR);

  SetTargetFPS(30);

  ExitWindow = false;
  IsPlayingGame = false;
  GameState = 0;
  CurrPlayer = 1;
  AppState = 1;
  isPausing = 0;

  ResetBoard();

  while (!ExitWindow) {
    if (WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE))
      ExitWindow = true;

    UpdateMusicStream(music);

    float scaleX = (float)GetScreenWidth() / ScreenWidth;
    float scaleY = (float)GetScreenHeight() / ScreenHeight;
    float scale = (scaleX < scaleY) ? scaleX : scaleY;
    float drawW = ScreenWidth * scale;
    float drawH = ScreenHeight * scale;
    float offsetX = (GetScreenWidth() - drawW) * 0.5f;
    float offsetY = (GetScreenHeight() - drawH) * 0.5f;

    Vector2 rawMouse = GetMousePosition();
    MousePosition.x = (rawMouse.x - offsetX) / scale;
    MousePosition.y = (rawMouse.y - offsetY) / scale;

    BeginTextureMode(target);

    ClearBackground(WHITE);

    switch (AppState) {
    case 1:
      ShowMainMenu();
      break;
    case 2:
      PlayingGame();
      break;
    case 3:
      LoadGame();
      break;
    case 4:
      ShowSettings();
      break;
    case 5:
      ShowCredit();
      break;
    case 6:
      ChoosingMode();
      break;
    }

    EndTextureMode();

    BeginDrawing();

    ClearBackground(BLACK);
    Rectangle srcRect = {0.0f, 0.0f, (float)ScreenWidth, -(float)ScreenHeight};
    Rectangle dstRect = {offsetX, offsetY, drawW, drawH};
    DrawTexturePro(target.texture, srcRect, dstRect, (Vector2){0.0f, 0.0f},
                   0.0f, WHITE);

    EndDrawing();
  }

  UnloadRenderTexture(target);

  UnloadTexture(MenuBgTex);
  UnloadTexture(GameBgTex);
  UnloadTexture(PieceOTex);
  UnloadTexture(PieceXTex);
  UnloadTexture(BtnNormalTex);
  UnloadTexture(BtnHoverTex);
  UnloadTexture(BtnPressedTex);
  UnloadTexture(BtnDisabledTex);
  if (GameFont.texture.id != 0)
    UnloadFont(GameFont);

  UnloadMusicStream(music);
  CloseAudioDevice();

  CloseWindow();

  return 0;
}
