#pragma once
#include <semaphore.h>
#include <pthread.h>
#include <vector>

#define MAX_CLIENTS 32

struct ClientCommand {
    bool used;
    char login[32];
    char room_name[32];
    char command[256];
    char response[256];
    sem_t sem_request;
    sem_t sem_response;
    bool started;
};

struct ServerControl {
    pthread_mutex_t mutex;
    ClientCommand clients[MAX_CLIENTS];
    sem_t create_new_thread;
    int last_connected;
};

struct RoomMemory {
    pthread_mutex_t mutex;
    char login[2][32];
    bool connected[2];
    bool game_started;
    bool game_finished;
    int current_turn; 
    int winner;
    bool success = false;
    int x;
    int y;
    sem_t sem_player[2];
};
