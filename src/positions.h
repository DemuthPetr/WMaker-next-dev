/* ========================================================================= */
/**
 * @file positions.h
 *
 * @copyright
 * Copyright 2026 Petr Demuth
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef __POSITIONS_H__
#define __POSITIONS_H__

/** Forward declaration: Remembered window positions. */
typedef struct _neowmaker_positions_t neowmaker_positions_t;

#include "server.h"

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/**
 * Creates the window position memory: Where each application's window was
 * when it closed, and puts the application's next window there. Only while
 * @ref wlmtk_behavior_t::remember_positions is set.
 *
 * Kept in $XDG_CONFIG_HOME/neowmaker/WindowPositions.plist.
 *
 * @param server_ptr
 *
 * @return Pointer to the position memory, or NULL on error.
 */
neowmaker_positions_t *neowmaker_positions_create(neowmaker_server_t *server_ptr);

/**
 * Destroys the position memory.
 *
 * @param positions_ptr
 */
void neowmaker_positions_destroy(neowmaker_positions_t *positions_ptr);

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#endif /* __POSITIONS_H__ */
/* == End of positions.h =================================================== */
