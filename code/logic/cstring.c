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
#include "fossil/io/cstring.h"
#include "fossil/io/output.h"
#include <strings.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <ctype.h>
#include <time.h>
#include <math.h>

#ifndef HAVE_STRNLEN
size_t strnlen(const char *s, size_t maxlen)
{
    size_t i;
    for (i = 0; i < maxlen && s[i]; i++)
        ;
    return i;
}
#endif

#define FOSSIL_IO_CSTRING_MAX_LENGTH ((size_t)16 * 1024 * 1024)

static int fossil_io_cstring_checked_length(ccstring str, size_t *length)
{
    if (!str || !length)
        return 0;
    size_t len = strnlen(str, FOSSIL_IO_CSTRING_MAX_LENGTH + 1);
    if (len > FOSSIL_IO_CSTRING_MAX_LENGTH)
        return 0;
 *length = len;
    return 1;
}

static int fossil_io_cstring_append_literal(char *buffer, size_t size, const char *text)
{
    size_t used = strnlen(buffer, size);
    size_t length = strlen(text);
    if (used == size || length >= size - used)
        return -1;
    memcpy(buffer + used, text, length + 1);
    return 0;
}

#ifndef HAVE_STRNCASECMP
int strncasecmp(const char *s1, const char *s2, size_t n)
{
    for (size_t i = 0; i < n && s1[i] && s2[i]; i++)
    {
        int diff = tolower((unsigned char)s1[i]) - tolower((unsigned char)s2[i]);
        if (diff != 0)
            return diff;
    }
    if (n == 0)
        return 0;
    if (s1[n] && !s2[n])
        return 1;
    if (!s1[n] && s2[n])
        return -1;
    return 0;
}
#endif

// ============================================================================
// C String Functions
// ============================================================================

cstring fossil_io_cstring_create(ccstring init)
{
    if (!init)
        return NULL;
    size_t length;
    if (!fossil_io_cstring_checked_length(init, &length))
        return NULL;
    cstring str = (cstring)malloc(length + 1);
    if (str)
    {
        memcpy(str, init, length + 1);
    }
    return str;
}

void fossil_io_cstring_free(cstring str)
{
    if (str)
    {
        free(str);
    }
}

// ---------------------------------------
// Locale-Aware Money String Conversions
// ---------------------------------------

int fossil_io_cstring_money_to_string(double amount, char *output, size_t size)
{
    if (!output || size == 0)
        return -1;

    // Set locale temporarily to the user's default locale
    const char *old_locale_ptr = setlocale(LC_NUMERIC, NULL);
    char old_locale[64] = {0};
    if (old_locale_ptr)
    {
        strncpy(old_locale, old_locale_ptr, sizeof(old_locale) - 1);
        old_locale[sizeof(old_locale) - 1] = '\0';
    }
    setlocale(LC_NUMERIC, "");

    int result = -1;
    amount = round(amount * 100.0) / 100.0; // Round to 2 decimals

    char temp[64];
    int written = snprintf(temp, sizeof(temp), "%.2f", fabs(amount));
    if (written >= 0 && written < (int)sizeof(temp))
    {
        // Determine locale decimal and thousand separators
        struct lconv *lc = localeconv();
        char decimal_sep = lc && lc->decimal_point ? lc->decimal_point[0] : '.';
        char thousand_sep = lc && lc->thousands_sep ? lc->thousands_sep[0] : ',';

        // Replace decimal point with locale decimal separator
        char *dot = strchr(temp, '.');
        if (dot)
            *dot = decimal_sep;

        int int_len = dot ? (int)(dot - temp) : (int)strlen(temp);
        int separators = (int_len - 1) / 3;
        size_t decimal_len = dot ? strlen(dot) : 0;
        size_t sign_len = amount < 0 ? 1 : 0;
        size_t total_len = sign_len + 1 + (size_t)int_len + (size_t)separators + decimal_len;

        if (total_len < size && total_len < sizeof(temp) * 2)
        {
            char formatted[128];
            int fpos = 0;

            if (amount < 0)
                formatted[fpos++] = '-';
            formatted[fpos++] = '$'; // Keep USD-style symbol

            int leading = int_len % 3;
            if (leading == 0)
                leading = 3;

            int formatting_valid = 1;
            for (int i = 0; i < int_len && formatting_valid; i++)
            {
                if (fpos >= (int)(sizeof(formatted) - 1))
                    formatting_valid = 0;
                if (formatting_valid)
                {
                    formatted[fpos++] = temp[i];
                    if ((i + 1) % leading == 0 && (i + 1) < int_len)
                    {
                        if (fpos >= (int)(sizeof(formatted) - 1))
                            formatting_valid = 0;
                        if (formatting_valid)
                            formatted[fpos++] = thousand_sep;
                    }
                }
            }

            if (formatting_valid && dot)
            {
                if (decimal_len <= sizeof(formatted) - (size_t)fpos - 1)
                {
                    memcpy(&formatted[fpos], dot, decimal_len);
                    fpos += (int)decimal_len;
                }
                else
                {
                    formatting_valid = 0;
                }
            }

            if (formatting_valid)
            {
                formatted[fpos] = '\0';
                memcpy(output, formatted, (size_t)fpos + 1);
                result = 0;
            }
        }
    }

    // Restore previous locale
    if (old_locale[0])
        setlocale(LC_NUMERIC, old_locale);

    return result;
}

int fossil_io_cstring_string_to_money(const char *input, double *amount)
{
    if (!input || !amount)
        return -1;

    char buffer[128];
    size_t j = 0;
    int negative = 0;

    // Skip leading spaces
    while (isspace((unsigned char)*input))
        input++;

    if (*input == '(')
    {
        negative = 1;
        input++;
    }

    struct lconv *lc = localeconv();
    char decimal_sep = lc && lc->decimal_point ? lc->decimal_point[0] : '.';

    // Copy digits and decimal separator only
    for (size_t i = 0; input[i] && j < sizeof(buffer) - 1; i++)
    {
        if (isdigit((unsigned char)input[i]) || input[i] == decimal_sep)
        {
            buffer[j++] = input[i];
        }
    }
    buffer[j] = '\0';

    if (j == 0)
        return -1;

    // Replace locale decimal with '.' for atof
    for (size_t i = 0; i < j; i++)
    {
        if (buffer[i] == decimal_sep)
            buffer[i] = '.';
    }

 *amount = atof(buffer);
    if (negative || strchr(input, '-'))
     *amount = -*amount;

    return 0;
}

int fossil_io_cstring_money_to_string_currency(double amount, char *output, size_t size, const char *currency)
{
    if (!output || size == 0)
        return -1;
    if (!currency)
        currency = "$";

    amount = round(amount * 100.0) / 100.0; // Round to 2 decimals

    char temp[64];
    int written = snprintf(temp, sizeof(temp), "%.2f", fabs(amount));
    if (written < 0 || written >= (int)sizeof(temp))
        return -1;

    char *dot = strchr(temp, '.');
    int int_len = dot ? (int)(dot - temp) : (int)strlen(temp);
    int commas = (int_len - 1) / 3;
    size_t dot_len = dot ? strlen(dot) : 0;
    char formatted[128];
    size_t currency_len = strnlen(currency, sizeof(formatted));
    size_t sign_len = amount < 0 ? 1 : 0;

    if (currency_len == sizeof(formatted))
        return -1;

    size_t number_len = (size_t)int_len + (size_t)commas + dot_len;
    if (sign_len > SIZE_MAX - currency_len ||
        sign_len + currency_len > SIZE_MAX - number_len)
        return -1;
    size_t formatted_len = sign_len + currency_len + number_len;
    if (formatted_len >= sizeof(formatted) || formatted_len >= size)
        return -1;

    int fpos = 0;

    if (amount < 0)
        formatted[fpos++] = '-';
    memcpy(&formatted[fpos], currency, currency_len);
    fpos += (int)currency_len;

    int leading = int_len % 3;
    if (leading == 0)
        leading = 3;

    for (int i = 0; i < int_len; i++)
    {
        formatted[fpos++] = temp[i];
        if ((i + 1) % leading == 0 && (i + 1) < int_len)
        {
            formatted[fpos++] = ',';
            leading = 3;
        }
    }

    if (dot)
    {
        memcpy(&formatted[fpos], dot, dot_len);
        fpos += (int)dot_len;
    }

    formatted[fpos] = '\0';
    memcpy(output, formatted, formatted_len + 1);

    return 0;
}

int fossil_io_cstring_string_to_money_currency(const char *input, double *amount)
{
    if (!input || !amount)
        return -1;

    char buffer[128];
    size_t j = 0;
    int negative = 0;

    while (isspace((unsigned char)*input))
        input++;

    if (*input == '(')
    {
        negative = 1;
        input++;
    }

    if (!isdigit((unsigned char)*input) && *input != '-' && *input != '.')
    {
        // Skip currency symbol
        input++;
    }

    for (size_t i = 0; input[i] && j < sizeof(buffer) - 1; i++)
    {
        if (isdigit((unsigned char)input[i]) || input[i] == '.')
        {
            buffer[j++] = input[i];
        }
    }
    buffer[j] = '\0';

    if (j == 0)
        return -1;

 *amount = atof(buffer);
    if (negative || strchr(input, '-'))
     *amount = -*amount;

    return 0;
}

// ---------------- Tokenizer ----------------
cstring fossil_io_cstring_token(cstring str, ccstring delim, cstring *saveptr)
{
    if (!saveptr)
        return NULL;

    char *start;
    if (str)
    {
        start = str;
    }
    else if (*saveptr)
    {
        start = *saveptr;
    }
    else
    {
        return NULL;
    }

    start += strspn(start, delim); // skip leading delimiters
    if (*start == '\0')
    {
     *saveptr = NULL;
        return NULL;
    }

    char *end = start + strcspn(start, delim);
    if (*end != '\0')
    {
     *end = '\0';
     *saveptr = end + 1;
    }
    else
    {
     *saveptr = NULL;
    }
    return start;
}

// ---------------- Case-insensitive search ----------------
ccstring fossil_io_cstring_case_search(ccstring haystack, ccstring needle)
{
    if (!haystack || !needle || !*needle)
        return NULL;

    size_t needle_len = strlen(needle);
    for (ccstring p = haystack; *p; p++)
    {
        size_t i = 0;
        while (i < needle_len &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i]))
        {
            i++;
        }
        if (i == needle_len)
            return p;
    }
    return NULL;
}

// ---------------- Case-insensitive compare ----------------
int fossil_io_cstring_case_compare(ccstring s1, ccstring s2)
{
    if (!s1 || !s2)
        return (s1 == s2) ? 0 : (s1 ? 1 : -1);

    while (*s1 && *s2)
    {
        unsigned char c1 = (unsigned char)tolower((unsigned char)*s1);
        unsigned char c2 = (unsigned char)tolower((unsigned char)*s2);
        if (c1 != c2)
            return c1 - c2;
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

static int fossil_io_cstring_case_replace_reserve(char **output,
                                                   size_t *capacity,
                                                   size_t needed)
{
    const size_t limit = FOSSIL_IO_CSTRING_MAX_LENGTH + 1;
    if (!output || !*output || !capacity || needed == 0 || needed > limit)
        return 0;
    if (needed <= *capacity)
        return 1;

    size_t new_capacity = *capacity;
    while (new_capacity < needed)
    {
        if (new_capacity > limit / 2)
            new_capacity = limit;
        else
            new_capacity *= 2;
    }
    char *tmp = realloc(*output, new_capacity);
    if (!tmp)
        return 0;
 *output = tmp;
 *capacity = new_capacity;
    return 1;
}

cstring fossil_io_cstring_case_replace(ccstring input,
                                       ccstring needle,
                                       ccstring replacement)
{
    if (!input || !needle || !*needle || !replacement)
        return NULL;

    size_t input_len, needle_len, repl_len;
    if (!fossil_io_cstring_checked_length(input, &input_len) ||
        !fossil_io_cstring_checked_length(needle, &needle_len) ||
        !fossil_io_cstring_checked_length(replacement, &repl_len))
        return NULL;

    size_t out_cap = input_len + 1;
    char *output = malloc(out_cap);
    if (!output)
        return NULL;

    size_t out_pos = 0;
    const char *p = input;

    while (*p)
    {
        const char *match = fossil_io_cstring_case_search(p, needle);
        if (!match)
        {
            size_t rest_len = strlen(p);
            if (rest_len > FOSSIL_IO_CSTRING_MAX_LENGTH - out_pos ||
                !fossil_io_cstring_case_replace_reserve(&output, &out_cap,
                                                       out_pos + rest_len + 1))
            {
                free(output);
                return NULL;
            }
            memcpy(output + out_pos, p, rest_len);
            out_pos += rest_len;
            break;
        }

        // Copy text before match
        size_t chunk_len = match - p;
        if (chunk_len > FOSSIL_IO_CSTRING_MAX_LENGTH - out_pos ||
            !fossil_io_cstring_case_replace_reserve(&output, &out_cap,
                                                   out_pos + chunk_len + 1))
        {
            free(output);
            return NULL;
        }
        memcpy(output + out_pos, p, chunk_len);
        out_pos += chunk_len;

        // Copy replacement
        if (repl_len > FOSSIL_IO_CSTRING_MAX_LENGTH - out_pos ||
            !fossil_io_cstring_case_replace_reserve(&output, &out_cap,
                                                   out_pos + repl_len + 1))
        {
            free(output);
            return NULL;
        }
        memcpy(output + out_pos, replacement, repl_len);
        out_pos += repl_len;

        p = match + needle_len;
    }

    output[out_pos] = '\0';
    return output;
}

int fossil_io_cstring_case_starts_with(ccstring str, ccstring prefix)
{
    if (!str || !prefix)
        return 0;
    size_t len_str = strlen(str);
    size_t len_pre = strlen(prefix);
    if (len_pre > len_str)
        return 0;

    for (size_t i = 0; i < len_pre; i++)
    {
        if (tolower((unsigned char)str[i]) != tolower((unsigned char)prefix[i]))
            return 0;
    }
    return 1;
}

int fossil_io_cstring_case_ends_with(ccstring str, ccstring suffix)
{
    if (!str || !suffix)
        return 0;
    size_t len_str = strlen(str);
    size_t len_suf = strlen(suffix);
    if (len_suf > len_str)
        return 0;

    const char *end = str + len_str - len_suf;
    for (size_t i = 0; i < len_suf; i++)
    {
        if (tolower((unsigned char)end[i]) != tolower((unsigned char)suffix[i]))
            return 0;
    }
    return 1;
}

int fossil_io_cstring_silly(const char *input, char *output, size_t size)
{
    if (!input || !output || size == 0)
        return -1;

    size_t len = strlen(input);
    if (len + 1 > size)
        return -1;

    size_t out_idx = 0;
    for (size_t i = 0; i < len && out_idx < size - 1; i++)
    {
        char c = input[i];
        // Random case change
        if (isalpha((unsigned char)c))
        {
            if (rand() % 2)
            {
                c = (char)toupper((unsigned char)c);
            }
            else
            {
                c = (char)tolower((unsigned char)c);
            }
        }
        // Occasionally insert silly symbol
        if (rand() % 10 == 0 && (out_idx + 1 < size - 1))
        {
            output[out_idx++] = '~';
        }
        if (out_idx < size - 1)
        {
            output[out_idx++] = c;
        }
    }
    output[out_idx] = '\0';
    return 0;
}

int fossil_io_cstring_piglatin(const char *input, char *output, size_t size)
{
    if (!input || !output || size == 0)
        return -1;

    output[0] = '\0';
    const char *delims = " \t\n";
    char buffer[256];
    char word[128];

    // Copy input safely into a working buffer
    strncpy(buffer, input, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    char *token = strtok(buffer, delims);
    int first_word = 1;
    while (token)
    {
        size_t word_len = strlen(token);
        if (word_len == 0)
        {
            token = strtok(NULL, delims);
            continue;
        }

        // Vowel start → add "yay"
        if (strchr("AEIOUaeiou", token[0]))
        {
            if (word_len + 3 >= sizeof(word))
                return -1;
            strncpy(word, token, sizeof(word) - 4); // leave room for "yay"
            word[sizeof(word) - 4] = '\0';
            strncat(word, "yay", sizeof(word) - strlen(word) - 1);
        }
        // Consonant start → move first letter, add "ay"
        else
        {
            if (word_len + 2 >= sizeof(word))
                return -1;
            strncpy(word, token + 1, sizeof(word) - 4); // leave room for "<c>ay"
            word[sizeof(word) - 4] = '\0';

            size_t len = strlen(word);
            if (len + 3 < sizeof(word))
            {
                word[len] = token[0];
                word[len + 1] = 'a';
                word[len + 2] = 'y';
                word[len + 3] = '\0';
            }
            else
            {
                return -1; // truncated
            }
        }

        // Check space in output before appending
        size_t out_len = strlen(output);
        size_t word_space = strlen(word);
        // Add space only if not the first word
        size_t extra = first_word ? 0 : 1;
        if (out_len + word_space + extra + 1 > size)
            return -1;
        if (!first_word)
        {
            output[out_len] = ' ';
            output[out_len + 1] = '\0';
            out_len++;
        }
        strncat(output, word, size - out_len - 1);

        first_word = 0;
        token = strtok(NULL, delims);
    }

    return 0;
}

int fossil_io_cstring_leetspeak(const char *input, char *output, size_t size)
{
    if (!input || !output || size == 0)
        return -1;

    size_t out_idx = 0;
    for (size_t i = 0; input[i] && out_idx < size - 1; i++)
    {
        char c = input[i];
        char repl[3] = {0};

        switch (tolower((unsigned char)c))
        {
        case 'a':
            repl[0] = '4';
            break;
        case 'e':
            repl[0] = '3';
            break;
        case 'i':
            repl[0] = '1';
            break;
        case 'o':
            repl[0] = '0';
            break;
        case 's':
            repl[0] = '5';
            break;
        case 't':
            repl[0] = '7';
            break;
        default:
            repl[0] = c;
            repl[1] = '\0';
            break;
        }

        size_t repl_len = strlen(repl);
        if (out_idx + repl_len >= size)
            return -1;
        memcpy(&output[out_idx], repl, repl_len);
        out_idx += repl_len;
    }
    output[out_idx] = '\0';
    return 0;
}

char *fossil_io_cstring_mocking(const char *str)
{
    if (!str)
        return NULL;
    size_t len;
    if (!fossil_io_cstring_checked_length(str, &len))
        return NULL;
    char *out = malloc(len + 1);
    if (!out)
        return NULL;

    for (size_t i = 0; i < len; i++)
    {
        if (i % 2 == 0)
            out[i] = tolower((unsigned char)str[i]);
        else
            out[i] = toupper((unsigned char)str[i]);
    }
    out[len] = '\0';
    return out;
}

char *fossil_io_cstring_rot13(const char *str)
{
    if (!str)
        return NULL;
    size_t len;
    if (!fossil_io_cstring_checked_length(str, &len))
        return NULL;
    char *out = malloc(len + 1);
    if (!out)
        return NULL;

    for (size_t i = 0; i < len; i++)
    {
        char c = str[i];
        if ('a' <= c && c <= 'z')
            out[i] = ((c - 'a' + 13) % 26) + 'a';
        else if ('A' <= c && c <= 'Z')
            out[i] = ((c - 'A' + 13) % 26) + 'A';
        else
            out[i] = c;
    }
    out[len] = '\0';
    return out;
}

// -------------------
// Shuffle String
// -------------------
char *fossil_io_cstring_shuffle(const char *str)
{
    if (!str)
        return NULL;
    size_t len;
    if (!fossil_io_cstring_checked_length(str, &len))
        return NULL;
    if (len == 0)
    {
        char *out = malloc(1);
        if (out)
            out[0] = '\0';
        return out;
    }
    char *out = malloc(len + 1);
    if (!out)
        return NULL;

    memcpy(out, str, len + 1);

    // Seed RNG once per run
    static int seeded = 0;
    if (!seeded)
    {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }

    for (size_t i = 0; i < len; i++)
    {
        size_t j = rand() % len;
        char tmp = out[i];
        out[i] = out[j];
        out[j] = tmp;
    }

    return out;
}

// -------------------
// UPPER_SNAKE_CASE
// -------------------
char *fossil_io_cstring_upper_snake(const char *str)
{
    if (!str)
        return NULL;
    size_t len;
    if (!fossil_io_cstring_checked_length(str, &len))
        return NULL;

    if (len == 0)
    {
        char *out = malloc(1);
        if (out)
            out[0] = '\0';
        return out;
    }

    char *out = malloc(len + 1);
    if (!out)
        return NULL;

    size_t j = 0;
    for (size_t i = 0; i < len; i++)
    {
        if (isspace((unsigned char)str[i]))
        {
            out[j++] = '_';
        }
        else if (isalpha((unsigned char)str[i]))
        {
            out[j++] = toupper((unsigned char)str[i]);
        }
        else
        {
            out[j++] = str[i];
        }
    }
    out[j] = '\0';
    return out;
}

cstring fossil_io_cstring_copy(ccstring str)
{
    if (!str)
        return NULL;
    return fossil_io_cstring_create(str);
}

// ---------------- Number <-> Words Conversion ----------------

static const char *units[] = {
    "zero", "one", "two", "three", "four", "five",
    "six", "seven", "eight", "nine", "ten", "eleven",
    "twelve", "thirteen", "fourteen", "fifteen",
    "sixteen", "seventeen", "eighteen", "nineteen"};

static const char *tens[] = {
    "", "", "twenty", "thirty", "forty", "fifty",
    "sixty", "seventy", "eighty", "ninety"};

// Helper for number to words (recursive for <1000)
static int fossil_io_cstring_number_to_words_inner(int num, char *buffer, size_t size)
{
    size_t used = strnlen(buffer, size);
    if (used == size)
        return -1;

    if (num >= 100)
    {
        int hundreds = num / 100;
        if (hundreds < 0 || hundreds > 19)
            return -1;
        if (fossil_io_cstring_append_literal(buffer, size, units[hundreds]) != 0 ||
            fossil_io_cstring_append_literal(buffer, size, " hundred") != 0)
            return -1;
        num %= 100;
        if (num > 0)
        {
            if (fossil_io_cstring_append_literal(buffer, size, " and ") != 0)
                return -1;
        }
        used = strnlen(buffer, size);
        if (used == size)
            return -1;
    }

    if (num >= 20)
    {
        int t = num / 10;
        if (t < 0 || t > 9)
            return -1;
        if (fossil_io_cstring_append_literal(buffer, size, tens[t]) != 0)
            return -1;
        num %= 10;
        if (num > 0)
        {
            if (num < 0 || num > 19)
                return -1;
            if (fossil_io_cstring_append_literal(buffer, size, "-") != 0 ||
                fossil_io_cstring_append_literal(buffer, size, units[num]) != 0)
                return -1;
        }
    }
    else if (num > 0 || used == 0)
    {
        if (num < 0 || num > 19)
            return -1;
        if (fossil_io_cstring_append_literal(buffer, size, units[num]) != 0)
            return -1;
    }
    return 0;
}

cstring fossil_io_cstring_zalgo(ccstring str)
{
    //
    if (!str)
        return NULL;

    // Zalgo combining marks (Unicode)
    static const char *zalgo_up[] = {
        "\u030d", "\u030e", "\u0304", "\u0305", "\u033f", "\u0311", "\u0306",
        "\u0310", "\u0352", "\u0357", "\u0351", "\u0307", "\u0308", "\u030a",
        "\u0342", "\u0343", "\u0344", "\u034a", "\u034b", "\u034c", "\u0303",
        "\u0302", "\u030c", "\u0350", "\u0300", "\u0301", "\u030b", "\u030f",
        "\u0312", "\u0313", "\u0314", "\u033d", "\u0309", "\u0363", "\u0364",
        "\u0365", "\u0366", "\u0367", "\u0368", "\u0369", "\u036a", "\u036b",
        "\u036c", "\u036d", "\u036e", "\u036f", "\u033e", "\u035b", "\u0346",
        "\u031a"};
    static const char *zalgo_down[] = {
        "\u0316", "\u0317", "\u0318", "\u0319", "\u031c", "\u031d", "\u031e",
        "\u031f", "\u0320", "\u0324", "\u0325", "\u0326", "\u0329", "\u032a",
        "\u032b", "\u032c", "\u032d", "\u032e", "\u032f", "\u0330", "\u0331",
        "\u0332", "\u0333", "\u0339", "\u033a", "\u033b", "\u033c", "\u0345",
        "\u0347", "\u0348", "\u0349", "\u034d", "\u034e", "\u0353", "\u0354",
        "\u0355", "\u0356", "\u0359", "\u035a", "\u0323"};
    static const char *zalgo_mid[] = {
        "\u0315", "\u031b", "\u0340", "\u0341", "\u0358", "\u0321", "\u0322",
        "\u0327", "\u0328", "\u0334", "\u0335", "\u0336", "\u034f", "\u035c",
        "\u035d", "\u035e", "\u035f", "\u0360", "\u0362", "\u0338", "\u0337",
        "\u0361", "\u0489"};

    size_t len = strlen(str);
    // Estimate: each char + up to 8 marks, each mark up to 4 bytes, plus null
    size_t max_out = len * (1 + 8 * 4) + 1;
    char *out = malloc(max_out);
    if (!out)
        return NULL;

    // Seed RNG once per run
    static int seeded = 0;
    if (!seeded)
    {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }

    size_t out_pos = 0;
    for (size_t i = 0; i < len && out_pos < max_out - 8; i++)
    {
        unsigned char c = (unsigned char)str[i];
        out[out_pos++] = c;

        if (!isprint(c))
            continue;

        int up = 1 + rand() % 3;
        int mid = rand() % 2;
        int down = 1 + rand() % 3;

        for (int j = 0; j < up && out_pos < max_out - 8; j++)
        {
            const char *mark = zalgo_up[rand() % (sizeof(zalgo_up) / sizeof(zalgo_up[0]))];
            size_t mlen = strlen(mark);
            memcpy(out + out_pos, mark, mlen);
            out_pos += mlen;
        }
        for (int j = 0; j < mid && out_pos < max_out - 8; j++)
        {
            const char *mark = zalgo_mid[rand() % (sizeof(zalgo_mid) / sizeof(zalgo_mid[0]))];
            size_t mlen = strlen(mark);
            memcpy(out + out_pos, mark, mlen);
            out_pos += mlen;
        }
        for (int j = 0; j < down && out_pos < max_out - 8; j++)
        {
            const char *mark = zalgo_down[rand() % (sizeof(zalgo_down) / sizeof(zalgo_down[0]))];
            size_t mlen = strlen(mark);
            memcpy(out + out_pos, mark, mlen);
            out_pos += mlen;
        }
    }
    out[out_pos] = '\0';
    return out;
}

int fossil_io_cstring_number_to_words(int num, char *buffer, size_t size)
{
    if (!buffer || size == 0)
        return -1;
    buffer[0] = '\0';

    if (num < 0 || num > 9999)
        return -1; // Limit to 0..9999

    if (num >= 1000)
    {
        int thousands = num / 1000;
        if (thousands < 0 || thousands > 19)
            return -1; // Prevent out-of-bounds access
        if (fossil_io_cstring_append_literal(buffer, size, units[thousands]) != 0 ||
            fossil_io_cstring_append_literal(buffer, size, " thousand") != 0)
            return -1;
        num %= 1000;
        if (num > 0 && fossil_io_cstring_append_literal(buffer, size, " ") != 0)
            return -1;
    }

    if (num > 0 || strlen(buffer) == 0)
    {
        if (fossil_io_cstring_number_to_words_inner(num, buffer, size) != 0)
            return -1;
    }

    return 0;
}

// Helper for words to number
static int fossil_io_word_to_value(const char *word)
{
    for (int i = 0; i < 20; i++)
        if (strcmp(word, units[i]) == 0)
            return i;
    for (int i = 2; i < 10; i++)
        if (strcmp(word, tens[i]) == 0)
            return i * 10;
    if (strcmp(word, "hundred") == 0)
        return -100; // multiplier
    if (strcmp(word, "thousand") == 0)
        return -1000; // multiplier
    return -1;        // not found
}

int fossil_io_cstring_number_from_words(const char *str, int *out)
{
    if (!str || !out)
        return -1;

    int total = 0, current = 0;

    char buffer[256];
    strncpy(buffer, str, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    // Lowercase and remove extra characters
    for (char *p = buffer; *p; ++p)
     *p = (char)tolower((unsigned char)*p);

    char *token = strtok(buffer, " -");
    while (token)
    {
        int val = fossil_io_word_to_value(token);
        if (val >= 0)
        {
            current += val;
        }
        else if (val == -100)
        { // hundred
            if (current == 0)
                return -1;
            current *= 100;
        }
        else if (val == -1000)
        { // thousand
            if (current == 0)
                return -1;
            total += current * 1000;
            current = 0;
        }
        else
        {
            return -1; // unknown word
        }
        token = strtok(NULL, " -");
    }

 *out = total + current;
    return 0;
}

cstring fossil_io_cstring_dup(ccstring str)
{
    if (!str)
        return NULL;
    size_t length;
    if (!fossil_io_cstring_checked_length(str, &length))
        return NULL;
    cstring new_str = (cstring)malloc(length + 1);
    if (new_str)
    {
        memcpy(new_str, str, length + 1);
    }
    return new_str;
}

cstring fossil_io_cstring_concat(ccstring s1, ccstring s2)
{
    if (!s1 || !s2)
        return NULL;
    size_t length1;
    size_t length2;
    if (!fossil_io_cstring_checked_length(s1, &length1) ||
        !fossil_io_cstring_checked_length(s2, &length2) ||
        length1 > FOSSIL_IO_CSTRING_MAX_LENGTH - length2)
        return NULL;
    cstring str = (cstring)malloc(length1 + length2 + 1);
    if (str)
    {
        memcpy(str, s1, length1);
        memcpy(str + length1, s2, length2 + 1);
    }
    return str;
}

size_t fossil_io_cstring_length(ccstring str)
{
    if (!str)
        return 0;
    return strlen(str);
}

int fossil_io_cstring_compare(ccstring s1, ccstring s2)
{
    if (!s1 || !s2)
        return -1;
    return strcmp(s1, s2);
}

void fossil_io_cstring_trim(cstring str)
{
    if (!str)
        return;
    size_t length = strlen(str);
    if (length == 0)
    {
        str[0] = '\0';
        return;
    }
    size_t start = 0;
    size_t end = length - 1;
    while (start < length && isspace((unsigned char)str[start]))
    {
        start++;
    }
    while (end > start && isspace((unsigned char)str[end]))
    {
        end--;
    }
    size_t count = end - start + 1;
    if (start > 0)
    {
        memmove(str, str + start, count);
    }
    str[count] = '\0';
}

cstring *fossil_io_cstring_split(ccstring str, char delimiter, size_t *count)
{
    if (!str || !count)
        return NULL;
 *count = 0;
    size_t length;
    if (!fossil_io_cstring_checked_length(str, &length))
        return NULL;
    size_t num_delimiters = 0;
    for (size_t i = 0; i < length; i++)
    {
        if (str[i] == delimiter)
        {
            num_delimiters++;
        }
    }
    if (num_delimiters == (size_t)-1 || num_delimiters + 1 > (size_t)-1 / sizeof(cstring))
        return NULL;
    size_t item_count = num_delimiters + 1;
    cstring *result = (cstring *)malloc(item_count * sizeof(cstring));
    if (result)
    {
        size_t start = 0;
        size_t index = 0;
        for (size_t i = 0; i < length; i++)
        {
            if (str[i] == delimiter)
            {
                size_t token_length = i - start;
                result[index] = (cstring)malloc(token_length + 1);
                if (result[index])
                {
                    memcpy(result[index], str + start, token_length);
                    result[index][token_length] = '\0';
                    start = i + 1;
                    index++;
                }
                else
                {
                    // Free previously allocated memory on error
                    for (size_t j = 0; j < index; j++)
                    {
                        free(result[j]);
                    }
                    free(result);
                    return NULL;
                }
            }
        }
        size_t token_length = length - start;
        result[index] = (cstring)malloc(token_length + 1);
        if (result[index])
        {
            memcpy(result[index], str + start, token_length);
            result[index][token_length] = '\0';
        }
        else
        {
            // Free previously allocated memory on error
            for (size_t j = 0; j < index; j++)
            {
                free(result[j]);
            }
            free(result);
            return NULL;
        }
     *count = item_count;
    }
    return result;
}

cstring fossil_io_cstring_replace(ccstring str, ccstring old, ccstring new_str)
{
    if (!str || !old || !new_str)
        return NULL;

    size_t length;
    size_t old_length;
    size_t new_length;
    if (!fossil_io_cstring_checked_length(str, &length) ||
        !fossil_io_cstring_checked_length(old, &old_length) ||
        !fossil_io_cstring_checked_length(new_str, &new_length))
        return NULL;

    // An empty search string has no replacement positions; return a copy.
    if (old_length == 0)
    {
        cstring result = (cstring)malloc(length + 1);
        if (result)
            memcpy(result, str, length + 1);
        return result;
    }

    size_t count = 0;
    size_t index = 0;
    while (index < length)
    {
        if (strstr(str + index, old) == str + index)
        {
            count++;
            index += old_length;
        }
        else
        {
            index++;
        }
    }

    size_t result_length;
    if (new_length >= old_length)
    {
        size_t growth = new_length - old_length;
        if (growth && count > (((size_t)-1 - length - 1) / growth))
            return NULL;
        result_length = length + count * growth;
    }
    else
    {
        result_length = length - count * (old_length - new_length);
    }

    cstring result = (cstring)malloc(result_length + 1);
    if (result)
    {
        index = 0;
        size_t start = 0;
        while (index < length)
        {
            if (strstr(str + index, old) == str + index)
            {
                memcpy(result + start, new_str, new_length);
                start += new_length;
                index += old_length;
            }
            else
            {
                result[start] = str[index];
                start++;
                index++;
            }
        }
        result[start] = '\0';
    }
    return result;
}

cstring fossil_io_cstring_to_upper(cstring str)
{
    if (!str)
        return NULL;
    size_t length = strlen(str);
    cstring result = (cstring)malloc(length + 1);
    if (result)
    {
        for (size_t i = 0; i < length; i++)
        {
            result[i] = toupper((unsigned char)str[i]);
        }
        result[length] = '\0';
    }
    return result;
}

cstring fossil_io_cstring_to_lower(cstring str)
{
    if (!str)
        return NULL;
    size_t length;
    if (!fossil_io_cstring_checked_length(str, &length))
        return NULL;
    cstring result = (cstring)malloc(length + 1);
    if (result)
    {
        for (size_t i = 0; i < length; i++)
        {
            result[i] = tolower((unsigned char)str[i]);
        }
        result[length] = '\0';
    }
    return result;
}

int fossil_io_cstring_starts_with(ccstring str, ccstring prefix)
{
    if (!str || !prefix)
        return 0;
    size_t str_length;
    if (!fossil_io_cstring_checked_length(str, &str_length) || str_length > FOSSIL_IO_CSTRING_MAX_LENGTH)
        return 0;
    size_t prefix_length = strlen(prefix);
    if (prefix_length > str_length)
    {
        return 0;
    }
    return strncmp(str, prefix, prefix_length) == 0;
}

int fossil_io_cstring_ends_with(ccstring str, ccstring suffix)
{
    if (!str || !suffix)
        return 0;
    size_t str_length = strlen(str);
    size_t suffix_length = strlen(suffix);
    if (suffix_length > str_length)
    {
        return 0;
    }
    return strncmp(str + str_length - suffix_length, suffix, suffix_length) == 0;
}

cstring fossil_io_cstring_substring(ccstring str, size_t start, size_t length)
{
    if (!str)
        return NULL;
    size_t str_length = strlen(str);
    if (start >= str_length)
    {
        return NULL;
    }
    cstring result = (cstring)malloc(length + 1);
    if (result)
    {
        size_t count = str_length - start;
        if (length < count)
        {
            count = length;
        }
        memcpy(result, str + start, count);
        result[count] = '\0';
    }
    return result;
}

cstring fossil_io_cstring_reverse(cstring str)
{
    if (!str)
        return NULL;
    size_t length;
    if (!fossil_io_cstring_checked_length(str, &length))
        return NULL;
    cstring result = (cstring)malloc(length + 1);
    if (result)
    {
        for (size_t i = 0; i < length; i++)
        {
            result[i] = str[length - i - 1];
        }
        result[length] = '\0';
    }
    return result;
}

int fossil_io_cstring_contains(ccstring str, ccstring substr)
{
    if (!str || !substr)
        return 0;
    return strstr(str, substr) != NULL;
}

cstring fossil_io_cstring_repeat(ccstring str, size_t count)
{
    if (!str || count == 0)
        return NULL;
    size_t length;
    if (!fossil_io_cstring_checked_length(str, &length) ||
        (length != 0 && count > FOSSIL_IO_CSTRING_MAX_LENGTH / length))
        return NULL;
    size_t new_length = length * count;
    cstring result = (cstring)malloc(new_length + 1);
    if (result)
    {
        for (size_t i = 0; i < count; i++)
        {
            memcpy(result + i * length, str, length);
        }
        result[new_length] = '\0';
    }
    return result;
}

cstring fossil_io_cstring_strip(ccstring str, char ch)
{
    if (!str)
        return NULL;
    size_t length;
    if (!fossil_io_cstring_checked_length(str, &length))
        return NULL;
    if (length == 0)
    {
        cstring result = (cstring)malloc(1);
        if (result)
            result[0] = '\0';
        return result;
    }
    size_t start = 0;
    size_t end = length - 1;
    while (start < length && str[start] == ch)
    {
        start++;
    }
    while (end > start && str[end] == ch)
    {
        end--;
    }
    size_t count = end - start + 1;
    cstring result = (cstring)malloc(count + 1);
    if (result)
    {
        memcpy(result, str + start, count);
        result[count] = '\0';
    }
    return result;
}

size_t fossil_io_cstring_count(ccstring str, ccstring substr)
{
    if (!str || !substr)
        return 0;
    size_t count = 0;
    size_t length = strlen(substr);
    if (length == 0)
        return 0;
    while ((str = strstr(str, substr)) != NULL)
    {
        count++;
        str += length;
    }
    return count;
}

cstring fossil_io_cstring_pad_left(ccstring str, size_t total_length, char pad_char)
{
    if (!str || total_length == 0 || total_length == (size_t)-1)
        return NULL;
    size_t length = strlen(str);
    if (length >= total_length)
    {
        return fossil_io_cstring_copy(str);
    }
    size_t pad_length = total_length - length;
    cstring result = (cstring)malloc(total_length + 1);
    if (result)
    {
        memset(result, pad_char, pad_length);
        memcpy(result + pad_length, str, length);
        result[total_length] = '\0';
    }
    return result;
}

cstring fossil_io_cstring_pad_right(ccstring str, size_t total_length, char pad_char)
{
    if (!str || total_length == 0 || total_length == (size_t)-1)
        return NULL;
    size_t length = strlen(str);
    if (length >= total_length)
    {
        return fossil_io_cstring_copy(str);
    }
    size_t pad_length = total_length - length;
    cstring result = (cstring)malloc(total_length + 1);
    if (result)
    {
        memcpy(result, str, length);
        memset(result + length, pad_char, pad_length);
        result[total_length] = '\0';
    }
    return result;
}

int fossil_io_cstring_icmp(ccstring str1, ccstring str2)
{
    // Handle NULL pointers: both NULL means equal, one NULL means less/greater
    if (str1 == str2)
        return 0;
    if (!str1)
        return (str2 && *str2) ? -1 : 0;
    if (!str2)
        return (*str1) ? 1 : 0;

    // Then check
    while (*str1 && *str2)
    {
        int c1 = tolower((unsigned char)*str1);
        int c2 = tolower((unsigned char)*str2);
        if (c1 != c2)
        {
            return c1 - c2;
        }
        str1++;
        str2++;
    }
    return tolower((unsigned char)*str1) - tolower((unsigned char)*str2);
}

int fossil_io_cstring_icontains(ccstring str, ccstring substr)
{
    if (!str || !substr || !*substr)
        return 0;
    size_t substr_len = strlen(substr);
    for (const char *p = str; *p; ++p)
    {
        size_t i = 0;
        while (i < substr_len &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)substr[i]))
        {
            i++;
        }
        if (i == substr_len)
        {
            return 1; // Found (case-insensitive)
        }
        if (!p[i])
            break;
    }
    return 0; // Not found
}

cstring fossil_io_cstring_format(ccstring format, ...)
{
    va_list args;
    va_start(args, format);
    va_list args_copy;
    va_copy(args_copy, args);

    int length = vsnprintf(NULL, 0, format, args);
    va_end(args);

    if (length < 0)
    {
        va_end(args_copy);
        return NULL;
    }

    char *buffer = malloc((size_t)length + 1);
    if (!buffer)
    {
        va_end(args_copy);
        return NULL;
    }

    vsnprintf(buffer, (size_t)length + 1, format, args_copy);
    va_end(args_copy);
    return buffer;
}

cstring fossil_io_cstring_join(ccstring *strings, size_t count, char delimiter)
{
    if (!strings || count == 0)
        return fossil_io_cstring_dup("");

    size_t total = 0;
    for (size_t i = 0; i < count; ++i)
    {
        total += strlen(strings[i]);
    }
    total += count - 1; // space for delimiters

    char *result = malloc(total + 1);
    if (!result)
        return NULL;

    size_t offset = 0;
    for (size_t i = 0; i < count; ++i)
    {
        size_t length = strlen(strings[i]);
        memcpy(result + offset, strings[i], length);
        offset += length;
        if (i != count - 1)
        {
            result[offset++] = delimiter;
        }
    }
    result[offset] = '\0';

    return result;
}

int fossil_io_cstring_index_of(ccstring str, ccstring substr)
{
    if (!str || !substr)
        return -1;
    const char *found = strstr(str, substr);
    return found ? (int)(found - str) : -1;
}

int fossil_io_cstring_equals(ccstring a, ccstring b)
{
    if (!a || !b)
        return 0;
    return strcmp(a, b) == 0;
}

int fossil_io_cstring_iequals(ccstring a, ccstring b)
{
    if (!a || !b)
        return 0;
    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

cstring fossil_io_cstring_escape_json(ccstring str)
{
    if (!str)
        return NULL;

    size_t len = strlen(str);
    size_t est = len * 2 + 1;
    char *escaped = malloc(est);
    if (!escaped)
        return NULL;

    char *dst = escaped;
    for (const char *src = str; *src; ++src)
    {
        switch (*src)
        {
        case '\"':
         *dst++ = '\\';
         *dst++ = '\"';
            break;
        case '\\':
         *dst++ = '\\';
         *dst++ = '\\';
            break;
        case '\n':
         *dst++ = '\\';
         *dst++ = 'n';
            break;
        case '\r':
         *dst++ = '\\';
         *dst++ = 'r';
            break;
        case '\t':
         *dst++ = '\\';
         *dst++ = 't';
            break;
        case '\b':
         *dst++ = '\\';
         *dst++ = 'b';
            break;
        case '\f':
         *dst++ = '\\';
         *dst++ = 'f';
            break;
        default:
         *dst++ = *src;
        }
    }
 *dst = '\0';
    return escaped;
}

cstring fossil_io_cstring_unescape_json(ccstring str)
{
    if (!str)
        return NULL;

    char *unescaped = malloc(strlen(str) + 1);
    if (!unescaped)
        return NULL;

    char *dst = unescaped;
    for (const char *src = str; *src; ++src)
    {
        if (*src == '\\')
        {
            ++src;
            switch (*src)
            {
            case 'n':
             *dst++ = '\n';
                break;
            case 'r':
             *dst++ = '\r';
                break;
            case 't':
             *dst++ = '\t';
                break;
            case 'b':
             *dst++ = '\b';
                break;
            case 'f':
             *dst++ = '\f';
                break;
            case '\\':
             *dst++ = '\\';
                break;
            case '\"':
             *dst++ = '\"';
                break;
            default:
             *dst++ = *src;
                break;
            }
        }
        else
        {
         *dst++ = *src;
        }
    }
 *dst = '\0';
    return unescaped;
}

cstring fossil_io_cstring_normalize_spaces(cstring str)
{
    if (!str)
        return NULL;

    size_t len = strlen(str);
    char *result = malloc(len + 1);
    if (!result)
        return NULL;

    int in_space = 0;
    char *dst = result;
    const char *src = str;

    // Skip leading spaces
    while (*src && isspace((unsigned char)*src))
    {
        src++;
    }

    for (; *src; ++src)
    {
        if (isspace((unsigned char)*src))
        {
            if (!in_space)
            {
             *dst++ = ' ';
                in_space = 1;
            }
        }
        else
        {
         *dst++ = *src;
            in_space = 0;
        }
    }

    // Trim trailing space
    if (dst > result && dst[-1] == ' ')
        dst--;
 *dst = '\0';

    return result;
}

cstring fossil_io_cstring_strip_quotes(ccstring str)
{
    if (!str)
        return NULL;
    size_t len = strlen(str);
    if (len < 2)
        return fossil_io_cstring_dup(str);

    if ((str[0] == '\'' && str[len - 1] == '\'') ||
        (str[0] == '"' && str[len - 1] == '"'))
    {
        char *result = malloc(len - 1); // len - 2 + 1
        if (!result)
            return NULL;
        memcpy(result, str + 1, len - 2);
        result[len - 2] = '\0';
        return result;
    }

    return fossil_io_cstring_dup(str);
}

cstring fossil_io_cstring_append(cstring *dest, ccstring src)
{
    if (!dest || !src)
        return NULL;

    const size_t max_len = (size_t)-1 - 1;

    if (*dest == NULL)
    {
        size_t add_len = strnlen(src, max_len);
        if (add_len == max_len)
            return NULL;

     *dest = malloc(add_len + 1);
        if (!*dest)
            return NULL;
        memcpy(*dest, src, add_len + 1);
        return *dest;
    }

    size_t old_len = strnlen(*dest, max_len);
    if (old_len == max_len)
        return NULL;

    size_t available = max_len - old_len;
    size_t add_len = strnlen(src, available);
    if (add_len == available)
        return NULL;

    char *new_str = realloc(*dest, old_len + add_len + 1);
    if (!new_str)
        return NULL;

    memcpy(new_str + old_len, src, add_len + 1); // includes null terminator
 *dest = new_str;
    return new_str;
}

// ============================================================================
// Secure String Functions
// ============================================================================

cstring fossil_io_cstring_create_safe(const char *init, size_t max_len)
{
    if (!init)
        return NULL;
    size_t len = strnlen(init, max_len);
    cstring result = (cstring)malloc(len + 1);
    if (!result)
        return NULL;
    memcpy(result, init, len);
    result[len] = '\0';
    return result;
}

void fossil_io_cstring_free_safe(cstring *str)
{
    if (str && *str)
    {
        fossil_io_cstring_free(*str);
     *str = NULL;
    }
}

cstring fossil_io_cstring_copy_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    size_t len = strnlen(str, max_len);
    cstring copy = (cstring)malloc(len + 1);
    if (!copy)
        return NULL;
    memcpy(copy, str, len);
    copy[len] = '\0';
    return copy;
}

cstring fossil_io_cstring_dup_safe(ccstring str, size_t max_len)
{
    return fossil_io_cstring_copy_safe(str, max_len);
}

cstring fossil_io_cstring_concat_safe(ccstring s1, ccstring s2, size_t max_len)
{
    if (!s1 || !s2)
        return NULL;
    size_t len1 = strnlen(s1, max_len);
    size_t len2 = strnlen(s2, max_len - len1);
    if (len1 + len2 > max_len)
        len2 = max_len - len1;
    cstring result = (cstring)malloc(len1 + len2 + 1);
    if (!result)
        return NULL;
    memcpy(result, s1, len1);
    memcpy(result + len1, s2, len2);
    result[len1 + len2] = '\0';
    return result;
}

size_t fossil_io_cstring_length_safe(ccstring str, size_t max_len)
{
    if (!str)
        return 0;
    return strnlen(str, max_len);
}

int fossil_io_cstring_compare_safe(ccstring s1, ccstring s2, size_t max_len)
{
    if (!s1 || !s2)
        return (s1 == s2) ? 0 : (s1 ? 1 : -1);
    return strncasecmp(s1, s2, max_len);
}

int fossil_io_cstring_append_safe(cstring *dest, ccstring src, size_t max_len)
{
    if (!dest || !src || !*dest)
        return -1;
    size_t current_len = strnlen(*dest, max_len);
    size_t append_len = strnlen(src, max_len - current_len);
    if (current_len + append_len >= max_len)
        return -1;
    fossil_io_cstring_append(dest, src);
    (*dest)[current_len + append_len] = '\0';
    return 0;
}

cstring fossil_io_cstring_trim_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    cstring copy = fossil_io_cstring_copy_safe(str, max_len);
    if (!copy)
        return NULL;

    // Trim left
    size_t start = 0;
    while (start < max_len && isspace((unsigned char)copy[start]))
        start++;

    // Trim right
    size_t end = strnlen(copy, max_len);
    while (end > start && isspace((unsigned char)copy[end - 1]))
        end--;

    size_t trimmed_len = end - start;
    cstring trimmed = (cstring)malloc(trimmed_len + 1);
    if (!trimmed)
    {
        free(copy);
        return NULL;
    }
    memcpy(trimmed, copy + start, trimmed_len);
    trimmed[trimmed_len] = '\0';
    free(copy);
    return trimmed;
}

cstring *fossil_io_cstring_split_safe(ccstring str, char delimiter, size_t *count, size_t max_len)
{
    if (!str || !count)
        return NULL;

    size_t n = 0;
    for (size_t i = 0; i < strnlen(str, max_len); i++)
    {
        if (str[i] == delimiter)
            n++;
    }
    n++; // number of substrings

    cstring *result = (cstring *)calloc(n, sizeof(cstring));
    if (!result)
        return NULL;

    size_t idx = 0;
    const char *start = str;
    size_t str_len = strnlen(str, max_len);
    for (size_t i = 0; i <= str_len; i++)
    {
        if (str[i] == delimiter || str[i] == '\0')
        {
            size_t len = &str[i] - start;
            if (len > str_len - (start - str))
                len = str_len - (start - str);
            if (len > max_len)
                len = max_len;
            result[idx++] = fossil_io_cstring_create_safe(start, len);
            start = &str[i + 1];
        }
    }
 *count = n;
    return result;
}

cstring fossil_io_cstring_replace_safe(ccstring str, ccstring old, ccstring new_str, size_t max_len)
{
    if (!str || !old || !new_str)
        return NULL;
    size_t str_len = strnlen(str, max_len);
    cstring result = fossil_io_cstring_create_safe(str, max_len);
    if (!result)
        return NULL;

    const char *pos = strstr(result, old);
    while (pos)
    {
        // compute lengths
        size_t prefix_len = pos - result;
        size_t old_len = strnlen(old, max_len);
        size_t new_len = strnlen(new_str, max_len);
        if (prefix_len + new_len > max_len)
            break;

        // perform replacement
        memmove(result + prefix_len + new_len, pos + old_len, str_len - prefix_len - old_len + 1);
        memcpy(result + prefix_len, new_str, new_len);

        pos = strstr(result + prefix_len + new_len, old);
    }
    result[max_len - 1] = '\0';
    return result;
}

// Upper/lower conversion
cstring fossil_io_cstring_to_upper_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    cstring copy = fossil_io_cstring_copy_safe(str, max_len);
    for (size_t i = 0; i < strnlen(copy, max_len); i++)
        copy[i] = toupper((unsigned char)copy[i]);
    return copy;
}

cstring fossil_io_cstring_to_lower_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    cstring copy = fossil_io_cstring_copy_safe(str, max_len);
    for (size_t i = 0; i < strnlen(copy, max_len); i++)
        copy[i] = tolower((unsigned char)copy[i]);
    return copy;
}

// Safe format string
cstring fossil_io_cstring_format_safe(size_t max_len, ccstring format, ...)
{
    if (!format)
        return NULL;
    cstring buffer = (cstring)malloc(max_len);
    if (!buffer)
        return NULL;
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, max_len, format, args);
    va_end(args);
    buffer[max_len - 1] = '\0';
    return buffer;
}

// Safe join
cstring fossil_io_cstring_join_safe(ccstring *strings, size_t count, char delimiter, size_t max_len)
{
    if (!strings || count == 0)
        return NULL;
    cstring result = fossil_io_cstring_create_safe("", max_len);
    for (size_t i = 0; i < count; i++)
    {
        if (i > 0)
        {
            char delim_str[2] = {delimiter, '\0'};
            fossil_io_cstring_append_safe(&result, delim_str, max_len);
        }
        fossil_io_cstring_append_safe(&result, strings[i], max_len);
    }
    return result;
}

// JSON escape/unescape
cstring fossil_io_cstring_escape_json_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    cstring result = fossil_io_cstring_create_safe("", max_len);
    for (size_t i = 0; i < strnlen(str, max_len); i++)
    {
        char ch = str[i];
        if (ch == '"' || ch == '\\')
            fossil_io_cstring_append_safe(&result, "\\", max_len);
        char tmp[2] = {ch, 0};
        fossil_io_cstring_append_safe(&result, tmp, max_len);
    }
    return result;
}

cstring fossil_io_cstring_unescape_json_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    cstring result = fossil_io_cstring_create_safe("", max_len);
    for (size_t i = 0; i < strnlen(str, max_len); i++)
    {
        if (str[i] == '\\' && i + 1 < max_len)
        {
            i++;
            char tmp[2] = {str[i], 0};
            fossil_io_cstring_append_safe(&result, tmp, max_len);
        }
        else
        {
            char tmp[2] = {str[i], 0};
            fossil_io_cstring_append_safe(&result, tmp, max_len);
        }
    }
    return result;
}

/**---------------- Substring ---------------- */
cstring fossil_io_cstring_substring_safe(ccstring str, size_t start, size_t length, size_t max_len)
{
    if (!str)
        return NULL;
    size_t str_len = strnlen(str, max_len);
    if (start >= str_len)
        return fossil_io_cstring_create_safe("", max_len);
    if (start + length > str_len)
        length = str_len - start;
    if (length > max_len)
        length = max_len;
    return fossil_io_cstring_create_safe(str + start, length);
}

/**---------------- Reverse ---------------- */
cstring fossil_io_cstring_reverse_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    size_t len = strnlen(str, max_len);
    cstring copy = fossil_io_cstring_copy_safe(str, len);
    if (!copy)
        return NULL;
    for (size_t i = 0; i < len / 2; i++)
    {
        char tmp = copy[i];
        copy[i] = copy[len - 1 - i];
        copy[len - 1 - i] = tmp;
    }
    copy[len] = '\0';
    return copy;
}

/**---------------- Contains ---------------- */
int fossil_io_cstring_contains_safe(ccstring str, ccstring substr, size_t max_len)
{
    if (!str || !substr)
        return 0;
    size_t len_str = strnlen(str, max_len);
    size_t len_sub = strnlen(substr, max_len);
    if (len_sub > len_str)
        return 0;
    return strstr(str, substr) != NULL;
}

/**---------------- Repeat ---------------- */
cstring fossil_io_cstring_repeat_safe(ccstring str, size_t count, size_t max_len)
{
    if (!str || count == 0)
        return fossil_io_cstring_create_safe("", max_len);
    size_t len = strnlen(str, max_len);
    if (len * count > max_len)
        count = max_len / len;
    cstring result = fossil_io_cstring_create_safe("", max_len);
    for (size_t i = 0; i < count; i++)
    {
        fossil_io_cstring_append_safe(&result, str, max_len);
    }
    return result;
}

/**---------------- Strip Character ---------------- */
cstring fossil_io_cstring_strip_safe(ccstring str, char ch, size_t max_len)
{
    if (!str)
        return NULL;
    size_t len = strnlen(str, max_len);
    size_t start = 0, end = len;
    while (start < end && str[start] == ch)
        start++;
    while (end > start && str[end - 1] == ch)
        end--;
    return fossil_io_cstring_substring_safe(str, start, end - start, max_len);
}

/**---------------- Count Substring ---------------- */
size_t fossil_io_cstring_count_safe(ccstring str, ccstring substr, size_t max_len)
{
    if (!str || !substr)
        return 0;
    size_t count = 0;
    size_t len_sub = strnlen(substr, max_len);
    if (len_sub == 0)
        return 0;

    const char *p = str;
    size_t remaining = strnlen(str, max_len);
    while (remaining >= len_sub)
    {
        const char *found = strstr(p, substr);
        if (!found)
            break;
        count++;
        remaining -= (found - p + len_sub);
        p = found + len_sub;
    }
    return count;
}

/**---------------- Pad Left ---------------- */
cstring fossil_io_cstring_pad_left_safe(ccstring str, size_t total_length, char pad_char, size_t max_len)
{
    if (!str)
        return NULL;
    size_t len = strnlen(str, max_len);
    if (total_length > max_len)
        total_length = max_len;
    if (len >= total_length)
        return fossil_io_cstring_substring_safe(str, 0, total_length, max_len);

    cstring result = fossil_io_cstring_create_safe("", max_len);
    char pad_str[2] = {pad_char, '\0'};
    for (size_t i = 0; i < total_length - len; i++)
        fossil_io_cstring_append_safe(&result, pad_str, max_len);
    fossil_io_cstring_append_safe(&result, str, max_len);
    return result;
}

/**---------------- Pad Right ---------------- */
cstring fossil_io_cstring_pad_right_safe(ccstring str, size_t total_length, char pad_char, size_t max_len)
{
    if (!str)
        return NULL;
    size_t len = strnlen(str, max_len);
    cstring result = fossil_io_cstring_create_safe(str, len);
    char pad_str[2] = {pad_char, '\0'};
    for (size_t i = len; i < total_length; i++)
        fossil_io_cstring_append_safe(&result, pad_str, max_len);
    return result;
    return result;
}

/**---------------- Starts With ---------------- */
int fossil_io_cstring_starts_with_safe(ccstring str, ccstring prefix, size_t max_len)
{
    if (!str || !prefix)
        return 0;
    size_t len_prefix = strnlen(prefix, max_len);
    size_t len_str = strnlen(str, max_len);
    if (len_prefix > len_str)
        return 0;
    return strncmp(str, prefix, len_prefix) == 0;
}

/**---------------- Ends With ---------------- */
int fossil_io_cstring_ends_with_safe(ccstring str, ccstring suffix, size_t max_len)
{
    if (!str || !suffix)
        return 0;
    size_t len_suffix = strnlen(suffix, max_len);
    size_t len_str = strnlen(str, max_len);
    if (len_suffix == 0 || len_suffix > len_str)
        return 0;
    return strncmp(str + len_str - len_suffix, suffix, len_suffix) == 0;
}

/**---------------- Equals / Case-insensitive Equals ---------------- */
int fossil_io_cstring_equals_safe(ccstring a, ccstring b, size_t max_len)
{
    if (!a || !b)
        return 0;
    return strncmp(a, b, max_len) == 0;
}

int fossil_io_cstring_iequals_safe(ccstring a, ccstring b, size_t max_len)
{
    if (!a || !b)
        return 0;
    for (size_t i = 0; i < max_len && a[i] && b[i]; i++)
    {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
        if (a[i + 1] == '\0' && b[i + 1] == '\0')
            break;
    }
    return 1;
}

/**---------------- Case-insensitive Contains ---------------- */
int fossil_io_cstring_icontains_safe(ccstring str, ccstring substr, size_t max_len)
{
    if (!str || !substr)
        return 0;
    size_t len_str = strnlen(str, max_len);
    size_t len_sub = strnlen(substr, max_len);
    if (len_sub > len_str)
        return 0;
    for (size_t i = 0; i <= len_str - len_sub; i++)
    {
        size_t j;
        for (j = 0; j < len_sub; j++)
        {
            if (tolower((unsigned char)str[i + j]) != tolower((unsigned char)substr[j]))
                break;
        }
        if (j == len_sub)
            return 1;
    }
    return 0;
}

/**---------------- Strip Quotes ---------------- */
cstring fossil_io_cstring_strip_quotes_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    size_t len = strnlen(str, max_len);
    if (len < 2)
        return fossil_io_cstring_copy_safe(str, max_len);
    if ((str[0] == '"' && str[len - 1] == '"') || (str[0] == '\'' && str[len - 1] == '\''))
    {
        return fossil_io_cstring_substring_safe(str, 1, len - 2, max_len);
    }
    return fossil_io_cstring_copy_safe(str, max_len);
}

/**---------------- Normalize Spaces ---------------- */
cstring fossil_io_cstring_normalize_spaces_safe(ccstring str, size_t max_len)
{
    if (!str)
        return NULL;
    cstring result = fossil_io_cstring_create_safe("", max_len);
    int in_space = 0;
    for (size_t i = 0; i < strnlen(str, max_len); i++)
    {
        if (isspace((unsigned char)str[i]))
        {
            if (!in_space)
            {
                fossil_io_cstring_append_safe(&result, " ", max_len);
                in_space = 1;
            }
        }
        else
        {
            char tmp[2] = {str[i], 0};
            fossil_io_cstring_append_safe(&result, tmp, max_len);
            in_space = 0;
        }
    }
    return result;
}

/**---------------- Index Of ---------------- */
int fossil_io_cstring_index_of_safe(ccstring str, ccstring substr, size_t max_len)
{
    if (!str || !substr)
        return -1;
    const char *found = strstr(str, substr);
    if (!found)
        return -1;
    size_t idx = found - str;
    return (idx < max_len) ? (int)idx : -1;
}
