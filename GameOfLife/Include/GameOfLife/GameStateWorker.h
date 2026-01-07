#pragma once
#include "GameState.h"
class GameStateWorker : public GameState
{
private:
  unsigned char *board;
  unsigned char *new_board;
  int rank;
  void first_generation();

public:
  void init();
  GameStateWorker() = default;
  GameStateWorker &operator=(const GameStateWorker &) = default;
  void next_generation() override;
};