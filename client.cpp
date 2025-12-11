#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <cstring>
#include "server.h"
#include "battle.h"
#include "filed.cpp"
#include <memory>


#define CONTROL_FILE "server_control.dat"
#define ROOM_FILE_PREFIX "room_"

ServerControl* ctrl;
RoomMemory* mem;
std::unique_ptr<UserStatistic> statistic = std::make_unique<UserStatistic>();

int my_id;
int player_id = -1;
char room[32];
int in_game = false;

void connect(const char* login){
    int fd = open(CONTROL_FILE, O_RDWR | O_CREAT, 0666);
    ctrl = (ServerControl*) mmap(NULL, sizeof(ServerControl),
                                 PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    int flag = false;
    pthread_mutex_lock(&ctrl->mutex); // заблочили писание в дату
    for (int i = 0;i<MAX_CLIENTS;i++){
        if (ctrl->clients[i].used == false){
            ctrl->clients[i].used = true;
            ctrl->clients[i].started = false;
            strcpy(ctrl->clients[i].login, login);
            flag = true;
            ctrl->last_connected = i;
            my_id = i;
            break;
        }
    } // подлюкчили юзера
    if (flag==false){
        std::cout << "Every socket is busy, please try connect later" << std::endl;
    }
    pthread_mutex_unlock(&ctrl->mutex);
    sem_post(&ctrl->create_new_thread);
    std::cout<<"Connected with [SERVER]\n"<<std::endl;
}

void disconnect(const char* delete_login){
    int fd = open(CONTROL_FILE, O_RDWR,0666);
    ctrl = (ServerControl*)mmap(NULL,sizeof(ServerControl),PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    pthread_mutex_lock(&ctrl->mutex);
    for (int i =0;i<MAX_CLIENTS;i++){
        if (std::string(ctrl->clients[i].login)==std::string(delete_login)){
            ctrl->clients[i].used = false;
            ctrl->clients[i].started = false;
            pthread_mutex_unlock(&ctrl->mutex);
            break;
        }
    }
}


void connect_to_room(const char* login){
    if (in_game == true){
    std::string name = std::string(room);
    std::string filename = ROOM_FILE_PREFIX + name + ".dat";
    int fd = open(filename.c_str(), O_RDWR, 0666);
    mem = (RoomMemory*) mmap(nullptr, sizeof(RoomMemory),
                                          PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (strcmp(mem->login[0], ctrl->clients[my_id].login) == 0){
        player_id = 0;
    }
    else{
        player_id = 1;
        sem_post(&mem->sem_player[1]); 
    }
    }

}

void send_init_command(const std::string& command, const char* room_name = "") {
    ClientCommand& client = ctrl->clients[my_id];
    strcpy(client.command, command.c_str());
    strcpy(client.room_name, room_name);
    sem_post(&client.sem_request);
    sem_wait(&client.sem_response);
    if (strcmp(client.response, "Game is empty") == 0 ||
    strcmp(client.response, "Game was not found") == 0 ||
    strcmp(client.response, "Game is full") == 0){in_game = false;}
    else {in_game = true;}
    std::cout << "[SERVER] " << client.response << std::endl;
}

void send_command(const std::string& command){
    ClientCommand& client = ctrl->clients[my_id];
    strcpy(client.command, command.c_str());
    sem_post(&client.sem_request);
    sem_wait(&client.sem_response);
    if (strcmp(client.response, "Game is empty") == 0 ||
    strcmp(client.response, "Game was not found") == 0 ||
    strcmp(client.response, "Game is full") == 0){in_game = false;}
    else {in_game = true;}
    std::cout << "[SERVER] " << client.response << std::endl;
}

void game_mod(){
    std::unique_ptr<Field> battlefield = std::make_unique<Field>();
    int shot_x = 0;
    int shot_y = 0;
    while(1){
        sem_wait(&mem->sem_player[player_id]);

        if (mem->game_finished==true){
            std::cout<<"You lose game, reference to menu"<<std::endl;
            // disconnect logic
            // add in future
        }

        std::cout << "Enemy shot: " << mem->x << ", " << mem->y << std::endl;
        bool response = battlefield->is_ship(mem->x,mem->y);
        battlefield->enemy_shot(mem->x, mem->y,response);
        battlefield->shot(shot_x,shot_y,mem->success);
        battlefield->show();
        if (mem->success){
            statistic->hit+=1;
            std::cout<<"You hit\n"<<std::endl;
        }
        else{
            statistic->lose++;
            std::cout<<"You didn t hit\n"<<std::endl;
        }
        if (statistic->hit >= 18){
            std::string cmd = "DESTROY " + std::string(room);
            pthread_mutex_lock(&mem->mutex);
            mem->game_finished = true;
            pthread_mutex_unlock(&mem->mutex);
            std::cout << "You won, reference to menu"<<std::endl;
            statistic->win++;
            mem = nullptr;
            player_id=-1;
            break;
            //логика завершения игры, читска памяти отсоединение другого игрока и т.д
        }
        else{
        std::cout<<"Enter coordinates"<<std::endl;
        int x;
        int y;
        std::cin >> x;
        std::cin >> y;
        shot_x = x;
        shot_y = y;
        std::string cmd = "MOVE " + std::string(room) + " " + std::to_string(x) + "," + std::to_string(y);
        pthread_mutex_lock(&mem->mutex);
        mem->success = response;
        pthread_mutex_unlock(&mem->mutex);
        send_command(cmd);
        }
    }
}


int main() {
    char login[32];
    std::cout << "Login: ";
    std::cin >> login;

    connect(login);

    while (true) {
        if (in_game){
            game_mod();
        }
        else{
        std::cout << "CREATE ROOM(1) JOIN(2) QUIT(3) INFO(4)\n ";
        int choice; 
        std::cin >> choice;
        if (choice == 1) {
            std::cout << "Room name: ";
            std::cin >> room;
            std::string cmd = "CREATE " + std::string(room);
            send_init_command(cmd, room);
            connect_to_room(room);
        } 
        else if (choice == 2) {
            std::cout << "Room name: ";
            std::cin >> room;
            std::string cmd = "JOIN " + std::string(room);
            send_init_command(cmd, room);
            if (in_game){connect_to_room(room);}
        }
        else if (choice == 4){
            statistic -> show();
        }
        else if (choice == 3){
            disconnect(login);
            break;
        }
        else{
            std::cout<<"Unknown comand, try again\n"<<std::endl;
        }
    }
    }
    send_init_command("QUIT");
    return 0;
}
