#include <iostream>
#include <string>
#include <array>
#include <stdexcept>
#include <random>
#include <cstddef>
#include <utility>

// Current issue to address: right now the adjacent probabilities are 
// calculated while laying down a batch. The probability weights for 
// a new batch should be calculated from one initial snapshot instead.

const std::array<char, 5> charDictionary = {
 //   0,   1,   2,   3,   4
    'Q', '.', 'f', 'h', 'M'
};
const std::array<int, 9> mtnBatch2Probs = {
  //0, 1,  2,  3,  4,  5,  6,  7,  8  
    0, 15, 35, 55, 65, 65, 65, 65, 65
};
const std::array<int, 9> hllBatch2Probs = {
  //0, 1,  2,  3,  4,  5,  6,  7,  8  
    0, 15, 25, 35, 10, 10, 10, 10, 10
};
const std::array<int, 9> frtBatch2Probs = {
  //0, 1,  2,  3,  4,  5,  6,  7,  8  
    0, 38, 44, 58, 66, 72, 75, 78, 84
};
const std::array<int, 9> hllBatch3Probs = {
  //0, 1,  2,  3,  4,  5,  6,  7,  8  
    0, 8, 12, 20, 40, 60, 60, 60, 60
};

int genRandomNumber(int l_bound, int u_bound){
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(l_bound, u_bound);
    return distrib(gen);
};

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

    int getAdjacent(int charID, int loc_r, int loc_c){
        std::array<std::pair<int, int>, 8> adjPositions = {{ {-1, 1}, {0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0} }}; 
        std::pair<int, int> currAdjPos;
        int adjacentArray[8];
        int theCharID;
        int equivalentIDcount = 0;
        for (int i = 0; i < 8; i++){
            currAdjPos = adjPositions[i];
            try {
                theCharID = tilemap.at(loc_r + currAdjPos.first).at(loc_c + currAdjPos.second).getCharID();
                adjacentArray[i] = theCharID;
            }
            catch (const std::out_of_range& e) {
                theCharID = -1;
                adjacentArray[i] = theCharID;
            }
        }
        for(int i = 0; i < 8; i++){
            if(adjacentArray[i] == charID){
                equivalentIDcount++;
            }
        }
        return equivalentIDcount;
    }

    void setRandomTilemap() {
        int intlProbMtn = 4;
        int intlProbHll = 3;
        int intlProbFrst = 8;
        int intlProbTwn = 1;
        int intlProbMtnIndx = 0 + intlProbMtn;
        int intlProbHllIndx = intlProbMtnIndx + intlProbHll;
        int intlProbFrstIndx = intlProbHllIndx + intlProbFrst;
        int intlProbTwnIndx = intlProbFrstIndx + intlProbTwn;
        int ran;
        // batch 1: lay down seed mountains, towns, forests, and hills
        for (int r = 0; r < 20; r++){
            for (int c = 0; c < 20; c++){
                tilemap[r][c] = Tile(1, r, c);
                ran = genRandomNumber(0, 100);
                if(ran < intlProbMtnIndx){
                    tilemap[r][c] = Tile(4, r, c);
                }
                else if(ran < intlProbHllIndx){
                    tilemap[r][c] = Tile(3, r, c);
                }
                else if(ran < intlProbFrstIndx){
                    tilemap[r][c] = Tile(2, r, c);
                }
                else if(ran < intlProbTwnIndx){
                    tilemap[r][c] = Tile(0, r, c);
                }
            }
        }
        // mtn batch 2: lay down second batch of mountains
        for (int r = 0; r < 20; r++){
            for (int c = 0; c < 20; c++){
                if (tilemap[r][c].getCharID() == 1){
                    int adjMtns = getAdjacent(4, r, c);
                    int prob = mtnBatch2Probs[adjMtns];
                    int ran = genRandomNumber(0, 100);
                    if(ran < prob){
                        tilemap[r][c] = Tile(4, r, c);
                    }
                }
            }
        }
        // hll batch 2: lay down batch of hills adjacent to hills
        for (int r = 0; r < 20; r++){
            for (int c = 0; c < 20; c++){
                if (tilemap[r][c].getCharID() == 1){
                    int adjHlls = getAdjacent(3, r, c);
                    int prob = hllBatch2Probs[adjHlls];
                    int ran = genRandomNumber(0, 100);
                    if(ran < prob){
                        tilemap[r][c] = Tile(3, r, c);
                    }
                }
            }
        }
        // hll batch 3: lay down batch of hills adjacent to mountains
        for (int r = 0; r < 20; r++){
            for (int c = 0; c < 20; c++){
                if (tilemap[r][c].getCharID() == 1){
                    int adjMtns = getAdjacent(4, r, c);
                    int prob = hllBatch3Probs[adjMtns];
                    int ran = genRandomNumber(0, 100);
                    if(ran < prob){
                        tilemap[r][c] = Tile(3, r, c);
                    }
                }
            }
        }
        // frst batch 2: lay down batch of forests adjacent to forests
        for (int r = 0; r < 20; r++){
            for (int c = 0; c < 20; c++){
                if (tilemap[r][c].getCharID() == 1){
                    int adjFrts = getAdjacent(2, r, c);
                    int prob = frtBatch2Probs[adjFrts];
                    int ran = genRandomNumber(0, 100);
                    if(ran < prob){
                        tilemap[r][c] = Tile(2, r, c);
                    }
                }
            }
        }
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
    Map gameMap;
    gameMap.setRandomTilemap();
    gameMap.printTilemap();

    return 0;
}