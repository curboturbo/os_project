#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <cstring>
#include "server.h"
#include <memory>
#include <set>

#define CONTROL_FILE "server_control.dat"
#define ROOM_FILE_PREFIX "room_"

ServerControl* ctrl;
std::set<std::string> rooms;


//ДОПИСАТЬ ЛОГИКУ УДАЛЕНИЯ КОМАНТЫ И ОЧИСТКУ КЭША
// ВОЗМОЖНО ЛУЧШЕ СТРУКТУРИРОВАТЬ КОД


RoomMemory* create_game(const std::string& name, const char* login) {
    std::string filename = ROOM_FILE_PREFIX + name + ".dat";
    int fd = open(filename.c_str(), O_RDWR | O_CREAT, 0666);
    ftruncate(fd, sizeof(RoomMemory));

    RoomMemory* room = (RoomMemory*) mmap(nullptr, sizeof(RoomMemory),
                                          PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);

    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&room->mutex, &attr);

    sem_init(&room->sem_player[0], 1, 0);
    sem_init(&room->sem_player[1], 1, 0);

    strcpy(room->login[0], login);
    room->connected[0] = true;
    room->connected[1] = false;
    room->game_started = false;
    room->game_finished = false;
    room->current_turn = 0;
    room->winner = -1;

    rooms.insert(name);
    return room;
}

void init_server(){
    int fd = open(CONTROL_FILE, O_RDWR | O_CREAT, 0666);
    ftruncate(fd, sizeof(ServerControl));
    ctrl = (ServerControl*) mmap(NULL, sizeof(ServerControl),
                                 PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);

    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&ctrl->mutex, &attr);
    sem_init(&ctrl->create_new_thread, 1, 0);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        ctrl->clients[i].used = false;
        sem_init(&ctrl->clients[i].sem_request, 1, 0);
        sem_init(&ctrl->clients[i].sem_response, 1, 0);
    }
    std::cout<<"Server was started, wait for 32 users\n"<<std::endl;
}

void* client_thread(void* arg) {
    int id = *(int*)arg;
    ClientCommand& user = ctrl->clients[id];
    while(1){
        sem_wait(&user.sem_request);
        if (user.used == false){break;}
        
        if (strncmp(user.command, "CREATE ", 7) == 0){
            std::string room_name = std::string(user.command + 7);
            auto new_game = create_game(room_name,user.login);
            strcpy(user.response,"Game was created");
            sem_post(&user.sem_response);
            std::cout<<"Game was created\n"<<std::endl;
        }
    else if (strncmp(user.command, "JOIN ", 5) == 0) {
        std::string room_name = std::string(user.command + 5);
        pthread_mutex_lock(&ctrl->mutex);
        if (rooms.find(room_name) == rooms.end()) {
            pthread_mutex_unlock(&ctrl->mutex);
            strcpy(user.response, "Game was not found");
            sem_post(&user.sem_response);
            continue;
        }
        pthread_mutex_unlock(&ctrl->mutex);

        std::string filename = ROOM_FILE_PREFIX + room_name + ".dat";
        int fd = open(filename.c_str(), O_RDWR, 0666);
        if (fd == -1) {
            strcpy(user.response, "Game was not found");
            sem_post(&user.sem_response);
            continue;
        }
        RoomMemory* game = (RoomMemory*) mmap(nullptr, sizeof(RoomMemory),
                                          PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (game == MAP_FAILED) {
            close(fd);
            strcpy(user.response, "Game was not found");
            sem_post(&user.sem_response);
            continue;
        }
        close(fd);
        pthread_mutex_lock(&game->mutex);
        if (game->connected[1]) {
            strcpy(user.response, "Game is full");
        } else {
            game->connected[1] = true;
            game->game_started = true;
            strcpy(game->login[1], user.login);
            strcpy(user.response, "You were added to room");
        }
        pthread_mutex_unlock(&game->mutex);
        sem_post(&user.sem_response);
        }
    else if (strncmp(user.command, "MOVE ", 5) == 0) {
        char room_name[32];
        int x, y;
        sscanf(user.command, "MOVE %31s %d,%d", room_name, &x, &y);
        std::string filename = ROOM_FILE_PREFIX + std::string(room_name) + ".dat";
        int fd = open(filename.c_str(), O_RDWR, 0666);
        RoomMemory* game = (RoomMemory*) mmap(nullptr, sizeof(RoomMemory),
                                     PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        int player = (strcmp(user.login, game->login[0]) == 0) ? 0 : 1;
        pthread_mutex_lock(&game->mutex);
        game->x = x;
        game->y = y;
        game->current_turn = 1 - player;
        sem_post(&game->sem_player[1 - player]);
        pthread_mutex_unlock(&game->mutex);
        strcpy(user.response, "Move accepted");
        sem_post(&user.sem_response);
        }

    else if (strncmp(user.command,"DESTROY ",7)==0){
        char destroy_room[32];
        sscanf(user.command, "DESTROY %31s", destroy_room);
        std::string filename = ROOM_FILE_PREFIX + std::string(destroy_room) + ".dat";
        unlink(filename.c_str());
        rooms.erase(filename);
        sem_post(&user.sem_response);
        
    }
    else {
            strcpy(user.response, "ERROR: unknown command");
            sem_post(&user.sem_response);
        }

    }
    delete (int*)arg;
    std::cout<<"User "<<user.login<<"exit "<<std::endl;
    return nullptr;
}



// при создании юзера уведомляем сервер об этом через семафор, создаем на сервере новый поток
// для конкретного пользователя, который параллельно будет обрабатывать его команды
int main(){
    init_server();
    while (true){
        sem_wait(&ctrl->create_new_thread);
        int id = ctrl->last_connected;
        pthread_mutex_lock(&ctrl->mutex);
        ctrl->clients[id].started = true;
        pthread_t tid;
        int *arg = new int(id);
        pthread_create(&tid, nullptr, client_thread, arg);
        pthread_detach(tid);
        pthread_mutex_unlock(&ctrl->mutex);
    }
}