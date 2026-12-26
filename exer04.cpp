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

const std::string csvFilename = "exer04_elevmap04.csv";

const std::array<char, 5> charDictionary = {
 //   0,   1,   2,   3,   4
    'Q', '.', 'f', 'h', 'M'
};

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

std::vector<std::vector<double>> getCovarianceMatrix(double sigma, double L){
    std::vector<std::vector<double>> covarianceMatrix(400, std::vector<double>(400, 0.0));
    std::pair<int, int> loc1;
    std::pair<int, int> loc2;
    for (int r1 = 0; r1 < 20; r1++){
        for (int c1 = 0; c1 < 20; c1++){
            loc1 = std::make_pair(r1, c1);
            for (int r2 = 0; r2 < 20; r2++){
                for (int c2 = 0; c2 < 20; c2++){
                    loc2 = std::make_pair(r2, c2);
                    covarianceMatrix[r1 * 20 + c1][r2 * 20 + c2] = getCovariance(loc1, loc2, sigma, L);
                }
            }
        }
    }
    return covarianceMatrix;
}

std::vector<std::vector<double>> getCovarianceMatrixAdjusted(const std::vector<std::vector<double>>& covarianceMatrix, double eps){
    std::vector<std::vector<double>> covarianceMatrixAdjusted = covarianceMatrix;
    for (int r = 0; r < 400; r++){
        covarianceMatrixAdjusted[r][r] = covarianceMatrix[r][r] + eps;
    
    }
    return covarianceMatrixAdjusted;
}

std::vector<std::vector<double>> getCholeskyFactor(const std::vector<std::vector<double>>& covarianceMatrix){
    std::vector<std::vector<double>> choleskyFactor(400, std::vector<double>(400, 0.0));
    double sum1 = 0.0, sum2 = 0.0;
    for (int j = 0; j < 400; j++){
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
        for (int i = 0; i < 400; i++){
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
std::array<double, 400> getZ(){
    std::array<double, 400> Z{};
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> distribution(0.0, 1.0); // (mean, standard deviation)
    for (int i = 0; i < 400; i++){
        Z[i] = distribution(gen); 
    }
    return Z;
}

std::array<double, 400> getX(double mu, const std::vector<std::vector<double>>& choleskyFactor, std::array<double, 400> Z){
    std::array<double, 400> X{};
    double sum = 0;
    for (int i = 0; i < 400; i++){
        for (int j = 0; j < 400; j++){
            sum = sum + choleskyFactor[i][j] * Z[j];
        }
        X[i] = mu + sum;
        sum = 0;
    }
    return X;
}

std::array<std::array<double, 20>, 20> getElevationMap(std::array<double, 400> X){
    std::array<std::array<double, 20>, 20> elevationMap{};
    for(int i = 0; i < 400; i++){
        elevationMap[i / 20][i % 20] = X[i];
    }
    return elevationMap;
}

std::array<std::array<double, 20>, 20> getLeveledElevationMap(std::array<std::array<double, 20>, 20> elevationMap){
    std::array<std::array<double, 20>, 20> leveledElevationMap;
    double minimumElevation = elevationMap[0][0];
    double deltaE;
    for (int r = 0; r < 20; r++){
        for(int c = 0; c < 20; c++){
            if(minimumElevation > elevationMap[r][c]){
                minimumElevation = elevationMap[r][c];
            }
        }
    }
    deltaE = 0 - minimumElevation;
    for (int r = 0; r < 20; r++){
        for(int c = 0; c < 20; c++){
            leveledElevationMap[r][c] = elevationMap[r][c] + deltaE;
        }
    }
    return leveledElevationMap;
}

void exportElevationMap(const std::array<std::array<double, 20>, 20>& elevationMap) {
    std::ofstream outputFile(csvFilename);

    for (int r = 0; r < 20; r++) {
        for (int c = 0; c < 20; c++) {
            outputFile << elevationMap[r][c];

            if (c < 19) {
                outputFile << ",";
            }
        }
        outputFile << "\n";
    }

    outputFile.close();
}

void print2dDoubleArray(std::array<std::array<double, 20>, 20> array2D) {
    for (int r = 0; r < 20; r++){
        for (int c = 0; c < 20; c++){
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

    std::vector<std::vector<double>> covarianceMatrix = getCovarianceMatrix(sigma, L);    
    std::vector<std::vector<double>> covarianceMatrixAdjusted = getCovarianceMatrixAdjusted(covarianceMatrix, 0.04);    
    std::vector<std::vector<double>> choleskyFactor = getCholeskyFactor(covarianceMatrixAdjusted);
    std::array<double, 400> Z = getZ();
    std::array<double, 400> X = getX(mu, choleskyFactor, Z);
    std::array<std::array<double, 20>, 20> elevationMap = getElevationMap(X);
    std::array<std::array<double, 20>, 20> leveledElevationMap = getLeveledElevationMap(elevationMap);
    print2dDoubleArray(leveledElevationMap);
    exportElevationMap(leveledElevationMap);

    return 0;
}