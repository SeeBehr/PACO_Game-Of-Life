#pragma once
#include "GameState.h"
#include "Render.h"
#include <vector>
#include <chrono>

#include <fstream>

class GameStateMaster : public GameState
{
public:
  GameStateMaster() = default;
  GameStateMaster(uint32_t rows, uint32_t cols, uint32_t num_proc_h, uint32_t num_proc_w, uint32_t pixel_size, uint32_t refresh_rate, uint32_t aliveProb, bool circular, Render &render);
  GameStateMaster(uint32_t num_proc_h, uint32_t num_proc_w, uint32_t pixel_size, uint32_t refresh_rate, bool circular, Render &render, std::fstream &in);
  GameStateMaster &operator=(const GameStateMaster &) = default;

  void next_generation() override;
  void process_next_generation();
  void init_workers();
  void mpi_first_generation();
  void mpi_next_generation();

  void register_at_renderer();
  void print_board() const;
  void render_board(int32_t pos_h, int32_t pos_w, std::int32_t show_h, std::int32_t show_w);
  void test_modus(std::string name);
  void save_frame(const std::string filename, int32_t height, int32_t width);

private:
  std::vector<std::vector<unsigned char>> board;
  std::vector<std::vector<unsigned char>> other_board;
  uint32_t num_proc_h;
  uint32_t num_proc_w;
  bool circular;
  Render &render;
  std::vector<TIME_DELTA_DURATION_TYPE> time_delta;
  int pixel_size;
  int refresh_rate;

  void create_board_snipped(int32_t start_row, int32_t end_row, int32_t start_col, int32_t end_col, unsigned char *board_snipped);
  void mpi_recv_generation();

  void initialize_board(std::uint32_t alive_prob);
  void read_board_from_file(std::fstream &in);
  void clear_screen() const;
  void produce_large_spaceship(uint32_t pos_h, uint32_t pos_w);
  void produce_large_spaceship(uint32_t pos_w = 5);
  TIME_DELTA_DURATION_TYPE calculate_avg_time_delta() const;
  void PPM_writer(const std::string &name, uint32_t height, uint32_t width);
};