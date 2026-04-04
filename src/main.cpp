#include "mexem/cli.h"

int main(int argc, char* argv[]) {
    moss::mexem::CLI cli;
    return cli.run(argc, argv);
}
