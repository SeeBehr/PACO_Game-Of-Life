#include "../GameOfLife/GameStateMaster.h"
#include "../GameOfLife/GameStateWorker.h"
#include "../GameOfLife/Render.h"
#include "../GameOfLife/mpi_func.h"
#include "../GameOfLife/cuda_func.h"

#include <iostream>
#include <fstream>
#include <sys/stat.h>
#include <mpi.h>

int main(int argc, char **argv)
{
      MPI_Init(&argc, &argv);

      require_cuda_gpu_or_exit();
      int rank;
      callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
      int num_procs;
      callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs));
      int master_rank = num_procs - 1;
      if (rank == master_rank)
      {
            // Define simulation parameters
            // number of rows
            constexpr std::uint32_t height = 512;
            // number of columns
            constexpr std::uint32_t width = 1028;
            // size of each cell in pixels
            constexpr std::uint32_t pixel_size = 1;
            // refresh rate in milliseconds
            constexpr std::uint32_t refresh_rate = 500;
            // probability of a cell being alive at start (0-100)
            constexpr std::uint32_t alive_prob = 30;
            // scaling factor for window size
            std::uint32_t multiply = 1;

            std::uint32_t num_proc_w = 1;
            std::uint32_t num_proc_h = 1;
            for (std::uint32_t test_num_proc_h = 1; test_num_proc_h <= num_procs / 2; test_num_proc_h++)
            {
#ifdef VERBOSE_DEBUG
                  std::cout << "Trying test_num_proc_h = " << test_num_proc_h << std::endl;
#endif
                  if (num_procs % test_num_proc_h == 0)
                  {
                        num_proc_h = test_num_proc_h;
                        num_proc_w = num_procs / num_proc_h;
#ifdef VERBOSE_DEBUG
                        std::cout << "Found factor: " << num_proc_h << std::endl;
                        std::cout << "Corresponding num_proc_w = " << num_proc_w << std::endl;
#endif
                        if (num_proc_w <= num_proc_h)
                        {
#ifdef VERBOSE_DEBUG
                              std::cout << "Using num_proc_h = " << num_proc_h << ", num_proc_w = " << num_proc_w << std::endl;
#endif
                              break;
                        }
                  }
            }
#ifdef VERBOSE_DEBUG
            std::cout << "Determined num_proc_h = " << num_proc_h << ", num_proc_w = " << num_proc_w << std::endl;
#endif
            if (num_proc_h * num_proc_w != num_procs)
            {
                  std::cerr << "Number of processes must be factorizable into two integer factors." << std::endl;
                  MPI_Abort(MPI_COMM_WORLD, 1);
                  MPI_Finalize();
                  exit(1);
            }
#ifdef VERBOSE_DEBUG
            std::cout << "Using " << num_proc_h << " processes in height and " << num_proc_w << " processes in width." << std::endl;
            std::cout << "Master process is running." << std::endl;
#endif

            Render render(&argc, argv);
            struct stat buffer;
            GameStateMaster *game;
            if (argc > 1 && (stat(argv[1], &buffer) == 0))
            {
                  std::fstream in(argv[1], std::ios::in);
                  in.exceptions(std::fstream::failbit | std::fstream::badbit);
                  game = new GameStateMaster(num_proc_h, num_proc_w, pixel_size, refresh_rate, true, render, in);
            }
            else
                  game = new GameStateMaster(height * multiply, width * multiply, num_proc_h, num_proc_w, pixel_size, refresh_rate, alive_prob, true, render);
            game->init_workers();
            game->register_at_renderer();
            render.start();
            // while (true)
            // {
            //       game->next_generation();
            // }
      }
      else
      {
            GameStateWorker worker;
            worker.init();
            while (true)
            {
                  worker.next_generation();
            }
      }
      MPI_Finalize();
      return 0;
}