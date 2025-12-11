#pragma once
#include <vector>

class Field{
public:
    std::vector<std::vector<char>> field;
    std::vector<std::vector<char>> enemy;
    Field();
    void createRandomShips(); 
    bool canPlaceShip(int row, int col, int size, bool horizontal);
    void shot(int i, int j,bool success);
    void enemy_shot(int i, int j,bool success);
    void show() const;
    bool is_ship(int x, int y);
    ~Field(){};
};

class UserStatistic{
public:
    UserStatistic();
    ~UserStatistic(){};
    void show();
    int win;
    int lose;
    int miss;
    int hit ;
};
