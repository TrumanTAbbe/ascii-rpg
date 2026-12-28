#include <iostream>
#include <string>
#include <array>
#include <stdexcept>
#include <random>
#include <cstddef>
#include <utility>
#include <cmath>
#include <vector>
#include <fstream>

// The tilemap has layers. The first layer is an elevation layer. We will 
// generate this using Gaussian Random Fields (GRF). 

// First, I will set the correlation length L to 3 and generate an elevation 
// map (exer04_elevmap01.csv).

// Second, I will set the correlation length L to 4 and standard deviation to 
// 2500 (exer04_elevmap02.csv).

// Third, I will return to L=3 and sigma=3000 and generate two more elevMaps
// (exer04_elevmap03.csv, exer04_elevmap04.csv)

const std::string csvFilename = "exer04_elevmap08.csv";

const std::array<char, 5> charDictionary = {
 //   0,   1,   2,   3,   4
    'Q', '.', 'f', 'h', 'M'
};

// const int size_in = 30; // width and length of the elevation map square
const double mu = 3000; // mean elevation
const double sigma = 3000; // standard deviation
const double L = 3; // correlation length

double getDistance(std::pair<int, int> loc_i, std::pair<int, int> loc_j){
    double f1 = loc_j.first - loc_i.first;
    double f2 = loc_j.second - loc_i.second;
    double d = std::sqrt(f1 * f1 + f2 * f2);
    return d;
}

double getCovariance(std::pair<int, int> loc_i, std::pair<int, int> loc_j, double sigma, double L){
    double d = getDistance(loc_i, loc_j);
    double innerArg = (d*d / (2.0 * L*L));
    double K = sigma*sigma * std::exp(-innerArg);
    return K;
}

std::vector<std::vector<double>> getCovarianceMatrix(int size, double sigma, double L){ // size is size_in
    int total = size * size;
    std::vector<std::vector<double>> covarianceMatrix(total, std::vector<double>(total, 0.0));
    std::pair<int, int> loc1;
    std::pair<int, int> loc2;
    for (int r1 = 0; r1 < size; r1++){
        for (int c1 = 0; c1 < size; c1++){
            loc1 = std::make_pair(r1, c1);
            for (int r2 = 0; r2 < size; r2++){
                for (int c2 = 0; c2 < size; c2++){
                    loc2 = std::make_pair(r2, c2);
                    covarianceMatrix[r1 * size + c1][r2 * size + c2] = getCovariance(loc1, loc2, sigma, L);
                }
            }
        }
    }
    return covarianceMatrix;
}

std::vector<std::vector<double>> getCovarianceMatrixAdjusted(const std::vector<std::vector<double>>& covarianceMatrix, double eps){
    int total = covarianceMatrix.size();
    std::vector<std::vector<double>> covarianceMatrixAdjusted = covarianceMatrix;
    for (int r = 0; r < total; r++){
        covarianceMatrixAdjusted[r][r] = covarianceMatrix[r][r] + eps;
    
    }
    return covarianceMatrixAdjusted;
}

std::vector<std::vector<double>> getCholeskyFactor(const std::vector<std::vector<double>>& covarianceMatrix){
    int total = covarianceMatrix.size(); // this is size_in * size_in
    std::vector<std::vector<double>> choleskyFactor(total, std::vector<double>(total, 0.0));
    double sum1 = 0.0, sum2 = 0.0;
    for (int j = 0; j < total; j++){
        for (int k1 = 0; k1 < j; k1++){
            sum1 = sum1 + choleskyFactor[j][k1] * choleskyFactor[j][k1];
        }
        // test:
        //if (covarianceMatrix[j][j] - sum1 < 0){
        //    std::cout << "Negative diagonal at j = " << j
        //              << ": " << covarianceMatrix[j][j] - sum1 << "\n";
        //}
        choleskyFactor[j][j] = std::sqrt(covarianceMatrix[j][j] - sum1); 
        sum1 = 0.0;
        for (int i = 0; i < total; i++){
            if(i > j){
                for (int k2 = 0; k2 < j; k2++){
                    sum2 = sum2 + choleskyFactor[i][k2] * choleskyFactor[j][k2];
                }
                choleskyFactor[i][j] = (covarianceMatrix[i][j] - sum2) / choleskyFactor[j][j];
                sum2 = 0.0;
            }
            else if(i < j){
                choleskyFactor[i][j] = 0;
            }
        }
    }
    return choleskyFactor;
}

// Vector of 400 independent standard normal random variables
std::vector<double> getZ(int size){ // this should be size_in
    int total = size*size;
    std::vector<double> Z(total);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> distribution(0.0, 1.0); // (mean, standard deviation)
    for (int i = 0; i < total; i++){
        Z[i] = distribution(gen); 
    }
    return Z;
}

std::vector<double> getX(double mu, const std::vector<std::vector<double>>& choleskyFactor, std::vector<double> Z){
    int total = choleskyFactor.size();
    std::vector<double> X(total);
    double sum = 0;
    for (int i = 0; i < total; i++){
        for (int j = 0; j < total; j++){
            sum = sum + choleskyFactor[i][j] * Z[j];
        }
        X[i] = mu + sum;
        sum = 0;
    }
    return X;
}

std::vector<std::vector<double>> getElevationMap(std::vector<double> X){
    int total = X.size();
    int size = std::sqrt(total);
    std::vector<std::vector<double>> elevationMap(size, std::vector<double>(size, 0.0));
    for(int i = 0; i < total; i++){
        elevationMap[i / size][i % size] = X[i];
    }
    return elevationMap;
}

std::vector<std::vector<double>> getLeveledElevationMap(std::vector<std::vector<double>> elevationMap){
    int size = elevationMap.size();
    std::vector<std::vector<double>> leveledElevationMap(size, std::vector<double>(size, 0.0));
    double minimumElevation = elevationMap[0][0];
    double deltaE;
    for (int r = 0; r < size; r++){
        for(int c = 0; c < size; c++){
            if(minimumElevation > elevationMap[r][c]){
                minimumElevation = elevationMap[r][c];
            }
        }
    }
    deltaE = 0 - minimumElevation;
    for (int r = 0; r < size; r++){
        for(int c = 0; c < size; c++){
            leveledElevationMap[r][c] = elevationMap[r][c] + deltaE;
        }
    }
    return leveledElevationMap;
}

void exportElevationMap(const std::vector<std::vector<double>>& elevationMap) {
    int size = elevationMap.size();
    std::ofstream outputFile(csvFilename);

    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            outputFile << elevationMap[r][c];

            if (c < size - 1) {
                outputFile << ",";
            }
        }
        outputFile << "\n";
    }

    outputFile.close();
}

void print2dDoubleArray(std::vector<std::vector<double>> array2D) {
    int size = array2D.size();
    for (int r = 0; r < size; r++){
        for (int c = 0; c < size; c++){
            std::cout << std::round(array2D[r][c]) << " ";
        }
        std::cout << "\n";
    }
}

class Tile {
private:
    std::pair<int, int> position;
    char character;
    int charID;

public:
    Tile() {}

    Tile(int id, int r, int c)
        : position{r, c}, charID{id}
    {    
        character = charDictionary[id];
    }

    char getChar() {
        return character;
    }

    int getCharID() {
        return charID;
    }
};

class Map {
private:
    std::string name;
    std::array<std::array<Tile, 20>, 20> tilemap;

public:
    Map(){

    }

    void printTilemap() {
        for (int r = 0; r < 20; r++){
            for (int c = 0; c < 20; c++){
                std::cout << tilemap[r][c].getChar() << " ";
            }
            std::cout << "\n";
        }
    }
};

int main() {
    // Map gameMap;
    // gameMap.printTilemap();
    int size = 50;
    int total = size * size;
    std::vector<std::vector<double>> covarianceMatrix = getCovarianceMatrix(size, sigma, L);    
    std::vector<std::vector<double>> covarianceMatrixAdjusted = getCovarianceMatrixAdjusted(covarianceMatrix, 0.04);    
    std::vector<std::vector<double>> choleskyFactor = getCholeskyFactor(covarianceMatrixAdjusted);
    std::vector<double> Z = getZ(size);
    std::vector<double> X = getX(mu, choleskyFactor, Z);
    std::vector<std::vector<double>> elevationMap = getElevationMap(X);
    std::vector<std::vector<double>> leveledElevationMap = getLeveledElevationMap(elevationMap);
    print2dDoubleArray(leveledElevationMap);
    exportElevationMap(leveledElevationMap);

    return 0;
}