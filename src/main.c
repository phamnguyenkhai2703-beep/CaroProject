#include "raylib.h"
#include "resource_dir.h"
#include <direct.h>
#include <math.h>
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
int isPausing;      // 0=Audio ON, 1=Audio OFF (mutes both BGM and button SFX)
int Language;       // 0=English, 1=Vietnamese
float MasterVolume; // 0.0f..1.0f (controls both BGM and SFX)
float BgmVolume;    // 0.0f..1.0f
float SfxVolume;    // 0.0f..1.0f
int ActiveSlider;   // 0=None, 1=Master, 2=BGM, 3=SFX

// Modes, AI & Characters
int GameMode;       // 0=PvP, 1=PvE
int AiDifficulty;   // 0=Easy, 1=Medium, 2=Hard
int P1Char;         // 0..3
int P2Char;         // 0..3
int CharSelectStep; // 0=choosing P1, 1=choosing P2 (PvP)
int AiThinkFrames;

// Save/Load & Modal UI state
#define MAX_SAVES 256
char SaveDir[512];
bool ShowSaveModal;
bool ExitAfterSave; // true when Save modal opened via Main menu -> Save first
char SaveNameInput[64];
bool SaveNameFocused;
int SaveListPage;
int LoadListPage;
int DeleteConfirmIdx; // -1=None, >=0 index in SaveList awaiting delete confirm
int BlinkFrames;
int ConfirmModal; // 0=None, 1=Confirm Exit to Menu, 2=Confirm Restart
char ToastMessage[128];
int ToastFrames;

// Board visual tracking (Last move & Winning 5-in-a-row line)
int LastMoveI;
int LastMoveJ;
bool HasWinLine;
int WinStartI;
int WinStartJ;
int WinEndI;
int WinEndJ;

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
  char filePath[600];
  char saveName[64];
  char timestamp[32];
  long modTime;
  int gameMode;
  int aiDifficulty;
  int currPlayer;
  int p1Char;
  int p2Char;
  int isPlaying;
  int gameState;
  int grid[11][11];
  int lastMoveI;
  int lastMoveJ;
} SaveSlotData;

SaveSlotData SaveList[MAX_SAVES];
int SaveCount;

// Forward declarations
const char *L(const char *en, const char *vi);
const char *GetCharName(int idx);
const char *GetDifficultyName(int diff);
void ApplyAudioSettings();
void SaveSettings();
void LoadSettings();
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
int CheckWinnerEx(int *si, int *sj, int *ei, int *ej);
int CheckWinner();
bool HasBoardMoves();
void DrawWinLineOverlay();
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
bool ReadSaveFile(const char *path, SaveSlotData *out);
void RefreshSaveList();
bool WriteSaveFile(const char *path, const char *customName);
bool SaveAsNew(const char *customName);
bool LoadFromSaveData(const SaveSlotData *data);
void OpenSaveModal(bool exitAfter);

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

static float Clamp01(float v) {
  if (v < 0.0f)
    return 0.0f;
  if (v > 1.0f)
    return 1.0f;
  return v;
}

void ApplyAudioSettings() {
  MasterVolume = Clamp01(MasterVolume);
  BgmVolume = Clamp01(BgmVolume);
  SfxVolume = Clamp01(SfxVolume);
  float effBgm = isPausing ? 0.0f : (MasterVolume * BgmVolume);
  float effSfx = isPausing ? 0.0f : (MasterVolume * SfxVolume);
  if (music.frameCount > 0)
    SetMusicVolume(music, effBgm);
  if (BtnClickSfx.frameCount > 0)
    SetSoundVolume(BtnClickSfx, effSfx);
}

void SaveSettings() {
  _mkdir(SaveDir);
  char path[600];
  snprintf(path, sizeof(path), "%s/settings.txt", SaveDir);
  FILE *f = fopen(path, "w");
  if (!f)
    return;
  fprintf(f, "CARO_SETTINGS_V1\n");
  fprintf(f, "%d %d %.3f %.3f %.3f\n", Language, isPausing, MasterVolume,
          BgmVolume, SfxVolume);
  fclose(f);
}

void LoadSettings() {
  char path[600];
  snprintf(path, sizeof(path), "%s/settings.txt", SaveDir);
  FILE *f = fopen(path, "r");
  if (!f)
    return;
  char header[32] = {0};
  int lang = 0, paused = 0;
  float mv = 1.0f, bv = 1.0f, sv = 1.0f;
  if (fscanf(f, "%31s", header) == 1 &&
      strcmp(header, "CARO_SETTINGS_V1") == 0 &&
      fscanf(f, "%d %d %f %f %f", &lang, &paused, &mv, &bv, &sv) == 5) {
    Language = (lang == 1) ? 1 : 0;
    isPausing = (paused == 1) ? 1 : 0;
    MasterVolume = Clamp01(mv);
    BgmVolume = Clamp01(bv);
    SfxVolume = Clamp01(sv);
  }
  fclose(f);
}

void PlayButtonClick() {
  if (!isPausing && BtnClickSfx.frameCount > 0 &&
      (MasterVolume * SfxVolume) > 0.001f)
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

int CheckWinnerEx(int *si, int *sj, int *ei, int *ej) {
  const int dx[4] = {0, 1, 1, 1};
  const int dy[4] = {1, 0, 1, -1};

  for (int p = 1; p <= 2; ++p) {
    for (int i = 1; i <= 10; ++i) {
      for (int j = 1; j <= 10; ++j) {
        if (StateGrid[i][j] != p)
          continue;
        for (int d = 0; d < 4; ++d) {
          int endI = i + dx[d] * 4;
          int endJ = j + dy[d] * 4;
          if (endI < 1 || endI > 10 || endJ < 1 || endJ > 10)
            continue;
          bool ok = true;
          for (int k = 1; k <= 4; ++k) {
            if (StateGrid[i + dx[d] * k][j + dy[d] * k] != p) {
              ok = false;
              break;
            }
          }
          if (ok) {
            if (si)
              *si = i;
            if (sj)
              *sj = j;
            if (ei)
              *ei = endI;
            if (ej)
              *ej = endJ;
            return p;
          }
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

int CheckWinner() { return CheckWinnerEx(NULL, NULL, NULL, NULL); }

bool HasBoardMoves() {
  for (int i = 1; i <= 10; ++i)
    for (int j = 1; j <= 10; ++j)
      if (StateGrid[i][j] != 0)
        return true;
  return false;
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
    LastMoveI = bestR;
    LastMoveJ = bestC;
    CurrPlayer = 1;
    int res = CheckWinnerEx(&WinStartI, &WinStartJ, &WinEndI, &WinEndJ);
    if (res != 0) {
      IsPlayingGame = false;
      GameState = res;
      HasWinLine = (res == 1 || res == 2);
    }
  }
}

// ---------- Unlimited Save & Load System ----------

static void StripNewline(char *s) {
  size_t len = strlen(s);
  while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
    s[--len] = '\0';
  }
}

static void TrimWhitespace(const char *src, char *dst, size_t dstSize) {
  if (!src || dstSize == 0) {
    if (dstSize > 0)
      dst[0] = '\0';
    return;
  }
  while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n')
    src++;
  size_t len = strlen(src);
  while (len > 0 && (src[len - 1] == ' ' || src[len - 1] == '\t' ||
                     src[len - 1] == '\r' || src[len - 1] == '\n'))
    len--;
  if (len >= dstSize)
    len = dstSize - 1;
  memcpy(dst, src, len);
  dst[len] = '\0';
}

static void FormatTimeString(time_t t, char *buf, size_t bufSize) {
  struct tm *tmInfo = localtime(&t);
  if (tmInfo)
    strftime(buf, bufSize, "%d/%m/%Y %H:%M", tmInfo);
  else
    snprintf(buf, bufSize, "--");
}

static void FormatSaveDisplayLabel(const SaveSlotData *info, char *out,
                                   size_t outSize, bool includeTime) {
  char defaultTitle[128];
  if (info->gameMode == 0) {
    snprintf(defaultTitle, sizeof(defaultTitle), "PvP | %s vs %s",
             GetCharName(info->p1Char), GetCharName(info->p2Char));
  } else {
    snprintf(defaultTitle, sizeof(defaultTitle), "PvE (%s) | %s",
             GetDifficultyName(info->aiDifficulty), GetCharName(info->p1Char));
  }

  if (info->saveName[0] != '\0') {
    char modeTag[48];
    if (info->gameMode == 0)
      snprintf(modeTag, sizeof(modeTag), "PvP");
    else
      snprintf(modeTag, sizeof(modeTag), "PvE %s",
               GetDifficultyName(info->aiDifficulty));

    if (includeTime && info->timestamp[0] != '\0')
      snprintf(out, outSize, "%s (%s) - %s", info->saveName, modeTag,
               info->timestamp);
    else
      snprintf(out, outSize, "%s (%s)", info->saveName, modeTag);
  } else {
    if (includeTime && info->timestamp[0] != '\0')
      snprintf(out, outSize, "%s - %s", defaultTitle, info->timestamp);
    else
      snprintf(out, outSize, "%s", defaultTitle);
  }
}

bool ReadSaveFile(const char *path, SaveSlotData *out) {
  memset(out, 0, sizeof(*out));
  FILE *f = fopen(path, "r");
  if (!f)
    return false;

  char header[32] = {0};
  if (!fgets(header, sizeof(header), f)) {
    fclose(f);
    return false;
  }
  StripNewline(header);

  if (strcmp(header, "CARO_SAVE_V2") == 0) {
    if (!fgets(out->saveName, sizeof(out->saveName), f)) {
      fclose(f);
      return false;
    }
    StripNewline(out->saveName);

    if (!fgets(out->timestamp, sizeof(out->timestamp), f)) {
      fclose(f);
      return false;
    }
    StripNewline(out->timestamp);

    if (fscanf(f, "%d %d %d %d %d %d %d %d %d", &out->gameMode,
               &out->aiDifficulty, &out->currPlayer, &out->p1Char, &out->p2Char,
               &out->isPlaying, &out->gameState, &out->lastMoveI,
               &out->lastMoveJ) != 9) {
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
  } else if (strcmp(header, "CARO_SAVE_V1") == 0) {
    out->saveName[0] = '\0';
    long mt = GetFileModTime(path);
    FormatTimeString((time_t)mt, out->timestamp, sizeof(out->timestamp));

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
    out->lastMoveI = -1;
    out->lastMoveJ = -1;
    if (fscanf(f, "%d %d", &out->lastMoveI, &out->lastMoveJ) != 2) {
      out->lastMoveI = -1;
      out->lastMoveJ = -1;
    }
  } else {
    fclose(f);
    return false;
  }

  fclose(f);
  snprintf(out->filePath, sizeof(out->filePath), "%s", path);
  out->modTime = GetFileModTime(path);
  out->exists = true;
  return true;
}

void RefreshSaveList() {
  SaveCount = 0;
  if (!DirectoryExists(SaveDir))
    return;

  FilePathList files = LoadDirectoryFiles(SaveDir);
  for (unsigned int i = 0; i < files.count && SaveCount < MAX_SAVES; ++i) {
    const char *p = files.paths[i];
    const char *ext = GetFileExtension(p);
    if (!ext || strcmp(ext, ".txt") != 0)
      continue;
    const char *fname = GetFileName(p);
    if (fname && strcmp(fname, "settings.txt") == 0)
      continue;

    SaveSlotData item;
    if (ReadSaveFile(p, &item)) {
      SaveList[SaveCount++] = item;
    }
  }
  UnloadDirectoryFiles(files);

  // Sort newest first by modification time (fallback: filename descending)
  for (int i = 1; i < SaveCount; ++i) {
    SaveSlotData key = SaveList[i];
    int k = i - 1;
    while (k >= 0 &&
           (SaveList[k].modTime < key.modTime ||
            (SaveList[k].modTime == key.modTime &&
             strcmp(SaveList[k].filePath, key.filePath) < 0))) {
      SaveList[k + 1] = SaveList[k];
      k--;
    }
    SaveList[k + 1] = key;
  }
}

bool WriteSaveFile(const char *path, const char *customName) {
  _mkdir(SaveDir);
  FILE *f = fopen(path, "w");
  if (!f)
    return false;

  char cleanName[64];
  TrimWhitespace(customName, cleanName, sizeof(cleanName));

  char timeBuf[32];
  FormatTimeString(time(NULL), timeBuf, sizeof(timeBuf));

  fprintf(f, "CARO_SAVE_V2\n");
  fprintf(f, "%s\n", cleanName);
  fprintf(f, "%s\n", timeBuf);
  fprintf(f, "%d %d %d %d %d %d %d %d %d\n", GameMode, AiDifficulty, CurrPlayer,
          P1Char, P2Char, IsPlayingGame ? 1 : 0, GameState, LastMoveI,
          LastMoveJ);
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      fprintf(f, "%d%c", StateGrid[i][j], (j == 10) ? '\n' : ' ');
    }
  }
  fclose(f);
  RefreshSaveList();
  return true;
}

bool SaveAsNew(const char *customName) {
  _mkdir(SaveDir);
  time_t now = time(NULL);
  struct tm *tmInfo = localtime(&now);
  char stamp[32] = "00000000_000000";
  if (tmInfo)
    strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", tmInfo);

  char path[600];
  snprintf(path, sizeof(path), "%s/save_%s.txt", SaveDir, stamp);
  int suffix = 1;
  while (FileExists(path) && suffix < 1000) {
    snprintf(path, sizeof(path), "%s/save_%s_%d.txt", SaveDir, stamp, suffix++);
  }
  return WriteSaveFile(path, customName);
}

bool LoadFromSaveData(const SaveSlotData *data) {
  if (!data || !data->exists)
    return false;

  GameMode = data->gameMode;
  AiDifficulty = data->aiDifficulty;
  CurrPlayer = data->currPlayer;
  P1Char = data->p1Char;
  P2Char = data->p2Char;
  IsPlayingGame = (data->isPlaying != 0);
  GameState = data->gameState;
  for (int i = 1; i <= 10; ++i)
    for (int j = 1; j <= 10; ++j)
      StateGrid[i][j] = data->grid[i][j];

  LastMoveI = data->lastMoveI;
  LastMoveJ = data->lastMoveJ;
  HasWinLine = false;
  if (GameState == 1 || GameState == 2) {
    int w = CheckWinnerEx(&WinStartI, &WinStartJ, &WinEndI, &WinEndJ);
    HasWinLine = (w == 1 || w == 2);
  }

  ShowSaveModal = false;
  ExitAfterSave = false;
  ConfirmModal = 0;
  DeleteConfirmIdx = -1;
  AiThinkFrames = 0;
  AppState = 2;
  return true;
}

void OpenSaveModal(bool exitAfter) {
  ExitAfterSave = exitAfter;
  SaveNameInput[0] = '\0';
  SaveNameFocused = true;
  SaveListPage = 0;
  BlinkFrames = 0;
  RefreshSaveList();
  ShowSaveModal = true;
}

static void HandleSaveNameTextInput() {
  if (!SaveNameFocused)
    return;

  int key = GetCharPressed();
  while (key > 0) {
    if (key >= 32 && key != 127) {
      int utf8Len = 0;
      const char *utf8 = CodepointToUTF8(key, &utf8Len);
      size_t curLen = strlen(SaveNameInput);
      if (utf8 && utf8Len > 0 && curLen + (size_t)utf8Len < 42) {
        memcpy(SaveNameInput + curLen, utf8, (size_t)utf8Len);
        SaveNameInput[curLen + (size_t)utf8Len] = '\0';
      }
    }
    key = GetCharPressed();
  }

  if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
    size_t len = strlen(SaveNameInput);
    if (len > 0) {
      // Remove one full UTF-8 character from the end
      size_t idx = len - 1;
      while (idx > 0 && ((unsigned char)SaveNameInput[idx] & 0xC0) == 0x80)
        idx--;
      SaveNameInput[idx] = '\0';
    }
  }
}

// ---------- Board & Status Display ----------

void DrawWinLineOverlay() {
  if (!HasWinLine)
    return;

  Vector2 p1 = {70.0f + 60.0f * WinStartI, 70.0f + 60.0f * WinStartJ};
  Vector2 p2 = {70.0f + 60.0f * WinEndI, 70.0f + 60.0f * WinEndJ};

  float vx = p2.x - p1.x;
  float vy = p2.y - p1.y;
  float len = sqrtf(vx * vx + vy * vy);
  if (len > 0.001f) {
    float ux = vx / len;
    float uy = vy / len;
    float ext = 16.0f;
    p1.x -= ux * ext;
    p1.y -= uy * ext;
    p2.x += ux * ext;
    p2.y += uy * ext;
  }

  Color coreColor = (GameState == 1) ? (Color){230, 41, 55, 255}
                                     : (Color){0, 121, 241, 255};
  Color shadowColor = Fade(BLACK, 0.45f);

  // Outer dark shadow
  DrawLineEx(p1, p2, 14.0f, shadowColor);
  DrawCircleV(p1, 7.0f, shadowColor);
  DrawCircleV(p2, 7.0f, shadowColor);

  // Crisp white outline
  DrawLineEx(p1, p2, 10.0f, WHITE);
  DrawCircleV(p1, 5.0f, WHITE);
  DrawCircleV(p2, 5.0f, WHITE);

  // Bold winner-colored core line
  DrawLineEx(p1, p2, 6.0f, coreColor);
  DrawCircleV(p1, 3.0f, coreColor);
  DrawCircleV(p2, 3.0f, coreColor);
}

void DisplayBoardContent() {
  // 1. Highlight the 5 winning cells (underneath pieces)
  if (HasWinLine) {
    int stepI = (WinEndI - WinStartI) / 4;
    int stepJ = (WinEndJ - WinStartJ) / 4;
    Color winCellBg = (GameState == 1) ? Fade(RED, 0.22f)
                                       : Fade(SKYBLUE, 0.30f);
    for (int k = 0; k < 5; ++k) {
      int ci = WinStartI + stepI * k;
      int cj = WinStartJ + stepJ * k;
      DrawRectangle(40 + 60 * ci + 2, 40 + 60 * cj + 2, 56, 56, winCellBg);
      DrawRectangleLinesEx(
          (Rectangle){40.0f + 60.0f * ci + 2.0f, 40.0f + 60.0f * cj + 2.0f,
                      56.0f, 56.0f},
          2.5f, GOLD);
    }
  }

  // 2. Highlight the last played cell (underneath its piece)
  if (LastMoveI >= 1 && LastMoveI <= 10 && LastMoveJ >= 1 && LastMoveJ <= 10 &&
      StateGrid[LastMoveI][LastMoveJ] != 0) {
    DrawRectangle(40 + 60 * LastMoveI + 2, 40 + 60 * LastMoveJ + 2, 56, 56,
                  Fade(GOLD, 0.30f));
    DrawRectangleLinesEx((Rectangle){40.0f + 60.0f * LastMoveI + 2.0f,
                                     40.0f + 60.0f * LastMoveJ + 2.0f, 56.0f,
                                     56.0f},
                         3.0f, ORANGE);
  }

  // 3. Draw all pieces
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j)
      DisplayGridContent(i, j);
  }

  // 4. Draw winning 5-in-a-row line on top of pieces
  DrawWinLineOverlay();

  if (ShowSaveModal || ConfirmModal != 0)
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
        if (!StateGrid[i][j]) {
          DrawRectangle(40 + 60 * i + 1, 40 + 60 * j + 1, 58, 58,
                        Fade(LIGHTGRAY, 0.65f));
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !StateGrid[i][j]) {
          StateGrid[i][j] = CurrPlayer;
          LastMoveI = i;
          LastMoveJ = j;
          CurrPlayer ^= 3;
          DisplayGridContent(i, j);
          AiThinkFrames = 0;

          int res = CheckWinnerEx(&WinStartI, &WinStartJ, &WinEndI, &WinEndJ);
          if (res != 0) {
            IsPlayingGame = false;
            GameState = res;
            HasWinLine = (res == 1 || res == 2);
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
  LastMoveI = -1;
  LastMoveJ = -1;
  HasWinLine = false;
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
    LoadListPage = 0;
    DeleteConfirmIdx = -1;
    RefreshSaveList();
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

  if (ToastFrames > 0) {
    ToastFrames--;
    DrawRectangleRounded((Rectangle){210.0f, 20.0f, 380.0f, 38.0f}, 0.3f, 6,
                         Fade(DARKGREEN, 0.92f));
    DrawGameTextCentered(ToastMessage, 400.0f, 39.0f, 360.0f, 24.0f, WHITE);
  }
}

void PlayingGame() {
  if (GameBgTex.id != 0)
    DrawTexture(GameBgTex, 0, 0, WHITE);

  bool modalOpen = ShowSaveModal || (ConfirmModal != 0);

  // Top bar buttons (enabled even mid-game; confirm if moves were played)
  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 0, 170, 50, 10, 10,
                     modalOpen);
  if (CheckCursorOnRect(0.0f, 0.0f, 170.0f, 50.0f) && !modalOpen &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    if (IsPlayingGame && HasBoardMoves()) {
      ConfirmModal = 1;
    } else {
      IsPlayingGame = false;
      AppState = 1;
    }
  }

  ButtonProcessingEx(L("Restart", "Chơi lại"), 170, 0, 310, 50, 10, 10,
                     modalOpen);
  if (CheckCursorOnRect(170.0f, 0.0f, 310.0f, 50.0f) && !modalOpen &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    if (IsPlayingGame && HasBoardMoves()) {
      ConfirmModal = 2;
    } else {
      ResetBoard();
      IsPlayingGame = true;
      GameState = 0;
      CurrPlayer = 1;
      AiThinkFrames = 0;
    }
  }

  // Save button is enabled even during an active match
  ButtonProcessingEx(L("Save", "Lưu"), 315, 0, 445, 50, 10, 10, modalOpen);
  if (CheckCursorOnRect(315.0f, 0.0f, 445.0f, 50.0f) && !modalOpen &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    OpenSaveModal(false);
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

  // Save Game Modal Overlay (Unlimited Saves + Custom Name + Overwrite)
  if (ShowSaveModal) {
    BlinkFrames++;
    HandleSaveNameTextInput();

    DrawRectangle(0, 0, ScreenWidth, ScreenHeight, Fade(BLACK, 0.58f));
    DrawRectangleRounded((Rectangle){100.0f, 110.0f, 600.0f, 580.0f}, 0.05f, 8,
                         Fade(WHITE, 0.97f));
    DrawRectangleRoundedLinesEx((Rectangle){100.0f, 110.0f, 600.0f, 580.0f},
                                0.05f, 8, 3.0f, GOLD);

    DrawGameTextCentered(
        ExitAfterSave ? L("Save & Exit to Menu", "Lưu & Thoát về Menu")
                      : L("Save Game", "Lưu ván chơi"),
        400.0f, 150.0f, 560.0f, 34.0f, DARKBLUE);

    // Custom save name input field
    DrawGameText(L("Save name (leave empty for default):",
                   "Tên ván lưu (để trống dùng tên mặc định):"),
                 130.0f, 182.0f, 20.0f, DARKGRAY);

    Rectangle inputRect = {130.0f, 208.0f, 490.0f, 44.0f};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      SaveNameFocused = CheckCursorOnRect(inputRect.x, inputRect.y,
                                          inputRect.x + inputRect.width,
                                          inputRect.y + inputRect.height);
    }
    DrawRectangleRounded(inputRect, 0.15f, 6, (Color){248, 250, 253, 255});
    DrawRectangleRoundedLinesEx(inputRect, 0.15f, 6,
                                SaveNameFocused ? 2.5f : 1.5f,
                                SaveNameFocused ? ORANGE : GRAY);

    if (SaveNameInput[0] != '\0') {
      char displayBuf[80];
      bool showCaret = SaveNameFocused && ((BlinkFrames / 15) % 2 == 0);
      snprintf(displayBuf, sizeof(displayBuf), "%s%s", SaveNameInput,
               showCaret ? "|" : "");
      DrawGameText(displayBuf, inputRect.x + 12.0f, inputRect.y + 10.0f, 24.0f,
                   BLACK);
    } else {
      const char *ph =
          L("Enter custom name...", "Nhập tên ván chơi...");
      DrawGameText(ph, inputRect.x + 12.0f, inputRect.y + 10.0f, 22.0f, GRAY);
      if (SaveNameFocused && ((BlinkFrames / 15) % 2 == 0)) {
        DrawRectangle((int)(inputRect.x + 10.0f), (int)(inputRect.y + 9.0f), 2,
                      26, ORANGE);
      }
    }

    // Clear text button ("X")
    ButtonProcessingEx("X", 626, 208, 670, 252, 10, 8, SaveNameInput[0] == '\0');
    if (SaveNameInput[0] != '\0' &&
        CheckCursorOnRect(626.0f, 208.0f, 670.0f, 252.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      SaveNameInput[0] = '\0';
      SaveNameFocused = true;
    }

    // Primary button: Save as New (or press Enter)
    const char *saveNewLabel =
        ExitAfterSave ? L("Save New & Exit", "Lưu mới & Thoát")
                      : L("Save as New", "Lưu ván mới");
    ButtonProcessingEx(saveNewLabel, 130, 264, 670, 314, 20, 10, false);
    bool triggerSaveNew =
        (CheckCursorOnRect(130.0f, 264.0f, 670.0f, 314.0f) &&
         IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
        (SaveNameFocused && IsKeyPressed(KEY_ENTER));
    if (triggerSaveNew) {
      PlayButtonClick();
      if (SaveAsNew(SaveNameInput)) {
        snprintf(ToastMessage, sizeof(ToastMessage), "%s",
                 L("Game saved!", "Đã lưu ván chơi!"));
        ToastFrames = 75;
        ShowSaveModal = false;
        if (ExitAfterSave) {
          ExitAfterSave = false;
          IsPlayingGame = false;
          AppState = 1;
        }
      } else {
        snprintf(ToastMessage, sizeof(ToastMessage), "%s",
                 L("Failed to save!", "Lưu thất bại!"));
        ToastFrames = 75;
      }
    }

    // Overwrite existing saves section (3 per page + wheel/buttons)
    DrawGameText(L("Or click an existing save to overwrite:",
                   "Hoặc chọn ván cũ bên dưới để ghi đè:"),
                 130.0f, 328.0f, 20.0f, DARKGRAY);

    const int perPage = 3;
    int totalPages = (SaveCount > 0) ? ((SaveCount + perPage - 1) / perPage) : 1;
    if (SaveListPage >= totalPages)
      SaveListPage = totalPages - 1;
    if (SaveListPage < 0)
      SaveListPage = 0;

    float wheel = GetMouseWheelMove();
    if (wheel < 0.0f && SaveListPage + 1 < totalPages)
      SaveListPage++;
    else if (wheel > 0.0f && SaveListPage > 0)
      SaveListPage--;

    if (SaveCount == 0) {
      DrawGameTextCentered(L("No existing saves yet.", "Chưa có ván lưu nào."),
                           400.0f, 445.0f, 520.0f, 24.0f, GRAY);
    } else {
      int startIdx = SaveListPage * perPage;
      for (int row = 0; row < perPage; ++row) {
        int idx = startIdx + row;
        if (idx >= SaveCount)
          break;
        char label[180];
        FormatSaveDisplayLabel(&SaveList[idx], label, sizeof(label), true);
        int y1 = 356 + row * 62;
        ButtonProcessingEx(label, 130, y1, 670, y1 + 52, 12, 8, false);
        if (CheckCursorOnRect(130.0f, (float)y1, 670.0f, (float)(y1 + 52)) &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
          PlayButtonClick();
          const char *nameToUse = (SaveNameInput[0] != '\0')
                                      ? SaveNameInput
                                      : SaveList[idx].saveName;
          if (WriteSaveFile(SaveList[idx].filePath, nameToUse)) {
            snprintf(ToastMessage, sizeof(ToastMessage), "%s",
                     L("Save overwritten!", "Đã ghi đè ván lưu!"));
            ToastFrames = 75;
            ShowSaveModal = false;
            if (ExitAfterSave) {
              ExitAfterSave = false;
              IsPlayingGame = false;
              AppState = 1;
            }
          } else {
            snprintf(ToastMessage, sizeof(ToastMessage), "%s",
                     L("Failed to save!", "Lưu thất bại!"));
            ToastFrames = 75;
          }
        }
      }
    }

    // Pagination bar for overwrite list
    if (totalPages > 1) {
      ButtonProcessingEx("<", 275, 550, 335, 588, 10, 6, SaveListPage <= 0);
      if (SaveListPage > 0 &&
          CheckCursorOnRect(275.0f, 550.0f, 335.0f, 588.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        SaveListPage--;
      }

      char pageBuf[32];
      snprintf(pageBuf, sizeof(pageBuf), "%d / %d", SaveListPage + 1,
               totalPages);
      DrawGameTextCentered(pageBuf, 400.0f, 569.0f, 110.0f, 22.0f, DARKBLUE);

      ButtonProcessingEx(">", 465, 550, 525, 588, 10, 6,
                         SaveListPage + 1 >= totalPages);
      if (SaveListPage + 1 < totalPages &&
          CheckCursorOnRect(465.0f, 550.0f, 525.0f, 588.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        SaveListPage++;
      }
    }

    // Bottom modal actions
    if (ExitAfterSave) {
      ButtonProcessingEx(L("Cancel", "Hủy"), 280, 610, 520, 662, 10, 10, false);
      if (CheckCursorOnRect(280.0f, 610.0f, 520.0f, 662.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ShowSaveModal = false;
        ExitAfterSave = false;
      }
    } else {
      ButtonProcessingEx(L("Main menu", "Menu chính"), 150, 610, 375, 662, 10,
                         10, false);
      if (CheckCursorOnRect(150.0f, 610.0f, 375.0f, 662.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ShowSaveModal = false;
        ExitAfterSave = false;
        IsPlayingGame = false;
        AppState = 1;
      }

      ButtonProcessingEx(L("Resume", "Tiếp tục"), 425, 610, 650, 662, 10, 10,
                         false);
      if (CheckCursorOnRect(425.0f, 610.0f, 650.0f, 662.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ShowSaveModal = false;
        ExitAfterSave = false;
      }
    }
  }

  // Confirmation Modal Overlay (Exit mid-game / Restart mid-game)
  if (ConfirmModal != 0) {
    DrawRectangle(0, 0, ScreenWidth, ScreenHeight, Fade(BLACK, 0.55f));
    DrawRectangleRounded((Rectangle){150.0f, 250.0f, 500.0f, 270.0f}, 0.06f, 8,
                         Fade(WHITE, 0.96f));
    DrawRectangleRoundedLinesEx((Rectangle){150.0f, 250.0f, 500.0f, 270.0f},
                                0.06f, 8, 3.0f, GOLD);

    if (ConfirmModal == 1) {
      DrawGameTextCentered(L("Exit current match?", "Thoát ván hiện tại?"),
                           400.0f, 305.0f, 460.0f, 36.0f, DARKBLUE);
      DrawGameTextCentered(
          L("Unsaved progress will be lost.",
            "Tiến trình chưa lưu sẽ bị mất."),
          400.0f, 355.0f, 460.0f, 24.0f, DARKGRAY);

      // 3 buttons: Save first | Exit | Cancel
      ButtonProcessingEx(L("Save first", "Lưu trước"), 175, 420, 325, 476, 10,
                         10, false);
      if (CheckCursorOnRect(175.0f, 420.0f, 325.0f, 476.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ConfirmModal = 0;
        OpenSaveModal(true);
      }

      ButtonProcessingEx(L("Exit", "Thoát"), 340, 420, 465, 476, 10, 10, false);
      if (CheckCursorOnRect(340.0f, 420.0f, 465.0f, 476.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ConfirmModal = 0;
        IsPlayingGame = false;
        AppState = 1;
      }

      ButtonProcessingEx(L("Cancel", "Hủy"), 480, 420, 625, 476, 10, 10, false);
      if (CheckCursorOnRect(480.0f, 420.0f, 625.0f, 476.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ConfirmModal = 0;
      }
    } else if (ConfirmModal == 2) {
      DrawGameTextCentered(L("Restart current match?", "Chơi lại từ đầu?"),
                           400.0f, 305.0f, 460.0f, 36.0f, DARKBLUE);
      DrawGameTextCentered(
          L("The current board will be cleared.",
            "Bàn cờ hiện tại sẽ được xóa trắng."),
          400.0f, 355.0f, 460.0f, 24.0f, DARKGRAY);

      // 2 buttons: Restart | Cancel
      ButtonProcessingEx(L("Restart", "Chơi lại"), 195, 420, 385, 476, 10, 10,
                         false);
      if (CheckCursorOnRect(195.0f, 420.0f, 385.0f, 476.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ConfirmModal = 0;
        ResetBoard();
        IsPlayingGame = true;
        GameState = 0;
        CurrPlayer = 1;
        AiThinkFrames = 0;
      }

      ButtonProcessingEx(L("Cancel", "Hủy"), 415, 420, 605, 476, 10, 10, false);
      if (CheckCursorOnRect(415.0f, 420.0f, 605.0f, 476.0f) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        ConfirmModal = 0;
      }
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

  DrawRectangleRounded((Rectangle){70.0f, 260.0f, 660.0f, 465.0f}, 0.05f, 8,
                       Fade(WHITE, 0.93f));
  DrawRectangleRoundedLinesEx((Rectangle){70.0f, 260.0f, 660.0f, 465.0f}, 0.05f,
                              8, 3.0f, GOLD);

  char headerBuf[96];
  snprintf(headerBuf, sizeof(headerBuf), "%s (%d)",
           L("Load Saved Game", "Tải ván chơi đã lưu"), SaveCount);
  DrawGameTextCentered(headerBuf, 400.0f, 298.0f, 620.0f, 34.0f, DARKBLUE);

  bool confirmOpen = (DeleteConfirmIdx >= 0 && DeleteConfirmIdx < SaveCount);
  const int perPage = 4;
  int totalPages = (SaveCount > 0) ? ((SaveCount + perPage - 1) / perPage) : 1;
  if (LoadListPage >= totalPages)
    LoadListPage = totalPages - 1;
  if (LoadListPage < 0)
    LoadListPage = 0;

  if (!confirmOpen) {
    float wheel = GetMouseWheelMove();
    if (wheel < 0.0f && LoadListPage + 1 < totalPages)
      LoadListPage++;
    else if (wheel > 0.0f && LoadListPage > 0)
      LoadListPage--;
  }

  if (SaveCount == 0) {
    DrawGameTextCentered(
        L("No saved games yet.", "Chưa có ván chơi nào được lưu."), 400.0f,
        475.0f, 600.0f, 28.0f, GRAY);
  } else {
    int startIdx = LoadListPage * perPage;
    for (int row = 0; row < perPage; ++row) {
      int idx = startIdx + row;
      if (idx >= SaveCount)
        break;
      char label[180];
      FormatSaveDisplayLabel(&SaveList[idx], label, sizeof(label), true);
      int y1 = 335 + row * 74;

      // Load button
      ButtonProcessingEx(label, 98, y1, 610, y1 + 58, 12, 8, confirmOpen);
      if (!confirmOpen &&
          CheckCursorOnRect(98.0f, (float)y1, 610.0f, (float)(y1 + 58)) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        LoadFromSaveData(&SaveList[idx]);
        return;
      }

      // Delete button
      ButtonProcessingEx(L("Del", "Xóa"), 620, y1, 702, y1 + 58, 8, 8,
                         confirmOpen);
      if (!confirmOpen &&
          CheckCursorOnRect(620.0f, (float)y1, 702.0f, (float)(y1 + 58)) &&
          IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlayButtonClick();
        DeleteConfirmIdx = idx;
      }
    }
  }

  // Pagination controls
  if (totalPages > 1) {
    ButtonProcessingEx("<", 275, 650, 335, 695, 10, 8,
                       confirmOpen || LoadListPage <= 0);
    if (!confirmOpen && LoadListPage > 0 &&
        CheckCursorOnRect(275.0f, 650.0f, 335.0f, 695.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      LoadListPage--;
    }

    char pageBuf[32];
    snprintf(pageBuf, sizeof(pageBuf), "%s %d / %d", L("Page", "Trang"),
             LoadListPage + 1, totalPages);
    DrawGameTextCentered(pageBuf, 400.0f, 672.0f, 120.0f, 22.0f, DARKBLUE);

    ButtonProcessingEx(">", 465, 650, 525, 695, 10, 8,
                       confirmOpen || LoadListPage + 1 >= totalPages);
    if (!confirmOpen && LoadListPage + 1 < totalPages &&
        CheckCursorOnRect(465.0f, 650.0f, 525.0f, 695.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      LoadListPage++;
    }
  }

  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 750, 170, 800, 10, 10,
                     confirmOpen);
  if (!confirmOpen && CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    AppState = 1;
  }

  // Delete confirmation modal
  if (confirmOpen) {
    DrawRectangle(0, 0, ScreenWidth, ScreenHeight, Fade(BLACK, 0.55f));
    DrawRectangleRounded((Rectangle){160.0f, 270.0f, 480.0f, 240.0f}, 0.06f, 8,
                         Fade(WHITE, 0.97f));
    DrawRectangleRoundedLinesEx((Rectangle){160.0f, 270.0f, 480.0f, 240.0f},
                                0.06f, 8, 3.0f, RED);

    DrawGameTextCentered(L("Delete saved game?", "Xóa ván đã lưu này?"), 400.0f,
                         322.0f, 440.0f, 34.0f, MAROON);

    char itemLabel[180];
    FormatSaveDisplayLabel(&SaveList[DeleteConfirmIdx], itemLabel,
                           sizeof(itemLabel), false);
    DrawGameTextCentered(itemLabel, 400.0f, 372.0f, 440.0f, 22.0f, DARKGRAY);

    ButtonProcessingEx(L("Delete", "Xóa"), 200, 425, 380, 480, 10, 10, false);
    if (CheckCursorOnRect(200.0f, 425.0f, 380.0f, 480.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      remove(SaveList[DeleteConfirmIdx].filePath);
      DeleteConfirmIdx = -1;
      RefreshSaveList();
    }

    ButtonProcessingEx(L("Cancel", "Hủy"), 420, 425, 600, 480, 10, 10, false);
    if (CheckCursorOnRect(420.0f, 425.0f, 600.0f, 480.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      PlayButtonClick();
      DeleteConfirmIdx = -1;
    }
  }
}

static bool DrawVolumeSlider(int sliderId, const char *label, float centerY,
                             float *value, bool highlightMaster) {
  float labelX = 135.0f;
  float trackX = 320.0f;
  float trackW = 265.0f;
  float trackH = 12.0f;
  float trackY = centerY - trackH * 0.5f;

  // Label
  DrawGameText(label, labelX, centerY - 13.0f, 24.0f,
               highlightMaster ? DARKBLUE : BLACK);

  // Hit detection & drag handling
  bool hovered = CheckCursorOnRect(trackX - 12.0f, centerY - 18.0f,
                                   trackX + trackW + 12.0f, centerY + 18.0f);
  if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    ActiveSlider = sliderId;

  bool released = false;
  if (ActiveSlider == sliderId) {
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
      float newVal = Clamp01((MousePosition.x - trackX) / trackW);
      *value = newVal;
      if (sliderId == 1 && isPausing && newVal > 0.01f) {
        isPausing = 0;
        ResumeMusicStream(music);
      }
      ApplyAudioSettings();
    } else {
      ActiveSlider = 0;
      SaveSettings();
      released = true;
    }
  }

  float v = Clamp01(*value);
  Color fillCol =
      isPausing ? GRAY : (highlightMaster ? ORANGE : (Color){45, 165, 235, 255});
  Color knobCol =
      isPausing ? LIGHTGRAY : (highlightMaster ? GOLD : SKYBLUE);

  // Track background
  DrawRectangleRounded((Rectangle){trackX, trackY, trackW, trackH}, 0.5f, 6,
                       (Color){215, 222, 230, 255});
  // Filled portion
  if (v > 0.001f) {
    float fillW = trackW * v;
    if (fillW < trackH)
      fillW = trackH;
    DrawRectangleRounded((Rectangle){trackX, trackY, fillW, trackH}, 0.5f, 6,
                         fillCol);
  }
  DrawRectangleRoundedLinesEx((Rectangle){trackX, trackY, trackW, trackH}, 0.5f,
                              6, 1.5f, DARKGRAY);

  // Knob
  float knobX = trackX + trackW * v;
  float knobR = (ActiveSlider == sliderId || hovered) ? 13.0f : 11.0f;
  DrawCircleV((Vector2){knobX, centerY}, knobR, WHITE);
  DrawCircleV((Vector2){knobX, centerY}, knobR - 2.5f, knobCol);
  DrawCircleLines((int)knobX, (int)centerY, knobR, DARKGRAY);

  // Percentage label
  char pct[16];
  snprintf(pct, sizeof(pct), "%d%%", (int)(v * 100.0f + 0.5f));
  DrawGameTextCentered(pct, 632.0f, centerY, 70.0f, 22.0f,
                       isPausing ? GRAY : BLACK);

  return released;
}

void ShowSettings() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){110.0f, 255.0f, 580.0f, 445.0f}, 0.06f, 8,
                       Fade(WHITE, 0.93f));
  DrawRectangleRoundedLinesEx((Rectangle){110.0f, 255.0f, 580.0f, 445.0f},
                              0.06f, 8, 3.0f, GOLD);

  DrawGameTextCentered(L("Settings", "Cài đặt"), 400.0f, 288.0f, 520.0f, 34.0f,
                       DARKBLUE);

  // Row 1: Audio ON/OFF
  DrawRectangle(135, 322, 175, 44, Fade(WHITE, 0.95f));
  DrawRectangleLines(135, 322, 175, 44, BLACK);
  DrawGameTextCentered(L("Audio", "Âm thanh"), 222.5f, 344.0f, 160.0f, 26.0f,
                       BLACK);

  if (isPausing) {
    ButtonProcessingEx(L("OFF", "TẮT"), 340, 322, 540, 366, 20, 8, false);
    if (CheckCursorOnRect(340.0f, 322.0f, 540.0f, 366.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      isPausing = 0;
      if (MasterVolume <= 0.01f)
        MasterVolume = 0.7f;
      ApplyAudioSettings();
      ResumeMusicStream(music);
      SaveSettings();
      PlayButtonClick();
    }
  } else {
    ButtonProcessingEx(L("ON", "BẬT"), 340, 322, 540, 366, 30, 8, false);
    if (CheckCursorOnRect(340.0f, 322.0f, 540.0f, 366.0f) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      isPausing = 1;
      ApplyAudioSettings();
      PauseMusicStream(music);
      SaveSettings();
    }
  }

  // Row 2: Master Volume (controls both BGM & SFX, positioned above both)
  if (DrawVolumeSlider(1, L("Master", "Âm lượng chung"), 408.0f, &MasterVolume,
                       true)) {
    PlayButtonClick();
  }

  // Row 3: BGM Volume
  DrawVolumeSlider(2, L("Music (BGM)", "Nhạc nền"), 466.0f, &BgmVolume, false);

  // Row 4: SFX Volume
  if (DrawVolumeSlider(3, L("Effects (SFX)", "Hiệu ứng"), 524.0f, &SfxVolume,
                       false)) {
    PlayButtonClick();
  }

  // Row 5: Language (EN / VI)
  DrawRectangle(135, 572, 175, 46, Fade(WHITE, 0.95f));
  DrawRectangleLines(135, 572, 175, 46, BLACK);
  DrawGameTextCentered(L("Language", "Ngôn ngữ"), 222.5f, 595.0f, 160.0f, 26.0f,
                       BLACK);

  ButtonProcessingEx((Language == 0) ? "English" : "Tiếng Việt", 340, 572, 540,
                     618, 20, 8, false);
  if (CheckCursorOnRect(340.0f, 572.0f, 540.0f, 618.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    Language ^= 1;
    SaveSettings();
  }

  DrawGameTextCentered(
      L("Settings are saved automatically.", "Cài đặt được tự động lưu."),
      400.0f, 662.0f, 540.0f, 20.0f, DARKGRAY);

  ButtonProcessingEx(L("Main menu", "Menu chính"), 0, 750, 170, 800, 10, 10,
                     false);
  if (CheckCursorOnRect(0.0f, 750.0f, 170.0f, 800.0f) &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    PlayButtonClick();
    ActiveSlider = 0;
    AppState = 1;
  }
}

void ShowCredit() {
  if (MenuBgTex.id != 0)
    DrawTexture(MenuBgTex, 0, 0, WHITE);

  DrawRectangleRounded((Rectangle){80.0f, 260.0f, 640.0f, 470.0f}, 0.06f, 8,
                       Fade(WHITE, 0.94f));
  DrawRectangleRoundedLinesEx((Rectangle){80.0f, 260.0f, 640.0f, 470.0f},
                              0.06f, 8, 3.0f, GOLD);

  DrawGameTextCentered(L("MrBest $1000 Caro", "Caro Giải Thưởng $1000 MrBest"),
                       400.0f, 296.0f, 600.0f, 32.0f, DARKBLUE);
  DrawGameTextCentered(
      L("Course: Programming Fundamentals  |  Advisor: Truong Toan Thinh",
        "Môn: Cơ sở lập trình  |  GVHD: Trương Toàn Thịnh"),
      400.0f, 338.0f, 600.0f, 22.0f, BLACK);
  DrawGameTextCentered(
      L("Group 02 (K26) - Faculty of Information Technology",
        "Nhóm 02 (K26) - Khoa Công nghệ Thông tin"),
      400.0f, 374.0f, 600.0f, 23.0f, DARKBLUE);
  DrawGameTextCentered(L("VNUHCM - University of Science",
                         "Trường ĐH Khoa học Tự nhiên, ĐHQG-HCM"),
                       400.0f, 406.0f, 600.0f, 22.0f, DARKGRAY);

  DrawLine(130, 432, 670, 432, Fade(GOLD, 0.7f));

  DrawGameTextCentered(L("Team Members", "Thành viên thực hiện"), 400.0f,
                       456.0f, 560.0f, 24.0f, DARKBLUE);

  static const char *Members[5] = {"Phạm Nguyên Khải", "Đào Trọng Phú",
                                   "Nguyễn Gia Bảo", "Đoàn Gia Huy",
                                   "Đỗ Văn Thức"};
  for (int i = 0; i < 5; ++i) {
    DrawGameTextCentered(Members[i], 400.0f, 488.0f + i * 28.0f, 560.0f, 23.0f,
                         BLACK);
  }

  DrawLine(130, 630, 670, 630, Fade(GOLD, 0.7f));

  DrawGameTextCentered(L("Built with C & Raylib", "Phát triển bằng C & Raylib"),
                       400.0f, 658.0f, 560.0f, 21.0f, DARKGRAY);
  DrawGameTextCentered(
      L("Music: Mario Paint (ueotan)", "Nhạc nền: Mario Paint (ueotan)"),
      400.0f, 688.0f, 560.0f, 20.0f, GRAY);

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
        ConfirmModal = 0;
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
          ConfirmModal = 0;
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
  MasterVolume = 1.0f;
  BgmVolume = 1.0f;
  SfxVolume = 1.0f;
  ActiveSlider = 0;
  LoadSettings();
  ApplyAudioSettings();
  if (isPausing)
    PauseMusicStream(music);
  GameMode = 0;
  AiDifficulty = 1;
  P1Char = 0;
  P2Char = 3;
  CharSelectStep = 0;
  AiThinkFrames = 0;
  ShowSaveModal = false;
  ExitAfterSave = false;
  SaveNameInput[0] = '\0';
  SaveNameFocused = false;
  SaveListPage = 0;
  LoadListPage = 0;
  DeleteConfirmIdx = -1;
  BlinkFrames = 0;
  SaveCount = 0;
  ConfirmModal = 0;
  ToastFrames = 0;
  LastMoveI = -1;
  LastMoveJ = -1;
  HasWinLine = false;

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
