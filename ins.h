#ifndef INS_H
#define INS_H

#include "main.h"

/**
 * @brief Инициализация альфа-фильтра
 * @param alpha - коэффициент инерции (0.01 = агрессивная фильтрация, 0.9 = слабая)
 *        Пример: alpha = 0.95 → фильтр почти не реагирует на шум
 */
void alphaFilterInit(float alpha);

/**
 * @brief Обновление фильтра по новым данным в raw_data
 *        Выполняет: now = alpha * last + beta * raw
 *        Автоматически обновляет last_state
 *        Сбрасывает флаг dataGet
 */
void alphaFilterUpdate(void);


#endif // INS_H
