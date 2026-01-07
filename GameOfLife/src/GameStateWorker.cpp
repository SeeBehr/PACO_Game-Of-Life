#include "../Include/GameOfLife/GameStateWorker.h"
#include "../Include/GameOfLife/GameState.h"
#include "../Include/GameOfLife/mpi_func.h"

void GameStateWorker::init()
{
  callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
  int num_procs;
  callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs));
  int master_rank = num_procs - 1;
  generation = 0;
  int *dim = new int[2];
#ifdef VERBOSE_DEBUG
  std::cout << "(" << rank << ") Worker process with rank " << rank << " is running." << std::endl;
  std::cout << "(" << rank << ") Waiting for dim data from master process..." << std::endl;
#endif
  callMPI(MPI_Recv(dim, 2, MPI_UINT32_T, master_rank, 0, MPI_COMM_WORLD, MPI_STATUSES_IGNORE));
  rows = dim[0];
  cols = dim[1];
  board = (unsigned char *)malloc(rows * cols * sizeof(unsigned char));
  new_board = (unsigned char *)malloc((rows - 2) * (cols - 2) * sizeof(unsigned char));
#ifdef VERBOSE_DEBUG
  std::cout << "(" << rank << ") Received dim: " << rows << " x " << cols << std::endl;
#endif
}

void GameStateWorker::first_generation()
{
  int num_procs;
  callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs));
  int master_rank = num_procs - 1;
#ifdef VERBOSE_DEBUG
  std::cout << "(" << rank << ") Receiving board snipped data from master process..." << std::endl;
#endif
  callMPI(MPI_Recv(board, rows * cols, MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
#ifdef VERBOSE_DEBUG
  std::cout << "(" << rank << ") received: " << rows << "x" << cols << std::endl;
  // for (int i = 0; i < rows; ++i)
  // {
  //   std::cout << "(" << rank << ") ";
  //   for (int j = 0; j < cols; ++j)
  //   {
  //     std::cout << board[i * cols + j] << " ";
  //   }
  //   std::cout << std::endl;
  // }
#endif
}

void GameStateWorker::next_generation()
{
  int num_procs;
  callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs));
  int master_rank = num_procs - 1;

  if (generation == 0)
  {
    first_generation();
  }
  else
  {
    uint32_t recv_size = cols * 2 + (rows - 2) * 2;
    unsigned char *recv = (unsigned char *)malloc(recv_size * sizeof(unsigned char));
#ifdef VERBOSE_DEBUG
    std::cout << "(" << rank << ") Receiving border data from master process..." << std::endl;
    std::cout << "(" << rank << ") expecting border data size (hxw): " << recv_size << std::endl;
#endif
    callMPI(MPI_Recv(recv, recv_size, MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
#ifdef VERBOSE_DEBUG
    std::cout << "(" << rank << ") received border data(hxw): " << rows << " x " << cols << std::endl;
    std::cout << "(" << rank << ") Updating border rows and columns..." << std::endl;
    std::cout << "(" << rank << ") New first row data: ";
    for (uint32_t c = 0; c < cols; ++c)
    {
      std::cout << static_cast<int>(recv[c]) << " ";
    }
    std::cout << std::endl;
    std::cout << "(" << rank << ") Print center data for verification: " << std::endl;
    for (uint32_t r = 1; r < rows - 1; ++r)
    {
      std::cout << "(" << rank << ") ";
      for (uint32_t c = 1; c < cols - 1; ++c)
      {
        std::cout << static_cast<int>(board[r * cols + c]) << " ";
      }
      std::cout << std::endl;
    }
#endif
    // new first row
    memcpy(&board[0], &recv[0], cols * sizeof(unsigned char));
    // new last row
    memcpy(&board[cols * (rows - 1) + 1], &recv[cols + (rows - 2) * 2 + 1], cols * sizeof(unsigned char));
    // new first column
    for (uint32_t r = 1; r < rows - 1; ++r)
    {
      board[r * cols] = recv[cols + (r - 1) * 2];
    }
    // new last column
    for (uint32_t r = 1; r < rows - 1; ++r)
    {
      board[r * cols + (cols - 1)] = recv[cols + (r - 1) * 2 + 1];
    }
    free(recv);
  }

  calculate_snipped(new_board, board, rows, cols);

  // copy interior back into board
  for (uint32_t r = 1; r < rows - 1; ++r)
  {
    memcpy(&board[r * cols + 1], &new_board[(r - 1) * (cols - 2)], (cols - 2) * sizeof(unsigned char));
  }

#ifdef VERBOSE_DEBUG
  std::cout << "(" << rank << ") sent dim: " << rows - 2 << " x " << cols - 2 << std::endl;
  std::cout << "(" << rank << ") Sending new board snipped data to master process..." << std::endl;
#endif
  MPI_Request request;
  callMPI(MPI_Isend(new_board, (rows - 2) * (cols - 2), MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, &request));
  callMPI(MPI_Waitall(1, &request, MPI_STATUS_IGNORE));
  barrier();
#ifdef VERBOSE_DEBUG
  std::cout << "(" << rank << ") Barrier Process: " << rank << std::endl;
#endif
  generation++;
}