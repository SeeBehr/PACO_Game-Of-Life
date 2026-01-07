#pragma once
#include <vector>

#define TIME_DELTA_SIZE 100
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds
class GameState
{
protected:
  uint32_t rows;
  uint32_t cols;
  long generation;

public:
  static void calculate_snipped(unsigned char *out, unsigned char *board_snipped, uint32_t rows, uint32_t cols);
  virtual void next_generation() = 0;
};