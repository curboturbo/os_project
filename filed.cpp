#include "battle.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
static bool srand_initialized = false;


UserStatistic::UserStatistic():hit(0),lose(0),win(0),miss(0){
}

void UserStatistic::show(){
    std::cout << "=====Statistic player===="<<std::endl;
    std::cout << "Shot = "<<this->hit<<std::endl;
    std::cout << "Miss = "<<this->miss<<std::endl;
    std::cout<<"Lose = "<< this->lose<<std::endl;
    std::cout<<"Win = "<<this->win<<std::endl;
}

Field::Field() :field(10, std::vector<char>(10, '~')),enemy(10, std::vector<char>(10, '~')){
    if (!srand_initialized) {
        std::srand(std::time(0));
        srand_initialized = true;
    }
    createRandomShips(); 
}

bool Field::canPlaceShip(int r, int c, int size, bool horizontal) {
    int r_start = std::max(0, r - 1);
    int r_end = std::min(9, r + 1 + (horizontal ? 0 : size - 1));
    int c_start = std::max(0, c - 1);
    int c_end = std::min(9, c + 1 + (horizontal ? size - 1 : 0));

    for (int i = r_start; i <= r_end; ++i) {
        for (int j = c_start; j <= c_end; ++j) {
            if (i < 0 || i >= 10 || j < 0 || j >= 10) continue;
            if (field[i][j] == '#') {
                return false;
            }
        }
    }
    if (horizontal) {
        if (c + size > 10) return false;
    } else {
        if (r + size > 10) return false;
    }
    
    return true;
}

void Field::createRandomShips() {
    std::vector<int> shipSizes = {4, 3, 3, 2, 2, 1, 1, 1, 1}; 
    for (int size : shipSizes) {
        bool placed = false;
        while (!placed) {
            bool horizontal = std::rand() % 2; 
            int max_r = horizontal ? 10 : 10 - size;
            int max_c = horizontal ? 10 - size : 10;
            int r = std::rand() % max_r;
            int c = std::rand() % max_c;
            if (canPlaceShip(r, c, size, horizontal)) {
                for (int k = 0; k < size; ++k) {
                    if (horizontal) {
                        field[r][c + k] = '#';
                    } else {
                        field[r + k][c] = '#';
                    }
                }
                placed = true;
            }
        }
    }
}


void Field::show() const {
    const int SIZE = 10;
    std::cout << "      YOUR FIELD  ";
    std::cout << "      "; 
    std::cout << "          ENEMY FIELD\n";
    std::cout << "  ";
    for (int j = 0; j < SIZE; ++j) {
        std::cout << (char)('A' + j) << " ";
    }
    std::cout << "   ";
    std::cout << "  ";
    for (int j = 0; j < SIZE; ++j) {
        std::cout << (char)('A' + j) << " ";
    }
    std::cout << "\n";
    for (int i = 0; i < SIZE; ++i) {
        std::cout << i << " "; 
        for (int j = 0; j < SIZE; ++j) {
            std::cout << field[i][j] << " ";
        }
        std::cout << "   ";
        std::cout << i << " "; 
        for (int j = 0; j < SIZE; ++j) {
            std::cout << enemy[i][j] << " ";
        }
        std::cout << "\n";
    }
}

void Field::shot(int x, int y, bool success){
    if (success){
        enemy[x][y] ='X';
    }
    else{
        enemy[x][y] = 'o';
    }
}

bool Field::is_ship(int x, int y){
    if (field[x][y] == '#'){return true;}
    else{return false;}
}

void Field::enemy_shot(int x, int y, bool success){
    if (success){
        field[x][y] = 'X';
    }
    else{field[x][y] = 'o';}
}
