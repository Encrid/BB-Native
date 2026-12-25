/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_BESIDE_FILES_H
    #define TEST_BESIDE_FILES_H

/*
** The path functions of src under the names of a cut, which sets
** BESIDE_AS(name) first. A cut frees the paths that it gets, so the same build
** must take them: else --leaks counts the free and not the take.
*/
    #define native_allocate BESIDE_AS(native_allocate)
    #define native_name_at BESIDE_AS(native_name_at)
    #define native_folder_of BESIDE_AS(native_folder_of)
    #define native_join BESIDE_AS(native_join)
    #define native_copy_file BESIDE_AS(native_copy_file)

    #include "src/native_allocate.c"
    #include "src/native_files.c"

#endif
