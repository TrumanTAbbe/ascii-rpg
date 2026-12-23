#include <iostream>
#include <string>
#include <array>
#include <cstddef>

char mtn = 'M';
char pln = 'p';
char frt = 'f';

char biome[3][3] = {
    {mtn, pln, frt},
    {pln, frt, mtn},
    {frt, mtn, pln}
};

template <size_t rows, size_t cols>
void printBiome(char (&biome)[rows][cols]) {
    std::cout << rows;
    std::cout << cols << "\n";
    for (int r = 0; r < rows; r++){
        for (int c = 0; c < cols; c++){
            std::cout << biome[r][c] << " ";
        }
        std::cout << "\n";
    }
}

int main() {
    printBiome(biome);
    return 0;
}