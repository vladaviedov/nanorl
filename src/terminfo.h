/**
 * @file terminfo.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 2.0.4
 * @date 2024-2026
 * @license LGPLv3.0
 * @brief terminfo parser.
 */
#pragma once

#include <stdbool.h>

#include "escape.h"

/**
 * @enum terminfo_input
 * Internal identifiers for terminfo input sequences.
 */
typedef enum {
	TII_KEY_LEFT,
	TII_KEY_RIGHT,
	TII_KEY_BACKSPACE,
	TII_KEY_HOME,
	TII_KEY_END,
	TII_KEY_DELETE,
} terminfo_input;

/**
 * @def TII_COUNT
 * Total entries in @ref terminfo_input.
 */
#define TII_COUNT 6

typedef nrl_escape terminfo_custom;

/**
 * @def TIC_COUNT
 * Total entries in @ref nrl_escape.
 */
#define TIC_COUNT 29

/**
 * @enum terminfo_output
 * Internal identifiers for terminfo output sequences.
 */
typedef enum {
	TIO_CARRIAGE_RETURN,
	TIO_CURSOR_DOWN,
	TIO_CURSOR_LEFT,
	TIO_CURSOR_RIGHT,
	TIO_CURSOR_UP,
	TIO_KEYPAD_LOCAL,
	TIO_KEYPAD_XMIT,
	TIO_PARM_DOWN_CURSOR,
	TIO_PARM_LEFT_CURSOR,
	TIO_PARM_RIGHT_CURSOR,
	TIO_PARM_UP_CURSOR,
	TIO_SCROLL_FORWARD,
} terminfo_output;

/**
 * @def TIO_COUNT
 * Total entries in @ref terminfo_output.
 */
#define TIO_COUNT 12

/**
 * @enum terminfo_special
 * Internal identifiers for terminfo special sequences.
 */
typedef enum {
	TIS_CURSOR_ADDRESS,
	TIS_USER6,
	TIS_USER7,
} terminfo_special;

/**
 * @def TIS_COUNT
 * Total entries in @ref terminfo_special.
 */
#define TIS_COUNT 3

/**
 * @enum terminfo_smart_level
 * Measures a terminal's "smartness"
 *
 * @var terminfo_smart_level::TISL_APPEND_ONLY
 * No capabilities at all; destination is append only.
 *
 * @var terminfo_smart_level::TISL_DUMB
 * Carriage return & scroll only.
 *
 * @var terminfo_smart_level::TISL_STEP
 * Omnidirectional stepping implemented.
 *
 * @var terminfo_smart_level::TISL_PARAMETRIC
 * Omnidirectional parametric stepping implemented.
 *
 * @var terminfo_smart_level::TISL_CURSOR
 * Absolute cursor positioning implemented.
 *
 * @var terminfo_smart_level::TISL_FULL
 * Union of TISL_PARAMETRIC and TISL_CURSOR.
 */
typedef enum {
	TISL_APPEND_ONLY,
	TISL_DUMB,
	TISL_STEP,
	TISL_PARAMETRIC,
	TISL_CURSOR,
	TISL_FULL,
} terminfo_smart_level;

/**
 * @brief Find and load terminfo data for the user's terminal.
 *
 * @return true - Success.\n
 *         false - Failed to load.
 */
bool nrl_load_terminfo(void);

/**
 * @brief Get ASCII string for input escape sequence.
 *
 * @param[in] id - Interal identifier.
 * @return ASCII representation, null-terminated string.
 * @note Should only be called after nrl_load_terminfo.
 */
const char *nrl_lookup_input(terminfo_input id);

/**
 * @brief Get ASCII string for configuratble input escape sequence.
 *
 * @param[in] id - Interal identifier.
 * @return ASCII representation, null-terminated string.
 * @note Should only be called after nrl_load_terminfo.
 */
const char *nrl_lookup_custom(terminfo_custom id);

/**
 * @brief Get ASCII string for output escape sequence.
 *
 * @param[in] id - Interal identifier.
 * @return ASCII representation, null-terminated string.
 * @note Should only be called after nrl_load_terminfo.
 */
const char *nrl_lookup_output(terminfo_output id);

/**
 * @brief Get ASCII string for special escape sequence.
 *
 * @param[in] id - Interal identifier.
 * @return ASCII representation, null-terminated string.
 * @note Should only be called after nrl_load_terminfo.
 */
const char *nrl_lookup_special(terminfo_special id);

/**
 * @brief Measure terminal "smartness".
 *
 * @return Terminal "smartness" level (see @ref terminfo_smart_level).
 */
terminfo_smart_level nrl_term_smartness(void);
