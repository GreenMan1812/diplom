#ifndef INS_H
#define INS_H

#include "main.h"  // Зависимость от IMU_Data
#include <stdint.h>

// Состояние фильтра (например, кватернион + скорость)
typedef struct __attribute__((packed)) {
    float qw, qx, qy, qz;  // Ориентация (кватернион)
    float vx, vy, vz;      // Скорость
    float px, py, pz;      // Позиция
} INS_State;

// Пакет выходных данных
typedef union {
    INS_State state;
    uint8_t bytes[sizeof(INS_State)];
} INS_Packet;

#define INS_PACKET_SIZE sizeof(INS_State)

// Инициализация фильтра
void INS_Init(void);

// Обновление состояния по данным IMU
void INS_Update(IMU_Data *imu_data, float dt);

// Получение текущего состояния
void INS_GetState(INS_State *state);

#endif // INS_H
