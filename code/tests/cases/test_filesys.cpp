/**
  *-----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop
 * high-performance, cross-platform applications and libraries. The code
 * contained herein is licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License. You may obtain
 * a copy of the License at:
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 * Author: Michael Gene Brockus (Dreamer)
 * Date: 04/05/2013
 *
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
  *-----------------------------------------------------------------------------
 */
#include <fossil/maip/framework.h>

#include "fossil/io/framework.h"

static int test_filesys_prepare_dir(const char *path)
{
    fossil::io::Filesys fs;

    /*
     * Windows file-system APIs may briefly keep a directory locked after a
     * prior close or recursive removal.  Reattempt cleanup before creating
     * the fixture, and always start each test with a clean, existing dir.
     */
    for (int attempt = 0; attempt < 3; ++attempt)
    {
        (void)fs.remove(path, true);
        if (!fs.exists(path))
        {
            int result = FOSSIL_SANITY_SYS_CREATE_DIR(path);
            if (result == 0)
                return 0;
        }
    }

    return FOSSIL_SANITY_SYS_CREATE_DIR(path);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Utilites
// * * * * * * * * * * * * * * * * * * * * * * * *
// Setup steps for things like test fixtures and
// mock objects are set here.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Define the test suite and add test cases
FOSSIL_SUITE(cpp_filesys_suite);

char the_other_test_filesys_suite_cwd[512] = {0};

// Setup function for the test suite
FOSSIL_SETUP(cpp_filesys_suite)
{
    fossil::io::Filesys fs;
    memset(the_other_test_filesys_suite_cwd, 0, sizeof(the_other_test_filesys_suite_cwd));
    (void)fs.getcwd(the_other_test_filesys_suite_cwd, sizeof(the_other_test_filesys_suite_cwd));
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(cpp_filesys_suite)
{
    fossil::io::Filesys fs;
    // Tests must always return to the suite working directory.  In particular,
    // a failed path-state subcase must not leave the process in a removed tree.
    if (the_other_test_filesys_suite_cwd[0] != '\0')
        (void)fs.chdir(the_other_test_filesys_suite_cwd);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test filesystem object initialization and metadata
FOSSIL_TEST(cpp_test_filesys_init_file)
{
    fossil::io::Filesys fs;
    fossil_io_filesys_obj_t obj = {};
    const char *path = "test_filesys_init/file.txt";
    ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_init"));
    ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(path));
    ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_FILE_EXISTS(path));
    int32_t result = fs.init(&obj, path);
    ASSUME_ITS_EQUAL_I32(0, result);
    ASSUME_ITS_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE, obj.type);
    FOSSIL_SUBCASE("initializing a directory succeeds")
    {
        const char *dir = "test_filesys_init/directory";
        ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
        ASSUME_ITS_EQUAL_I32(0, fs.init(&obj, dir));
        (void)fs.remove(dir, true);
    }
    (void)FOSSIL_SANITY_SYS_DELETE_FILE(path);
    (void)fs.remove("test_filesys_init", true);
}

// FOSSIL_TEST(cpp_test_filesys_refresh)
// {
//     fossil::io::Filesys fs;
//     fossil_io_filesys_obj_t obj;
//     const char *path = "test_filesys_refresh/file.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_refresh"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(path));
//     ASSUME_ITS_EQUAL_I32(0, fs.init(&obj, path));
//     ASSUME_ITS_EQUAL_I32(0, fs.refresh(&obj));
//     ASSUME_ITS_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE, obj.type);
//     FOSSIL_SUBCASE("refreshing after the file is removed fails")
//     {
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_DELETE_FILE(path));
//         ASSUME_NOT_EQUAL_I32(0, fs.refresh(&obj));
//     }
//     FOSSIL_SUBCASE("refreshing a directory object succeeds")
//     {
//         const char *dir = "test_filesys_refresh/directory";
//         ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//         ASSUME_ITS_EQUAL_I32(0, fs.init(&obj, dir));
//         ASSUME_ITS_EQUAL_I32(0, fs.refresh(&obj));
//         (void)fs.remove(dir, true);
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(path);
//     (void)fs.remove("test_filesys_refresh", true);
// }

// FOSSIL_TEST(cpp_test_filesys_search)
// {
//     fossil::io::Filesys fs;
//     const char *dir = "test_filesys_search";
//     fossil_io_filesys_obj_t results[8];
//     size_t count = 0;
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE("test_filesys_search/match.txt"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE("test_filesys_search/other.txt"));
//     ASSUME_ITS_EQUAL_I32(0, fs.search(dir, "match.txt", false,
//                                                       results, 8, &count));
//     ASSUME_ITS_EQUAL_SIZE(count, 1);
//     ASSUME_ITS_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE, results[0].type);
//     FOSSIL_SUBCASE("a search with no matches returns no results")
//     {
//         count = 0;
//         ASSUME_ITS_EQUAL_I32(0, fs.search(dir, "missing.txt", false,
//                                                           results, 8, &count));
//         ASSUME_ITS_EQUAL_SIZE(count, 0);
//     }
//     FOSSIL_SUBCASE("recursive search finds a matching nested file")
//     {
//         const char *nested = "test_filesys_search/nested";
//         ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(nested));
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE("test_filesys_search/nested/deep.txt"));
//         count = 0;
//         ASSUME_ITS_EQUAL_I32(0, fs.search(dir, "deep.txt", true,
//                                                           results, 8, &count));
//         ASSUME_ITS_EQUAL_SIZE(count, 1);
//         (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_search/nested/deep.txt");
//         (void)fs.remove(nested, true);
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_search/match.txt");
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_search/other.txt");
//     (void)fs.remove(dir, true);
// }

// FOSSIL_TEST(cpp_test_filesys_show)
// {
//     fossil::io::Filesys fs;
//     char output[256] = {0};
//     const char *path = "test_filesys_show/file.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_show"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(path));
//     ASSUME_ITS_EQUAL_I32(0, fs.show(path, output, sizeof(output)));
//     ASSUME_NOT_EQUAL_CHAR(output[0], '\0');
//     FOSSIL_SUBCASE("showing a missing path fails")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.show("test_filesys_show/missing.txt",
//                                                             output, sizeof(output)));
//     }
//     FOSSIL_SUBCASE("showing an empty file succeeds")
//     {
//         const char *empty = "test_filesys_show/empty.txt";
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(empty));
//         memset(output, 0, sizeof(output));
//         ASSUME_ITS_EQUAL_I32(0, fs.show(empty, output, sizeof(output)));
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_DELETE_FILE(empty));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(path);
//     (void)fs.remove("test_filesys_show", true);
// }

// FOSSIL_TEST(cpp_test_filesys_exists)
// {
//     fossil::io::Filesys fs;
//     const char *path = "test_filesys_exists/file.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_exists"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(path));
//     ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_FILE_EXISTS(path));
//     ASSUME_ITS_FALSE(FOSSIL_SANITY_SYS_FILE_EXISTS("test_filesys_exists/missing.txt"));
//     FOSSIL_SUBCASE("a path below a missing directory does not exist")
//     {
//         ASSUME_ITS_FALSE(fs.exists("missing_filesys_dir/file.txt"));
//     }
//     FOSSIL_SUBCASE("an existing directory exists")
//     {
//         ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_DIR_EXISTS("test_filesys_exists"));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(path);
//     (void)fs.remove("test_filesys_exists", true);
// }

// FOSSIL_TEST(cpp_test_filesys_remove)
// {
//     fossil::io::Filesys fs;
//     const char *dir = "test_filesys_remove";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE("test_filesys_remove/file.txt"));
//     ASSUME_ITS_EQUAL_I32(0, fs.remove(dir, true));
//     ASSUME_ITS_FALSE(fs.exists(dir));
//     FOSSIL_SUBCASE("removing an absent path reports failure")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.remove(dir, true));
//     }
//     FOSSIL_SUBCASE("removing a file succeeds")
//     {
//         const char *file = "test_filesys_remove_standalone.txt";
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(file));
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_DELETE_FILE(file));
//         ASSUME_ITS_FALSE(FOSSIL_SANITY_SYS_FILE_EXISTS(file));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_remove/file.txt");
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_remove_standalone.txt");
// }

// FOSSIL_TEST(cpp_test_filesys_move)
// {
//     fossil::io::Filesys fs;
//     const char *src = "test_filesys_move/source.txt";
//     const char *dest = "test_filesys_move/destination.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_move"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(src));
//     ASSUME_ITS_EQUAL_I32(0, fs.move(src, dest));
//     ASSUME_ITS_FALSE(FOSSIL_SANITY_SYS_FILE_EXISTS(src));
//     ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_FILE_EXISTS(dest));
//     FOSSIL_SUBCASE("moving a missing source fails")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.move("test_filesys_move/missing.txt",
//                                                             "test_filesys_move/unused.txt"));
//     }
//     FOSSIL_SUBCASE("moving to a missing parent directory fails")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.move(src,
//                                                             "test_filesys_move/missing/destination.txt"));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(src);
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(dest);
//     (void)fs.remove("test_filesys_move", true);
// }

// FOSSIL_TEST(cpp_test_filesys_copy)
// {
//     fossil::io::Filesys fs;
//     const char *src = "test_filesys_copy/source.txt";
//     const char *dest = "test_filesys_copy/copy.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_copy"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(src, "copy test"));
//     ASSUME_ITS_EQUAL_I32(0, fs.copy(src, dest, false));
//     ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_FILE_EXISTS(dest));
//     char *contents = FOSSIL_SANITY_SYS_READ_FILE(dest);
//     ASSUME_NOT_CNULL(contents);
//     ASSUME_ITS_EQUAL_CSTR(contents, "copy test");
//     free(contents);
//     FOSSIL_SUBCASE("copying a missing source fails")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.copy("test_filesys_copy/missing.txt",
//                                                             "test_filesys_copy/unused.txt", false));
//     }
//     FOSSIL_SUBCASE("copying with overwrite enabled replaces the destination")
//     {
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(dest, "old contents"));
//         ASSUME_ITS_EQUAL_I32(0, fs.copy(src, dest, true));
//         contents = FOSSIL_SANITY_SYS_READ_FILE(dest);
//         ASSUME_NOT_CNULL(contents);
//         ASSUME_ITS_EQUAL_CSTR(contents, "copy test");
//         free(contents);
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(src);
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(dest);
//     (void)fs.remove("test_filesys_copy", true);
// }

// FOSSIL_TEST(cpp_test_filesys_swap)
// {
//     fossil::io::Filesys fs;
//     const char *first = "test_filesys_swap/first.txt";
//     const char *second = "test_filesys_swap/second.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_swap"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(first, "first"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(second, "second"));
//     ASSUME_ITS_EQUAL_I32(0, fs.swap(first, second));
//     ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_FILE_EXISTS(first));
//     ASSUME_ITS_TRUE(FOSSIL_SANITY_SYS_FILE_EXISTS(second));
//     char *first_contents = FOSSIL_SANITY_SYS_READ_FILE(first);
//     char *second_contents = FOSSIL_SANITY_SYS_READ_FILE(second);
//     ASSUME_NOT_CNULL(first_contents);
//     ASSUME_NOT_CNULL(second_contents);
//     free(first_contents);
//     free(second_contents);
//     FOSSIL_SUBCASE("swapping with a missing path fails")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.swap(first, "test_filesys_swap/missing.txt"));
//     }
//     FOSSIL_SUBCASE("swapping a path with itself preserves its contents")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.swap(first, first));
//         first_contents = FOSSIL_SANITY_SYS_READ_FILE(first);
//         ASSUME_NOT_CNULL(first_contents);
//         ASSUME_ITS_EQUAL_CSTR(first_contents, "first");
//         free(first_contents);
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(first);
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(second);
//     (void)fs.remove("test_filesys_swap", true);
// }

// FOSSIL_TEST(cpp_test_filesys_deduplicate)
// {
//     fossil::io::Filesys fs;
//     const char *dir = "test_filesys_deduplicate";
//     int result;
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE("test_filesys_deduplicate/one.txt", "duplicate"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE("test_filesys_deduplicate/two.txt", "duplicate"));
//     result = fs.deduplicate(dir, false);
//     ASSUME_ITS_EQUAL_I32(0, result);
//     FOSSIL_SUBCASE("deduplicating an empty directory succeeds")
//     {
//         const char *empty_dir = "test_filesys_deduplicate_empty";
//         ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(empty_dir));
//         ASSUME_ITS_EQUAL_I32(0, fs.deduplicate(empty_dir, false));
//         (void)fs.remove(empty_dir, true);
//     }
//     FOSSIL_SUBCASE("deduplicating distinct files succeeds")
//     {
//         const char *distinct_dir = "test_filesys_deduplicate_distinct";
//         ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(distinct_dir));
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE("test_filesys_deduplicate_distinct/one.txt", "one"));
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE("test_filesys_deduplicate_distinct/two.txt", "two"));
//         ASSUME_ITS_EQUAL_I32(0, fs.deduplicate(distinct_dir, false));
//         (void)fs.remove(distinct_dir, true);
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_deduplicate/one.txt");
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE("test_filesys_deduplicate/two.txt");
//     (void)fs.remove(dir, true);
// }

// FOSSIL_TEST(cpp_test_filesys_stat)
// {
//     fossil::io::Filesys fs;
//     fossil_io_filesys_obj_t obj;
//     const char *path = "test_filesys_stat/file.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_stat"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(path));
//     ASSUME_ITS_EQUAL_I32(0, fs.stat(path, &obj));
//     ASSUME_ITS_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE, obj.type);
//     FOSSIL_SUBCASE("stat on a missing path fails")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fs.stat("test_filesys_stat/missing.txt", &obj));
//     }
//     FOSSIL_SUBCASE("stat on a directory succeeds")
//     {
//         ASSUME_ITS_EQUAL_I32(0, fs.stat("test_filesys_stat", &obj));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(path);
//     (void)fs.remove("test_filesys_stat", true);
// }

// FOSSIL_TEST(cpp_test_filesys_type)
// {
//     fossil::io::Filesys fs;
//     const char *path = "test_filesys_type/file.txt";
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir("test_filesys_type"));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_CREATE_FILE(path));
//     ASSUME_ITS_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE, fs.type(path));
//     FOSSIL_SUBCASE("a missing path is not classified as a file")
//     {
//         ASSUME_NOT_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE,
//                                  fs.type("test_filesys_type/missing.txt"));
//     }
//     FOSSIL_SUBCASE("a directory is not classified as a file")
//     {
//         ASSUME_NOT_EQUAL_I32(FOSSIL_FILESYS_TYPE_FILE,
//                                  fs.type("test_filesys_type"));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(path);
//     (void)fs.remove("test_filesys_type", true);
// }

// static int test_filesys_walk_count(const fossil_io_filesys_obj_t *obj, void *user_data)
// {
//     size_t *count = (size_t *)user_data;
//     if (obj != NULL && count != NULL)
//         ++*count;
//     return 0;
// }

// FOSSIL_TEST(cpp_test_filesys_file_operations)
// {
//     const char *dir = "test_filesys_file_operations";
//     const char *path = "test_filesys_file_operations/data.txt";
//     fossil_io_filesys_file_t file = {};
//     char buffer[16] = {0};
//     unsigned char hash[64] = {0};

//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(path, "hello"));
//     ASSUME_ITS_EQUAL_I64(5, fossil_io_filesys_file_size(path));
//     ASSUME_ITS_TRUE(fossil_io_filesys_file_exists(path));
//     ASSUME_ITS_FALSE(fossil_io_filesys_file_exists("test_filesys_file_operations/missing"));
//     ASSUME_ITS_TRUE(fossil_io_filesys_file_is_readable(path));
//     ASSUME_ITS_EQUAL_I32(-1, fossil_io_filesys_file_size("test_filesys_file_operations/missing"));

//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_open(&file, path, "rb"));
//     ASSUME_ITS_EQUAL_I32(5, fossil_io_filesys_file_read(&file, buffer, 1, 5));
//     ASSUME_ITS_EQUAL_I32(0, memcmp(buffer, "hello", 5));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_seek(&file, 0, SEEK_SET));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_tell(&file));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_flush(&file));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_close(&file));

//     FOSSIL_SUBCASE("truncate resizes a file and rejects a missing path")
//     {
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_truncate(path, 2));
//         ASSUME_ITS_EQUAL_I64(2, fossil_io_filesys_file_size(path));
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_file_truncate(
//             "test_filesys_file_operations/missing", 2));
//     }
//     FOSSIL_SUBCASE("hashing rejects an unknown algorithm and a missing file")
//     {
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_file_hash(path, hash, sizeof(hash), "not-a-hash"));
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_file_hash(
//             "test_filesys_file_operations/missing", hash, sizeof(hash), "sha256"));
//     }
//     FOSSIL_SUBCASE("file open rejects a missing path")
//     {
//         fossil_io_filesys_file_t missing = {};
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_file_open(
//             &missing, "test_filesys_file_operations/missing", "rb"));
//     }
//     (void)fossil_io_filesys_file_close(&file);
//     (void)fossil_io_filesys_remove(dir, true);
// }

// FOSSIL_TEST(cpp_test_filesys_directory_operations)
// {
//     const char *dir = "test_filesys_directory_operations";
//     const char *file = "test_filesys_directory_operations/file.txt";
//     fossil_io_filesys_obj_t entries[8];
//     size_t count = 0;
//     size_t walked = 0;

//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_TRUE(fossil_io_filesys_dir_is_empty(dir));
//     ASSUME_ITS_TRUE(fossil_io_filesys_dir_exists(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(file, "entry"));
//     ASSUME_ITS_FALSE(fossil_io_filesys_dir_is_empty(dir));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_dir_list(dir, entries, 8, &count));
//     ASSUME_ITS_MORE_OR_EQUAL_SIZE(count, 1);
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_dir_walk(dir, test_filesys_walk_count, &walked));
//     ASSUME_ITS_MORE_OR_EQUAL_SIZE(walked, 1);

//     FOSSIL_SUBCASE("listing and walking a missing directory fail")
//     {
//         count = 0;
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_dir_list(
//             "test_filesys_directory_operations/missing", entries, 8, &count));
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_dir_walk(
//             "test_filesys_directory_operations/missing", test_filesys_walk_count, &walked));
//     }
//     FOSSIL_SUBCASE("removal clears the directory")
//     {
//         ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_DELETE_FILE(file));
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_dir_remove(dir, false));
//         ASSUME_ITS_FALSE(fossil_io_filesys_dir_exists(dir));
//     }
//     (void)FOSSIL_SANITY_SYS_DELETE_FILE(file);
//     (void)fossil_io_filesys_remove(dir, true);
// }

// FOSSIL_TEST(cpp_test_filesys_path_utilities)
// {
//     char output[512] = {0};
//     char small[1] = {0};
//     char *normalized;

//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_basename("folder/file.txt", output, sizeof(output)));
//     ASSUME_ITS_EQUAL_CSTR(output, "file.txt");
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_extension("folder/file.txt", output, sizeof(output)));
//     ASSUME_ITS_EQUAL_CSTR(output, ".txt");
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_extension("README", output, sizeof(output)));
//     ASSUME_ITS_EQUAL_CHAR(output[0], '\0');
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_basename("folder/file.txt", small, sizeof(small)));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_abspath(".", output, sizeof(output)));
//     ASSUME_NOT_EQUAL_CHAR(output[0], '\0');
//     ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_abspath(".", small, sizeof(small)));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_getcwd(output, sizeof(output)));
//     ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_getcwd(small, sizeof(small)));

//     normalized = fossil_io_filesys_path_normalize("folder/./file.txt");
//     ASSUME_NOT_CNULL(normalized);
//     free(normalized);
//     ASSUME_ITS_TRUE(fossil_io_filesys_path_normalize(NULL) == NULL);

//     FOSSIL_SUBCASE("dirname handles paths with and without a directory component")
//     {
//         memset(output, 0, sizeof(output));
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_dirname("folder/file.txt", output, sizeof(output)));
//         ASSUME_ITS_EQUAL_CSTR(output, "folder");
//         memset(output, 0, sizeof(output));
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_dirname("file.txt", output, sizeof(output)));
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_dirname("folder/file.txt", small, sizeof(small)));
//     }
//     FOSSIL_SUBCASE("extension and basename handle hidden names and trailing separators")
//     {
//         memset(output, 0, sizeof(output));
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_extension(".profile", output, sizeof(output)));
//         ASSUME_ITS_EQUAL_CHAR(output[0], '\0');
//         memset(output, 0, sizeof(output));
//         ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_basename("folder/", output, sizeof(output)));
//     }
// }

// FOSSIL_TEST(cpp_test_filesys_path_state_operations)
// {
//     char original[512] = {0};
//     char current[512] = {0};
//     const char *dir = "test_filesys_path_state";
//     const char *file = "test_filesys_path_state/file.txt";

//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_getcwd(original, sizeof(original)));
//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(file, "times"));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_set_times(file, (time_t)100000, (time_t)100001));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_chdir(dir));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_getcwd(current, sizeof(current)));
//     ASSUME_NOT_EQUAL_CSTR(original, current);
//     ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_chdir("missing_filesys_directory"));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_chdir(original));
//     ASSUME_NOT_CNULL(fossil_io_filesys_type_string(FOSSIL_FILESYS_TYPE_FILE));
//     ASSUME_NOT_CNULL(fossil_io_filesys_type_string(FOSSIL_FILESYS_TYPE_UNKNOWN));
//     (void)fossil_io_filesys_remove(dir, true);
// }

// FOSSIL_TEST(cpp_test_filesys_file_open_under)
// {
//     const char *dir = "test_filesys_open_under";
//     const char *path = "test_filesys_open_under/data.txt";
//     fossil_io_filesys_file_t file = {};
//     char buffer[8] = {0};

//     ASSUME_ITS_EQUAL_I32(0, test_filesys_prepare_dir(dir));
//     ASSUME_ITS_EQUAL_I32(0, FOSSIL_SANITY_SYS_WRITE_FILE(path, "hello"));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_open_under(&file, dir, "data.txt", "rb"));
//     ASSUME_ITS_EQUAL_SIZE(fossil_io_filesys_file_read(&file, buffer, 1, sizeof(buffer)), 5);
//     ASSUME_ITS_EQUAL_I32(0, memcmp(buffer, "hello", 5));
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_file_close(&file));
//     FOSSIL_SUBCASE("opening under a base directory rejects a missing relative path")
//     {
//         fossil_io_filesys_file_t missing = {};
//         ASSUME_NOT_EQUAL_I32(0, fossil_io_filesys_file_open_under(
//             &missing, dir, "missing.txt", "rb"));
//     }
//     (void)fossil_io_filesys_remove(dir, true);
// }

// FOSSIL_TEST(cpp_test_filesys_transactions)
// {
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_tx_begin());
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_tx_rollback());
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_tx_begin());
//     ASSUME_ITS_EQUAL_I32(0, fossil_io_filesys_tx_commit());
// }

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(cpp_filesys_tests)
{
    FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_init_file);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_refresh);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_search);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_show);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_exists);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_remove);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_move);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_copy);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_swap);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_deduplicate);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_stat);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_type);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_file_operations);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_directory_operations);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_path_utilities);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_path_state_operations);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_file_open_under);
    // FOSSIL_ADD_TEST(cpp_filesys_suite, cpp_test_filesys_transactions);

    FOSSIL_ADD_SUITE(cpp_filesys_suite);
}
