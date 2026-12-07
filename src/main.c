#include "raylib.h"
#include "resource_dir.h"
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const int ScreenWidth = 800;
const int ScreenHeight = 800;

bool ExitWindow;
int AppState; // 1=Menu, 2=Playing, 3=Load, 4=Settings, 5=Credit, 6=Mode, 7=Char, 8=Difficulty
bool IsPlayingGame;
int GameState; // 0=ongoing, 1=O wins, 2=X wins, 3=Draw
int CurrPlayer; // 1=O, 2=X
int StateGrid[11][11];
Vector2 MousePosition;

// Audio & Settings
Music music;
Sound BtnClickSfx;
int isPausing; // 0=Audio ON, 1=Audio OFF (mutes both BGM and button SFX)
int Language;  // 0=English, 1=Vietnamese

// Modes, AI & Characters
int GameMode;       // 0=PvP, 1=PvE
int AiDifficulty;   // 0=Easy, 1=Medium, 2=Hard
int P1Char;         // 0..3
int P2Char;         // 0..3
int CharSelectStep; // 0=choosing P1, 1=choosing P2 (PvP)
int AiThinkFrames;

// Save/Load UI state
char SaveDir[512];
bool ShowSaveModal;
char ToastMessage[128];
int ToastFrames;

// Visual Assets
Texture2D MenuBgTex;
Texture2D GameBgTex;
Texture2D PieceOTex;
Texture2D PieceXTex;
Texture2D BtnNormalTex;
Texture2D BtnHoverTex;
Texture2D BtnPressedTex;
Texture2D BtnDisabledTex;
Texture2D CharTex[4];
Font GameFont;

static const char *CharNamesEN[4] = {"Player 456", "Player 067", "Player 218",
                                     "Front Man"};
static const char *CharNamesVI[4] = {"Người chơi 456", "Người chơi 067",
                                     "Người chơi 218", "Front Man"};

typedef struct {
  bool exists;
  int gameMode;
  int aiDifficulty;
  int currPlayer;
  int p1Char;
  int p2Char;
  int isPlaying;
  int gameState;
  int grid[11][11];
} SaveSlotData;

// Forward declarations
const char *L(const char *en, const char *vi);
const char *GetCharName(int idx);
const char *GetDifficultyName(int diff);
void PlayButtonClick();
void DrawGameText(const char *text, float x, float y, float fontSize,
                  Color color);
void DrawGameTextCentered(const char *text, float cx, float cy, float maxWidth,
                          float fontSize, Color color);
void DrawBorderBoard();
bool CheckCursorOnRect(float, float, float, float);
void ButtonProcessingEx(const char *, int, int, int, int, int, int, bool);
void ButtonProcessing(const char *, int, int, int, int, int, int);
bool CheckCursorOnGrid(int, int);
void DisplayGridContent(int, int);
int CheckWinner();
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
void ChoosingDifficulty();
void ChoosingCharacter();
void MakeAiMove();
bool SaveToSlot(int slot);
bool ReadSlotData(int slot, SaveSlotData *out);
bool LoadFromSlot(int slot);

const char *L(const char *en, const char *vi) {
  return (Language == 1) ? vi : en;
}

const char *GetCharName(int idx) {
  if (idx < 0 || idx > 3)
    idx = 0;
  return (Language == 1) ? CharNamesVI[idx] : CharNamesEN[idx];
}

const char *GetDifficultyName(int diff) {
  if (diff == 0)
    return L("Easy", "Dễ");
  if (diff == 1)
    return L("Medium", "Vừa");
  return L("Hard", "Khó");
}

void PlayButtonClick() {
  if (!isPausing && BtnClickSfx.frameCount > 0)
    PlaySound(BtnClickSfx);
}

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

void DrawAvatar(int charIdx, float x, float y, float size) {
  if (charIdx < 0 || charIdx > 3)
    charIdx = 0;
  if (CharTex[charIdx].id != 0) {
    Rectangle src = {0.0f, 0.0f, (float)CharTex[charIdx].width,
                     (float)CharTex[charIdx].height};
    Rectangle dst = {x, y, size, size};
    DrawTexturePro(CharTex[charIdx], src, dst, (Vector2){0.0f, 0.0f}, 0.0f,
                   WHITE);
  } else {
    DrawRectangle((int)x, (int)y, (int)size, (int)size, DARKBLUE);
    DrawRectangleLines((int)x, (int)y, (int)size, (int)size, GOLD);
  }
}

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

void ButtonProcessingEx(const char *text, int X1, int Y1, int X2, int Y2,
                        int Xt, int Yt, bool disabled) {
  bool isHovered =
      CheckCursorOnRect((float)X1, (float)Y1, (float)X2, (float)Y2) &&
      !disabled;
  bool isPressed = isHovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

  Texture2D btnTex = BtnNormalTex;
  if (disabled)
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
    Color textColor = disabled ? DARKGRAY : BLACK;
    float fontSize = (float)((Y2 - Y1) * 3 / 5);
    if (fontSize > 48.0f)
      fontSize = 48.0f;
    if (GameFont.texture.id != 0) {
      DrawGameTextCentered(text, (X1 + X2) * 0.5f,
                           (Y1 + Y2) * 0.5f + textOffsetY,
                           (float)(X2 - X1 - 20), fontSize, textColor);
    } else {
      DrawText(text, X1 + Xt, Y1 + Yt + textOffsetY, (int)fontSize, textColor);
    }
    return;
  }

  DrawRectangleLines(X1, Y1, X2 - X1, Y2 - Y1, BLACK);
  DrawText(text, X1 + Xt, Y1 + Yt, (Y2 - Y1) * 3 / 5, BLACK);

  if (disabled) {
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

void ButtonProcessing(const char *text, int X1, int Y1, int X2, int Y2, int Xt,
                      int Yt) {
  ButtonProcessingEx(text, X1, Y1, X2, Y2, Xt, Yt, IsPlayingGame);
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

int CheckWinner() {
  const int dx[4] = {0, 1, 1, 1};
  const int dy[4] = {1, 0, 1, -1};

  for (int p = 1; p <= 2; ++p) {
    for (int i = 1; i <= 10; ++i) {
      for (int j = 1; j <= 10; ++j) {
        if (StateGrid[i][j] != p)
          continue;
        for (int d = 0; d < 4; ++d) {
          int ei = i + dx[d] * 4;
          int ej = j + dy[d] * 4;
          if (ei < 1 || ei > 10 || ej < 1 || ej > 10)
            continue;
          bool ok = true;
          for (int k = 1; k <= 4; ++k) {
            if (StateGrid[i + dx[d] * k][j + dy[d] * k] != p) {
              ok = false;
              break;
            }
          }
          if (ok)
            return p;
        }
      }
    }
  }

  int used = 0;
  for (int i = 1; i <= 10; ++i)
    for (int j = 1; j <= 10; ++j)
      used += (StateGrid[i][j] != 0);

  return (used == 100) ? 3 : 0;
}

// ---------- PvE AI (Easy / Medium / Hard) ----------

static bool HasNeighbor(int r, int c, int radius) {
  for (int dr = -radius; dr <= radius; ++dr) {
    for (int dc = -radius; dc <= radius; ++dc) {
      if (dr == 0 && dc == 0)
        continue;
      int nr = r + dr, nc = c + dc;
      if (nr >= 1 && nr <= 10 && nc >= 1 && nc <= 10 && StateGrid[nr][nc] != 0)
        return true;
    }
  }
  return false;
}

static int ScorePattern(int count, int openEnds) {
  if (count >= 5)
    return 1000000;
  if (openEnds == 0)
    return 0;
  if (count == 4)
    return (openEnds == 2) ? 100000 : 14000;
  if (count == 3)
    return (openEnds == 2) ? 11000 : 1200;
  if (count == 2)
    return (openEnds == 2) ? 400 : 60;
  return (openEnds == 2) ? 20 : 5;
}

static int EvaluateCellForPlayer(int r, int c, int player) {
  const int dx[4] = {0, 1, 1, 1};
  const int dy[4] = {1, 0, 1, -1};
  int total = 0;

  for (int d = 0; d < 4; ++d) {
    int count = 1;
    int openEnds = 0;

    int i = r + dx[d], j = c + dy[d];
    while (i >= 1 && i <= 10 && j >= 1 && j <= 10 && StateGrid[i][j] == player) {
      count++;
      i += dx[d];
      j += dy[d];
    }
    if (i >= 1 && i <= 10 && j >= 1 && j <= 10 && StateGrid[i][j] == 0)
      openEnds++;

    i = r - dx[d];
    j = c - dy[d];
    while (i >= 1 && i <= 10 && j >= 1 && j <= 10 && StateGrid[i][j] == player) {
      count++;
      i -= dx[d];
      j -= dy[d];
    }
    if (i >= 1 && i <= 10 && j >= 1 && j <= 10 && StateGrid[i][j] == 0)
      openEnds++;

    total += ScorePattern(count, openEnds);
  }
  return total;
}

static int EvaluateBoardForAI() {
  const int dx[4] = {0, 1, 1, 1};
  const int dy[4] = {1, 0, 1, -1};
  int score = 0;

  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      int p = StateGrid[i][j];
      if (p == 0)
        continue;
      for (int d = 0; d < 4; ++d) {
        int pi = i - dx[d], pj = j - dy[d];
        if (pi >= 1 && pi <= 10 && pj >= 1 && pj <= 10 &&
            StateGrid[pi][pj] == p)
          continue; // Only count from start of each contiguous run

        int count = 0;
        int ci = i, cj = j;
        while (ci >= 1 && ci <= 10 && cj >= 1 && cj <= 10 &&
               StateGrid[ci][cj] == p) {
          count++;
          ci += dx[d];
          cj += dy[d];
        }

        int openEnds = 0;
        if (pi >= 1 && pi <= 10 && pj >= 1 && pj <= 10 &&
            StateGrid[pi][pj] == 0)
          openEnds++;
        if (ci >= 1 && ci <= 10 && cj >= 1 && cj <= 10 &&
            StateGrid[ci][cj] == 0)
          openEnds++;

        int val = ScorePattern(count, openEnds);
        if (p == 2)
          score += val;
        else
          score -= (int)(val * 1.15f);
      }
    }
  }
  return score;
}

typedef struct {
  int r, c, score;
} CandidateMove;

static int GatherCandidates(CandidateMove *list, int maxOut) {
  int n = 0;
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      if (StateGrid[i][j] != 0)
        continue;
      if (!HasNeighbor(i, j, 2))
        continue;
      int att = EvaluateCellForPlayer(i, j, 2);
      int def = EvaluateCellForPlayer(i, j, 1);
      int centerBonus = 10 - (abs(i - 5) + abs(j - 5));
      list[n].r = i;
      list[n].c = j;
      list[n].score = att + (int)(def * 1.1f) + centerBonus;
      n++;
    }
  }
  // Insertion sort descending by score
  for (int i = 1; i < n; ++i) {
    CandidateMove key = list[i];
    int k = i - 1;
    while (k >= 0 && list[k].score < key.score) {
      list[k + 1] = list[k];
      k--;
    }
    list[k + 1] = key;
  }
  return (n > maxOut) ? maxOut : n;
}

static int Minimax(int depth, int alpha, int beta, bool maximizing) {
  int w = CheckWinner();
  if (w == 2)
    return 10000000 + depth * 1000;
  if (w == 1)
    return -10000000 - depth * 1000;
  if (w == 3 || depth == 0)
    return EvaluateBoardForAI();

  CandidateMove moves[100];
  int count = GatherCandidates(moves, 10);
  if (count == 0)
    return 0;

  if (maximizing) {
    int best = -20000000;
    for (int m = 0; m < count; ++m) {
      StateGrid[moves[m].r][moves[m].c] = 2;
      int val = Minimax(depth - 1, alpha, beta, false);
      StateGrid[moves[m].r][moves[m].c] = 0;
      if (val > best)
        best = val;
      if (best > alpha)
        alpha = best;
      if (beta <= alpha)
        break;
    }
    return best;
  } else {
    int best = 20000000;
    for (int m = 0; m < count; ++m) {
      StateGrid[moves[m].r][moves[m].c] = 1;
      int val = Minimax(depth - 1, alpha, beta, true);
      StateGrid[moves[m].r][moves[m].c] = 0;
      if (val < best)
        best = val;
      if (best < beta)
        beta = best;
      if (beta <= alpha)
        break;
    }
    return best;
  }
}

void MakeAiMove() {
  // Check if board has any pieces
  bool anyPiece = false;
  for (int i = 1; i <= 10 && !anyPiece; ++i)
    for (int j = 1; j <= 10 && !anyPiece; ++j)
      if (StateGrid[i][j] != 0)
        anyPiece = true;

  int bestR = 5, bestC = 5;
  if (!anyPiece) {
    bestR = 5;
    bestC = 5;
  } else if (AiDifficulty == 0) {
    // EASY: 35% chance to take immediate win/block, otherwise random nearby cell
    CandidateMove moves[100];
    int count = GatherCandidates(moves, 100);
    if (count > 0) {
      if ((rand() % 100) < 35 && moves[0].score >= 100000) {
        bestR = moves[0].r;
        bestC = moves[0].c;
      } else {
        int pool = (count > 14) ? 14 : count;
        int pick = rand() % pool;
        bestR = moves[pick].r;
        bestC = moves[pick].c;
      }
    }
  } else if (AiDifficulty == 1) {
    // MEDIUM: Strong single-ply heuristic (always wins/blocks immediate 5)
    CandidateMove moves[100];
    int count = GatherCandidates(moves, 100);
    if (count > 0) {
      // Check immediate win first
      bool foundWin = false;
      for (int m = 0; m < count; ++m) {
        StateGrid[moves[m].r][moves[m].c] = 2;
        if (CheckWinner() == 2) {
          bestR = moves[m].r;
          bestC = moves[m].c;
          foundWin = true;
        }
        StateGrid[moves[m].r][moves[m].c] = 0;
        if (foundWin)
          break;
      }
      if (!foundWin) {
        bestR = moves[0].r;
        bestC = moves[0].c;
      }
    }
  } else {
    // HARD: Immediate win/block + Minimax Alpha-Beta (depth 3)
    CandidateMove moves[100];
    int count = GatherCandidates(moves, 12);
    if (count > 0) {
      bool decided = false;
      // 1. Immediate win
      for (int m = 0; m < count; ++m) {
        StateGrid[moves[m].r][moves[m].c] = 2;
        if (CheckWinner() == 2) {
          bestR = moves[m].r;
          bestC = moves[m].c;
          decided = true;
        }
        StateGrid[moves[m].r][moves[m].c] = 0;
        if (decided)
          break;
      }
      // 2. Immediate block
      if (!decided) {
        for (int m = 0; m < count; ++m) {
          StateGrid[moves[m].r][moves[m].c] = 1;
          if (CheckWinner() == 1) {
            bestR = moves[m].r;
            bestC = moves[m].c;
            decided = true;
          }
          StateGrid[moves[m].r][moves[m].c] = 0;
          if (decided)
            break;
        }
      }
      // 3. Minimax search
      if (!decided) {
        int bestVal = -20000000;
        bestR = moves[0].r;
        bestC = moves[0].c;
        for (int m = 0; m < count; ++m) {
          StateGrid[moves[m].r][moves[m].c] = 2;
          int val = Minimax(2, -20000000, 20000000, false);
          StateGrid[moves[m].r][moves[m].c] = 0;
          if (val > bestVal) {
            bestVal = val;
            bestR = moves[m].r;
            bestC = moves[m].c;
          }
        }
      }
    }
  }

  if (StateGrid[bestR][bestC] == 0) {
    StateGrid[bestR][bestC] = 2;
    CurrPlayer = 1;
    int res = CheckWinner();
    if (res != 0) {
      IsPlayingGame = false;
      GameState = res;
    }
  }
}

// ---------- Save & Load (3 Slots) ----------

static void GetSlotPath(int slot, char *buf, size_t bufSize) {
  snprintf(buf, bufSize, "%s/slot%d.txt", SaveDir, slot);
}

bool SaveToSlot(int slot) {
  _mkdir(SaveDir);
  char path[600];
  GetSlotPath(slot, path, sizeof(path));
  FILE *f = fopen(path, "w");
  if (!f)
    return false;

  fprintf(f, "CARO_SAVE_V1\n");
  fprintf(f, "%d %d %d %d %d %d %d\n", GameMode, AiDifficulty, CurrPlayer,
          P1Char, P2Char, IsPlayingGame ? 1 : 0, GameState);
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      fprintf(f, "%d%c", StateGrid[i][j], (j == 10) ? '\n' : ' ');
    }
  }
  fclose(f);
  return true;
}

bool ReadSlotData(int slot, SaveSlotData *out) {
  memset(out, 0, sizeof(*out));
  char path[600];
  GetSlotPath(slot, path, sizeof(path));
  FILE *f = fopen(path, "r");
  if (!f)
    return false;

  char header[32] = {0};
  if (fscanf(f, "%31s", header) != 1 || strcmp(header, "CARO_SAVE_V1") != 0) {
    fclose(f);
    return false;
  }
  if (fscanf(f, "%d %d %d %d %d %d %d", &out->gameMode, &out->aiDifficulty,
             &out->currPlayer, &out->p1Char, &out->p2Char, &out->isPlaying,
             &out->gameState) != 7) {
    fclose(f);
    return false;
  }
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      if (fscanf(f, "%d", &out->grid[i][j]) != 1) {
        fclose(f);
        return false;
      }
    }
  }
  fclose(f);
  out->exists = true;
  return true;
}

bool LoadFromSlot(int slot) {
  SaveSlotData data;
  if (!ReadSlotData(slot, &data))
    return false;

  GameMode = data.gameMode;
  AiDifficulty = data.aiDifficulty;
  CurrPlayer = data.currPlayer;
  P1Char = data.p1Char;
  P2Char = data.p2Char;
  IsPlayingGame = (data.isPlaying != 0);
  GameState = data.gameState;
  for (int i = 1; i <= 10; ++i)
    for (int j = 1; j <= 10; ++j)
      StateGrid[i][j] = data.grid[i][j];

  ShowSaveModal = false;
  AiThinkFrames = 0;
  AppState = 2;
  return true;
}

// ---------- Board & Status Display ----------

void DisplayBoardContent() {
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j)
      DisplayGridContent(i, j);
  }

  if (ShowSaveModal)
    return;

  // In PvE mode, let AI take its turn automatically when CurrPlayer == 2
  if (IsPlayingGame && GameMode == 1 && CurrPlayer == 2) {
    AiThinkFrames++;
    if (AiThinkFrames >= 8) {
      AiThinkFrames = 0;
      MakeAiMove();
    }
    return;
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
          AiThinkFrames = 0;

          int res = CheckWinner();
          if (res != 0) {
            IsPlayingGame = false;
            GameState = res;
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
  int activeChar = (CurrPlayer == 1) ? P1Char : P2Char;
  char textBuf[128];
  snprintf(textBuf, sizeof(textBuf), "%s %s", L("Turn:", "Lượt:"),
           GetCharName(activeChar));

  Font font = (GameFont.texture.id != 0) ? GameFont : GetFontDefault();
  float fontSize = 38.0f;
  float spacing = 1.0f;
  Vector2 textSize = MeasureTextEx(font, textBuf, fontSize, spacing);
  float avatarSize = 54.0f;
  float iconSize = 48.0f;
  float gap = 14.0f;
  float totalW = avatarSize + gap + textSize.x + gap + iconSize;
  if (totalW > 740.0f) {
    fontSize *= (740.0f - avatarSize - iconSize - gap * 2) / textSize.x;
    textSize = MeasureTextEx(font, textBuf, fontSize, spacing);
    totalW = avatarSize + gap + textSize.x + gap + iconSize;
  }

  float startX = (ScreenWidth - totalW) * 0.5f;
  float centerY = 755.0f;

  DrawAvatar(activeChar, startX, centerY - avatarSize * 0.5f, avatarSize);
  DrawTextEx(font, textBuf,
             (Vector2){startX + avatarSize + gap, centerY - textSize.y * 0.5f},
             fontSize, spacing, BLACK);

  float iconX = startX + avatarSize + gap + textSize.x + gap;
  float iconY = centerY - iconSize * 0.5f;
  if (CurrPlayer == 1) {
    if (PieceOTex.id != 0) {
      DrawTexturePro(PieceOTex,
                     (Rectangle){0, 0, (float)PieceOTex.width,
                                 (float)PieceOTex.height},
                     (Rectangle){iconX, iconY, iconSize, iconSize},
                     (Vector2){0, 0}, 0.0f, WHITE);
    } else {
      DrawGameTextCentered("O", iconX + iconSize * 0.5f, centerY, 0.0f,
                           fontSize, RED);
    }
  } else {
    if (PieceXTex.id != 0) {
      DrawTexturePro(PieceXTex,
                     (Rectangle){0, 0, (float)PieceXTex.width,
                                 (float)PieceXTex.height},
                     (Rectangle){iconX, iconY, iconSize, iconSize},
                     (Vector2){0, 0}, 0.0f, WHITE);
    } else {
      DrawGameTextCentered("X", iconX + iconSize * 0.5f, centerY, 0.0f,
                           fontSize, BLUE);
    }
  }
}

static void DisplayWinnerBanner(int winnerPlayer, Color color) {
  int winChar = (winnerPlayer == 1) ? P1Char : P2Char;
  char textBuf[128];
  snprintf(textBuf, sizeof(textBuf), "%s (%c) %s", GetCharName(winChar),
           (winnerPlayer == 1) ? 'O' : 'X', L("wins!", "thắng!"));

  Font font = (GameFont.texture.id != 0) ? GameFont : GetFontDefault();
  float fontSize = 42.0f;
  float spacing = 1.0f;
  Vector2 textSize = MeasureTextEx(font, textBuf, fontSize, spacing);
  float avatarSize = 56.0f;
  float gap = 14.0f;
  float totalW = avatarSize + gap + textSize.x;
  if (totalW > 740.0f) {
    fontSize *= (740.0f - avatarSize - gap) / textSize.x;
    textSize = MeasureTextEx(font, textBuf, fontSize, spacing);
    totalW = avatarSize + gap + textSize.x;
  }

  float startX = (ScreenWidth - totalW) * 0.5f;
  float centerY = 755.0f;
  DrawAvatar(winChar, startX, centerY - avatarSize * 0.5f, avatarSize);
  DrawTextEx(font, textBuf,
             (Vector2){startX + avatarSize + gap, centerY - textSize.y * 0.5f},
             fontSize, spacing, color);
}

void DisplayOWins() { DisplayWinnerBanner(1, RED); }

void DisplayXWins() { DisplayWinnerBanner(2, BLUE); }

void DisplayDraw() {
  DrawGameTextCentered(L("Draw!", "Hòa!"), ScreenWidth * 0.5f, 755.0f, 700.0f,
                       48.0f, BLACK);
}

void ResetBoard() {
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j)
      StateGrid[i][j] = 0;
  }
}

// ---------- Screens ----------

void ShowMainMenu() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessingEx(L("New Game", "Chơi mới"), 300, 400, 500, 450, 30, 10,
                     false);
  if (CheckCursorOnRect(300.0f, 400.0f, 500.0f, 450.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 6;
  }

  ButtonProcessingEx(L("Load Game", "Tải ván chơi"), 300, 470, 500, 520, 25, 10,
                     false);
  if (CheckCursorOnRect(300.0f, 470.0f, 500.0f, 520.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 3;
  }

  ButtonProcessingEx(L("Settings", "Cài đặt"), 300, 540, 500, 590, 40, 10,
                     false);
  if (CheckCursorOnRect(300.0f, 540.0f, 500.0f, 590.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 4;
  }

  ButtonProcessingEx(L("Credit", "Thông tin"), 300, 610, 500, 660, 55, 10,
                     false);
  if (CheckCursorOnRect(300.0f, 610.0f, 500.0f, 660.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 5;
  }

  ButtonProcessingEx(L("Exit", "Thoát"), 300, 680, 500, 730, 75, 10, false);
  if (CheckCursorOnRect(300.0f, 680.0f, 500.0f, 730.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    ExitWindow = true;
  }
}

void PlayingGame() {
  if (GameBgTex.id != 0)
    DrawTexture(GameBgTex, 0, 0, WHITE);

  // Top bar buttons
  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 0, 170, 50, 10, 10,
                     IsPlayingGame || ShowSaveModal);
  if (CheckCursorOnRect(0.0f, 0.0f, 170.0f, 50.0f) && !IsPlayingGame &&
      !ShowSaveModal && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 1;
  }

  ButtonProcessingEx(L("Restart", "Chơi lại"), 170, 0, 310, 50, 10, 10,
                     IsPlayingGame || ShowSaveModal);
  if (CheckCursorOnRect(170.0f, 0.0f, 310.0f, 50.0f) && !IsPlayingGame &&
      !ShowSaveModal && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    ResetBoard();
    IsPlayingGame = true;
    GameState = 0;
    CurrPlayer = 1;
    AiThinkFrames = 0;
  }

  // Save button is enabled even during an active match
  ButtonProcessingEx(L("Save", "Lưu"), 315, 0, 445, 50, 10, 10, ShowSaveModal);
  if (CheckCursorOnRect(315.0f, 0.0f, 445.0f, 50.0f) && !ShowSaveModal &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    ShowSaveModal = true;
  }

  // Mode badge on top bar
  char modeBadge[64];
  if (GameMode == 0)
    snprintf(modeBadge, sizeof(modeBadge), "PvP");
  else
    snprintf(modeBadge, sizeof(modeBadge), "PvE (%s)",
             GetDifficultyName(AiDifficulty));
  DrawRectangleRounded((Rectangle){455.0f, 8.0f, 175.0f, 34.0f}, 0.3f, 6,
                       Fade(WHITE, 0.88f));
  DrawGameTextCentered(modeBadge, 542.5f, 25.0f, 160.0f, 24.0f, DARKBLUE);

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

  // Save Slot Modal Overlay
  if (ShowSaveModal) {
    DrawRectangle(0, 0, ScreenWidth, ScreenHeight, Fade(BLACK, 0.55f));
    DrawRectangleRounded((Rectangle){150.0f, 160.0f, 500.0f, 470.0f}, 0.06f, 8,
                         Fade(WHITE, 0.96f));
    DrawRectangleRoundedLinesEx((Rectangle){150.0f, 160.0f, 500.0f, 470.0f},
                                0.06f, 8, 3.0f, GOLD);

    DrawGameTextCentered(L("Save Game to Slot", "Lưu ván chơi vào ô"), 400.0f,
                         205.0f, 460.0f, 36.0f, DARKBLUE);

    for (int s = 1; s <= 3; ++s) {
      SaveSlotData info;
      bool hasData = ReadSlotData(s, &info);
      char label[128];
      if (!hasData) {
        snprintf(label, sizeof(label), "%s %d - %s", L("Slot", "Ô"), s,
                 L("Empty", "Trống"));
      } else if (info.gameMode == 0) {
        snprintf(label, sizeof(label), "%s %d - PvP (%s)", L("Slot", "Ô"), s,
                 L("Overwrite", "Ghi đè"));
      } else {
        snprintf(label, sizeof(label), "%s %d - PvE %s (%s)", L("Slot", "Ô"), s,
                 GetDifficultyName(info.aiDifficulty),
                 L("Overwrite", "Ghi đè"));
      }
      int y1 = 245 + (s - 1) * 75;
      ButtonProcessingEx(label, 190, y1, 610, y1 + 56, 20, 10, false);
      if (CheckCursorOnRect(190.0f, (float)y1, 610.0f, (float)(y1 + 56)) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        if (SaveToSlot(s)) {
          snprintf(ToastMessage, sizeof(ToastMessage), "%s %d!",
                   L("Saved to Slot", "Đã lưu vào Ô"), s);
        } else {
          snprintf(ToastMessage, sizeof(ToastMessage), "%s",
                   L("Failed to save!", "Lưu thất bại!"));
        }
        ToastFrames = 75;
        ShowSaveModal = false;
      }
    }

    // Bottom modal actions: Exit to Main Menu & Resume
    ButtonProcessingEx(L("Main menu", "Menu chính"), 190, 520, 385, 575, 10, 10,
                       false);
    if (CheckCursorOnRect(190.0f, 520.0f, 385.0f, 575.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      ShowSaveModal = false;
      IsPlayingGame = false;
      AppState = 1;
    }

    ButtonProcessingEx(L("Resume", "Tiếp tục"), 415, 520, 610, 575, 10, 10,
                       false);
    if (CheckCursorOnRect(415.0f, 520.0f, 610.0f, 575.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      ShowSaveModal = false;
    }
  }

  // Toast notification
  if (ToastFrames > 0) {
    ToastFrames--;
    DrawRectangleRounded((Rectangle){230.0f, 58.0f, 340.0f, 36.0f}, 0.3f, 6,
                         Fade(DARKGREEN, 0.92f));
    DrawGameTextCentered(ToastMessage, 400.0f, 76.0f, 320.0f, 24.0f, WHITE);
  }
}

void LoadGame() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){100.0f, 340.0f, 600.0f, 370.0f}, 0.06f, 8,
                       Fade(WHITE, 0.92f));
  DrawRectangleRoundedLinesEx((Rectangle){100.0f, 340.0f, 600.0f, 370.0f},
                              0.06f, 8, 3.0f, GOLD);

  DrawGameTextCentered(L("Load Saved Game", "Tải ván chơi đã lưu"), 400.0f,
                       378.0f, 560.0f, 36.0f, DARKBLUE);

  for (int s = 1; s <= 3; ++s) {
    SaveSlotData info;
    bool hasData = ReadSlotData(s, &info);
    char label[160];
    if (!hasData) {
      snprintf(label, sizeof(label), "%s %d - %s", L("Slot", "Ô"), s,
               L("Empty", "Trống"));
    } else if (info.gameMode == 0) {
      snprintf(label, sizeof(label), "%s %d: PvP | %s vs %s", L("Slot", "Ô"), s,
               GetCharName(info.p1Char), GetCharName(info.p2Char));
    } else {
      snprintf(label, sizeof(label), "%s %d: PvE (%s) | %s", L("Slot", "Ô"), s,
               GetDifficultyName(info.aiDifficulty), GetCharName(info.p1Char));
    }
    int y1 = 420 + (s - 1) * 85;
    ButtonProcessingEx(label, 140, y1, 660, y1 + 64, 15, 10, !hasData);
    if (hasData &&
        CheckCursorOnRect(140.0f, (float)y1, 660.0f, (float)(y1 + 64)) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      LoadFromSlot(s);
    }
  }

  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 750, 170, 800, 10, 10,
                     false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 1;
  }
}

void ShowSettings() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){140.0f, 360.0f, 520.0f, 240.0f}, 0.08f, 8,
                       Fade(WHITE, 0.90f));
  DrawRectangleRoundedLinesEx((Rectangle){140.0f, 360.0f, 520.0f, 240.0f},
                              0.08f, 8, 3.0f, GOLD);

  // Audio Row (mutes both BGM and button SFX)
  DrawRectangle(180, 400, 200, 50, Fade(WHITE, 0.95f));
  DrawRectangleLines(180, 400, 200, 50, BLACK);
  DrawGameTextCentered(L("Audio", "Âm thanh"), 280.0f, 425.0f, 180.0f, 30.0f,
                       BLACK);

  if (isPausing) {
    ButtonProcessingEx(L("OFF", "TẮT"), 420, 400, 620, 450, 20, 10, false);
    if (CheckCursorOnRect(420.0f, 400.0f, 620.0f, 450.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      isPausing = 0;
      ResumeMusicStream(music);
      PlayButtonClick();
    }
  } else {
    ButtonProcessingEx(L("ON", "BẬT"), 420, 400, 620, 450, 30, 10, false);
    if (CheckCursorOnRect(420.0f, 400.0f, 620.0f, 450.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      isPausing = 1;
      PauseMusicStream(music);
    }
  }

  // Language Row (EN / VI)
  DrawRectangle(180, 490, 200, 50, Fade(WHITE, 0.95f));
  DrawRectangleLines(180, 490, 200, 50, BLACK);
  DrawGameTextCentered(L("Language", "Ngôn ngữ"), 280.0f, 515.0f, 180.0f, 30.0f,
                       BLACK);

  ButtonProcessingEx((Language == 0) ? "English" : "Tiếng Việt", 420, 490, 620,
                     540, 20, 10, false);
  if (CheckCursorOnRect(420.0f, 490.0f, 620.0f, 540.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    Language ^= 1;
  }

  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 750, 170, 800, 10, 10,
                     false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 1;
  }
}

void ShowCredit() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){140.0f, 400.0f, 520.0f, 220.0f}, 0.08f, 8,
                       Fade(WHITE, 0.92f));
  DrawRectangleRoundedLinesEx((Rectangle){140.0f, 400.0f, 520.0f, 220.0f},
                              0.08f, 8, 3.0f, GOLD);

  DrawGameTextCentered(L("MrBest $1000 Caro", "Caro Giải Thưởng $1000 MrBest"),
                       400.0f, 455.0f, 480.0f, 34.0f, DARKBLUE);
  DrawGameTextCentered(L("Built with C & Raylib", "Phát triển bằng C & Raylib"),
                       400.0f, 515.0f, 480.0f, 28.0f, BLACK);
  DrawGameTextCentered(L("Music: Mario Paint (ueotan)", "Nhạc nền: Mario Paint"),
                       400.0f, 565.0f, 480.0f, 24.0f, DARKGRAY);

  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 750, 170, 800, 10, 10,
                     false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 1;
  }
}

void ChoosingMode() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 750, 170, 800, 10, 10,
                     false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 1;
  }

  DrawRectangleRounded((Rectangle){30.0f, 8.0f, 740.0f, 232.0f}, 0.08f, 8,
                       Fade(WHITE, 0.92f));
  DrawRectangleRoundedLinesEx((Rectangle){30.0f, 8.0f, 740.0f, 232.0f}, 0.08f,
                              8, 2.0f, GOLD);

  DrawGameText(L("PvP: Player vs Player", "PvP: Người đấu với Người"), 50, 18,
               28, BLACK);
  DrawGameText(L("PvE: Player vs Computer (3 levels)",
                 "PvE: Người đấu với Máy (3 mức độ)"),
               50, 62, 28, BLACK);
  DrawGameText(L("The first player will always be 'O'",
                 "Người đi trước luôn đánh quân 'O'"),
               50, 106, 28, BLACK);
  DrawGameText(L("In PvE, the computer will always play 'X'",
                 "Trong PvE, máy tính luôn đánh quân 'X'"),
               50, 150, 28, BLACK);
  DrawGameText(L("Pick a mode below to choose your character!",
                 "Chọn chế độ bên dưới để chọn nhân vật!"),
               50, 192, 26, DARKBLUE);

  ButtonProcessingEx("PvP", 50, 300, 350, 500, 40, 40, false);
  if (CheckCursorOnRect(50.0f, 300.0f, 350.0f, 500.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    GameMode = 0;
    CharSelectStep = 0;
    AppState = 7;
  }

  ButtonProcessingEx("PvE", 450, 300, 750, 500, 40, 40, false);
  if (CheckCursorOnRect(450.0f, 300.0f, 750.0f, 500.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    GameMode = 1;
    AppState = 8;
  }
}

void ChoosingDifficulty() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){150.0f, 340.0f, 500.0f, 340.0f}, 0.08f, 8,
                       Fade(WHITE, 0.92f));
  DrawRectangleRoundedLinesEx((Rectangle){150.0f, 340.0f, 500.0f, 340.0f},
                              0.08f, 8, 3.0f, GOLD);

  DrawGameTextCentered(L("Select AI Difficulty", "Chọn độ khó của Máy"), 400.0f,
                       385.0f, 460.0f, 36.0f, DARKBLUE);

  for (int d = 0; d < 3; ++d) {
    int y1 = 430 + d * 78;
    ButtonProcessingEx(GetDifficultyName(d), 230, y1, 570, y1 + 58, 30, 10,
                       false);
    if (CheckCursorOnRect(230.0f, (float)y1, 570.0f, (float)(y1 + 58)) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      AiDifficulty = d;
      CharSelectStep = 0;
      AppState = 7;
    }
  }

  ButtonProcessingEx(L("Back", "Quay lại"), 0, 750, 170, 800, 10, 10, false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 6;
  }
}

void ChoosingCharacter() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){70.0f, 60.0f, 660.0f, 660.0f}, 0.05f, 8,
                       Fade(WHITE, 0.93f));
  DrawRectangleRoundedLinesEx((Rectangle){70.0f, 60.0f, 660.0f, 660.0f}, 0.05f,
                              8, 3.0f, GOLD);

  const char *title =
      (GameMode == 1)
          ? L("Choose Your Character (O)", "Chọn nhân vật của bạn (O)")
          : ((CharSelectStep == 0)
                 ? L("Player 1 (O): Choose Character",
                     "Người chơi 1 (O): Chọn nhân vật")
                 : L("Player 2 (X): Choose Character",
                     "Người chơi 2 (X): Chọn nhân vật"));

  DrawGameTextCentered(title, 400.0f, 108.0f, 620.0f, 34.0f, DARKBLUE);

  // 2x2 grid of character cards
  for (int i = 0; i < 4; ++i) {
    int col = i % 2;
    int row = i / 2;
    float x1 = 120.0f + col * 300.0f;
    float y1 = 155.0f + row * 265.0f;
    float w = 260.0f;
    float h = 235.0f;

    bool hovered = CheckCursorOnRect(x1, y1, x1 + w, y1 + h);
    Color cardBg = hovered ? (Color){255, 245, 200, 255}
                           : (Color){242, 247, 252, 255};
    Color borderCol = hovered ? ORANGE : SKYBLUE;

    DrawRectangleRounded((Rectangle){x1, y1, w, h}, 0.08f, 8, cardBg);
    DrawRectangleRoundedLinesEx((Rectangle){x1, y1, w, h}, 0.08f, 8,
                                hovered ? 4.0f : 2.0f, borderCol);

    DrawAvatar(i, x1 + (w - 148.0f) * 0.5f, y1 + 16.0f, 148.0f);
    DrawGameTextCentered(GetCharName(i), x1 + w * 0.5f, y1 + 196.0f, w - 20.0f,
                         28.0f, BLACK);

    // Show P1 tag if in step 1 of PvP
    if (GameMode == 0 && CharSelectStep == 1 && i == P1Char) {
      DrawRectangleRounded((Rectangle){x1 + 12.0f, y1 + 12.0f, 54.0f, 28.0f},
                           0.3f, 6, RED);
      DrawGameTextCentered("P1", x1 + 39.0f, y1 + 26.0f, 44.0f, 20.0f, WHITE);
    }

    if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      if (GameMode == 1) {
        P1Char = i;
        P2Char = (i == 3) ? 0 : 3; // AI picks Front Man (or Player 456)
        ResetBoard();
        IsPlayingGame = true;
        GameState = 0;
        CurrPlayer = 1;
        AiThinkFrames = 0;
        ShowSaveModal = false;
        AppState = 2;
      } else {
        if (CharSelectStep == 0) {
          P1Char = i;
          CharSelectStep = 1;
        } else {
          P2Char = i;
          ResetBoard();
          IsPlayingGame = true;
          GameState = 0;
          CurrPlayer = 1;
          AiThinkFrames = 0;
          ShowSaveModal = false;
          AppState = 2;
        }
      }
    }
  }

  ButtonProcessingEx(L("Back", "Quay lại"), 0, 750, 170, 800, 10, 10, false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    if (GameMode == 0 && CharSelectStep == 1)
      CharSelectStep = 0;
    else
      AppState = (GameMode == 1) ? 8 : 6;
  }
}

static Font LoadVietnameseFont(const char *path, int fontSize) {
  int codepoints[512];
  int count = 0;

  // Basic ASCII (32..126)
  for (int cp = 32; cp <= 126; ++cp)
    codepoints[count++] = cp;

  // Latin-1 & Latin Extended-A used in Vietnamese
  const int extra[] = {
      0x00C0, 0x00C1, 0x00C2, 0x00C3, 0x00C8, 0x00C9, 0x00CA, 0x00CC,
      0x00CD, 0x00D2, 0x00D3, 0x00D4, 0x00D5, 0x00D9, 0x00DA, 0x00DD,
      0x00E0, 0x00E1, 0x00E2, 0x00E3, 0x00E8, 0x00E9, 0x00EA, 0x00EC,
      0x00ED, 0x00F2, 0x00F3, 0x00F4, 0x00F5, 0x00F9, 0x00FA, 0x00FD,
      0x0102, 0x0103, 0x0110, 0x0111, 0x0128, 0x0129, 0x0168, 0x0169,
      0x01A0, 0x01A1, 0x01AF, 0x01B0};
  int extraCount = (int)(sizeof(extra) / sizeof(extra[0]));
  for (int i = 0; i < extraCount; ++i)
    codepoints[count++] = extra[i];

  // Latin Extended Additional (Vietnamese tone-marked vowels 0x1EA0..0x1EF9)
  for (int cp = 0x1EA0; cp <= 0x1EF9; ++cp)
    codepoints[count++] = cp;

  return LoadFontEx(path, fontSize, codepoints, count);
}

int main() {
  srand((unsigned int)time(NULL));
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(ScreenWidth, ScreenHeight, "Caro Game");

  // Save directory anchored to launch directory before SearchAndSetResourceDir
  snprintf(SaveDir, sizeof(SaveDir), "%s/saves", GetWorkingDirectory());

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
  BtnClickSfx = LoadSound("btn_click.wav");

  MenuBgTex = LoadTexture("menu_bg.png");
  GameBgTex = LoadTexture("game_bg.png");
  PieceOTex = LoadTexture("piece_o.png");
  PieceXTex = LoadTexture("piece_x.png");
  BtnNormalTex = LoadTexture("btn_normal.png");
  BtnHoverTex = LoadTexture("btn_hover.png");
  BtnPressedTex = LoadTexture("btn_pressed.png");
  BtnDisabledTex = LoadTexture("btn_disabled.png");
  CharTex[0] = LoadTexture("char_456.png");
  CharTex[1] = LoadTexture("char_067.png");
  CharTex[2] = LoadTexture("char_218.png");
  CharTex[3] = LoadTexture("char_frontman.png");
  for (int i = 0; i < 4; ++i) {
    if (CharTex[i].id != 0)
      SetTextureFilter(CharTex[i], TEXTURE_FILTER_BILINEAR);
  }

  GameFont = LoadVietnameseFont("game_font.ttf", 64);
  if (GameFont.texture.id != 0)
    SetTextureFilter(GameFont.texture, TEXTURE_FILTER_BILINEAR);

  SetTargetFPS(30);

  ExitWindow = false;
  IsPlayingGame = false;
  GameState = 0;
  CurrPlayer = 1;
  AppState = 1;
  isPausing = 0;
  Language = 0;
  GameMode = 0;
  AiDifficulty = 1;
  P1Char = 0;
  P2Char = 3;
  CharSelectStep = 0;
  AiThinkFrames = 0;
  ShowSaveModal = false;
  ToastFrames = 0;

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
    case 7:
      ChoosingCharacter();
      break;
    case 8:
      ChoosingDifficulty();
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
  for (int i = 0; i < 4; ++i)
    UnloadTexture(CharTex[i]);
  if (GameFont.texture.id != 0)
    UnloadFont(GameFont);

  UnloadSound(BtnClickSfx);
  UnloadMusicStream(music);
  CloseAudioDevice();

  CloseWindow();

  return 0;
}
