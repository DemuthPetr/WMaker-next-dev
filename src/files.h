/* ========================================================================= */
/**
 * @file files.h
 *
 * @copyright
 * Copyright (c) 2026 Philipp Kaeser (kaeser@gubbe.ch)
 * Copyright 2025 Google LLC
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
#ifndef __NEOWMAKER_FILES_H__
#define __NEOWMAKER_FILES_H__

#include <libbase/libbase.h>

/** Handle for files module. */
typedef struct _neowmaker_files_t neowmaker_files_t;

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/**
 * Create the files module.
 *
 * @param dirname_ptr         Name of a subdirectory, that will be used as a
 *                            component for each of the XDG paths.
 *
 * @return Pointer to the module handle. Must be freed by calling
 *     @ref neowmaker_files_destroy.
 */
neowmaker_files_t *neowmaker_files_create(const char *dirname_ptr);

/**
 * Destroys the file module.
 *
 * @param files_ptr
 */
void neowmaker_files_destroy(neowmaker_files_t *files_ptr);

/**
 * Returns a full path name for a config file.
 *
 * This expands into ${XDG_CONFIG_HOME}/`*dirname_ptr`/`*fname_ptr`.
 *
 * @param files_ptr
 * @param fname_ptr
 *
 * @return Full path name, or NULL on error.
 */
char *neowmaker_files_xdg_config_fname(
    neowmaker_files_t *files_ptr,
    const char *fname_ptr);

/**
 * Finds a file (or directory, ...) from XDG configuration directories.
 *
 * Joins @ref neowmaker_files_t::dirname_ptr with `fname_ptr`, and then looks for
 * that entity in `${XDG_CONFIG_HOME}` and `${XDG_CONFIG_DIRS}`. Returns true
 * if the file has `mode_type`, eg. `S_IFREG` or `S_ISDIR`.
 *
 * @return Full path name, or NULL on error. The caller must call free() to
 *     release the associated memory.
 */
char *neowmaker_files_xdg_config_find(
    neowmaker_files_t *files_ptr,
    const char *fname_ptr,
    int mode_type);

/**
 * Finds a file (or directory, ...) from XDG data directories.
 *
 * Joins @ref neowmaker_files_t::dirname_ptr with `fname_ptr`, and then looks for
 * that entity in `${XDG_DATA_HOME}` and `${XDG_DATA_DIRS}`. Returns true
 * if the file has `mode_type`, eg. `S_IFREG` or `S_ISDIR`.
 *
 * @return Full path name, or NULL on error. The caller must call free() to
 *     release the associated memory.
 */
char *neowmaker_files_xdg_data_find(
    neowmaker_files_t *files_ptr,
    const char *fname_ptr,
    int mode_type);

/** Unit test set for @ref neowmaker_files_t. */
extern const bs_test_set_t neowmaker_files_test_set;

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#endif /* __NEOWMAKER_FILES_H__ */
/* == End of files.h ======================================================= */
