/**
 * @file terminfo.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 2.0.4
 * @date 2024-2026
 * @license LGPLv3.0
 * @brief terminfo parser.
 */
#define _POSIX_C_SOURCE 200809L
#include "terminfo.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "fastload.h"

/**
 * @def MAGIC_INT16
 * Legacy format magic number. Entry uses 16-bit numbers.
 * @note Reference: 'man term'
 */
#define MAGIC_INT16 0432

/**
 * @def MAGIC_INT32
 * Extended format magic number. Entry uses 32-bit numbers.
 * @note Reference: 'man term'
 */
#define MAGIC_INT32 01036

/**
 * @var sysdb_path
 * Locations of the system terminfo databases. At least one macro should be
 * enabled during compilation.
 * @note Reference: 'man terminfo'
 */
static const char *sysdb_path[] = {

#if TERMINFO_COMMON == 1
	"/usr/share/terminfo/",
#endif // TERMINFO_COMMON

#if TERMINFO_DEBIAN == 1
	"/etc/terminfo",
	"/lib/terminfo",
#endif // TERMINFO_DEBIAN

#if TERMINFO_FREEBSD == 1
	"/usr/share/etc/terminfo",
#endif // TERMINFO_FREEBSD

#if TERMINFO_NETBSD == 1
	"/usr/share/misc/terminfo",
#endif // TERMINFO_NETBSD

	NULL,
};

/**
 * @var input_seq_indices
 * Indices into the strings terminfo array for input escape sequences.
 * @note Reference: ncurses source 'include/Caps' or generated 'term.h'
 */
static const uint32_t input_seq_indices[] = {
	79u,  // key_left
	83u,  // key_right
	55u,  // key_backspace
	76u,  // key_home
	164u, // key_end
	59u,  // key_dc
};

/**
 * @var custom_seq_indices
 * Indices into the strings terminfo array for input escape sequences.
 * @note Reference: ncurses source 'include/Caps' or generated 'term.h'
 */
static const uint32_t custom_seq_indices[] = {
	56u,  // key_catab
	57u,  // key_clear
	58u,  // key_ctab
	60u,  // key_dl
	61u,  // key_down
	62u,  // key_eic
	63u,  // key_eol
	64u,  // key_eos
	65u,  // key_f0
	66u,  // key_f1
	68u,  // key_f2
	69u,  // key_f3
	70u,  // key_f4
	71u,  // key_f5
	72u,  // key_f6
	73u,  // key_f7
	74u,  // key_f8
	75u,  // key_f9
	67u,  // key_f10
	77u,  // key_ic
	78u,  // key_il
	80u,  // key_ll
	81u,  // key_npage
	82u,  // key_ppage
	84u,  // key_sf
	85u,  // key_sr
	86u,  // key_stab
	87u,  // key_up
	134u, // tab
};

/**
 * @var output_seq_indices
 * Indices into the strings terminfo array for output escape sequences.
 * @note Reference: ncurses source 'include/Caps' or generated 'term.h'
 */
static const uint32_t output_seq_indices[] = {
	2u,   // carriage_return
	11u,  // cursor_down
	14u,  // cursor_left
	17u,  // cursor_right
	19u,  // cursor_up
	88u,  // keypad_local
	89u,  // keypad_xmit
	107u, // parm_down_cursor
	111u, // parm_left_cursor
	112u, // parm_right_cursor
	114u, // parm_up_cursor
	129u, // scroll_forward
};

/**
 * @var special_seq_indices
 * Indices into the strings terminfo array for special escape sequences.
 * @note Reference: ncurses source 'include/Caps' or generated 'term.h'
 */
static const uint32_t special_seq_indices[] = {
	10u,  // cursor_address
	293u, // user6
	294u, // user7
};

static bool attempted_load = false;
static bool load_result = false;

static char *inputs[TII_COUNT] = { NULL };
static char *customs[TIC_COUNT] = { NULL };
static char *outputs[TIO_COUNT] = { NULL };
static char *specials[TIS_COUNT] = { NULL };

static FILE *find_entry(const char *term);
static FILE *try_open(const char *db_path, const char *term);
static bool parse(FILE *terminfo);
static void lookup_strings(const int16_t *strings,
						   uint32_t strings_len,
						   const char *strings_table,
						   uint32_t strings_table_len,
						   const uint32_t *indices,
						   uint32_t length,
						   char **buf);

#if DEBUG == 1
static void dump_table(char **table, uint32_t len);
static void dump_tables(const char *term);
#endif // DEBUG

bool nrl_load_terminfo(void) {
	if (attempted_load) {
		return load_result;
	}

	attempted_load = true;

	const char *env_term = getenv("TERM");
	if (env_term == NULL) {
		fprintf(stderr, "[nanorl] warning: $TERM is not set\n");
		return false;
	}

#if FASTLOAD == 1
	if (strstr(env_term, "xterm")) {
		nrl_fl_xterm((char **)&inputs, (char **)&customs, (char **)&outputs,
					 (char **)&specials);
		load_result = true;
#if DEBUG == 1
		dump_tables(env_term);
#endif // DEBUG

		return true;
	}
#endif // FASTLOAD

	FILE *terminfo = find_entry(env_term);
	if (terminfo == NULL) {
		return false;
	}

	load_result = parse(terminfo);
	fclose(terminfo);
#if DEBUG == 1
	dump_tables(env_term);
#endif // DEBUG

	return load_result;
}

const char *nrl_lookup_input(terminfo_input id) {
	return inputs[id];
}

const char *nrl_lookup_custom(terminfo_custom id) {
	return customs[id];
}

const char *nrl_lookup_output(terminfo_output id) {
	return outputs[id];
}

const char *nrl_lookup_special(terminfo_special id) {
	return specials[id];
}

bool nrl_term_is_smart(void) {
	return specials[TIS_CURSOR_ADDRESS] && specials[TIS_USER6]
		   && specials[TIS_USER7];
}

terminfo_smart_level nrl_term_smartness(void) {
	// Check most complex capabilities first
	bool parametric = outputs[TIO_PARM_LEFT_CURSOR] != NULL
					  && outputs[TIO_PARM_RIGHT_CURSOR] != NULL
					  && outputs[TIO_PARM_UP_CURSOR] != NULL
					  && outputs[TIO_PARM_DOWN_CURSOR] != NULL;
	bool cursor = specials[TIS_CURSOR_ADDRESS] != NULL
				  && specials[TIS_USER6] != NULL && specials[TIS_USER7] != NULL;

	if (parametric && cursor) {
		return TISL_FULL;
	}
	if (parametric) {
		return TISL_PARAMETRIC;
	}
	if (cursor) {
		return TISL_CURSOR;
	}

	// Now check single-step
	bool step
		= outputs[TIO_CURSOR_LEFT] != NULL && outputs[TIO_CURSOR_RIGHT] != NULL
		  && outputs[TIO_CURSOR_UP] != NULL && outputs[TIO_CURSOR_DOWN] != NULL;

	if (step) {
		return TISL_STEP;
	}

	// Last resort - check if we at least have CR and IND
	bool dumb = outputs[TIO_CARRIAGE_RETURN] != NULL
				&& outputs[TIO_SCROLL_FORWARD] != NULL;

	if (dumb) {
		return TISL_DUMB;
	}

	// True append-only destination
	return TISL_APPEND_ONLY;
}

/** Static */

/**
 * @brief Find the terminfo entry for the given terminal.
 *
 * @param[in] term - Terminal name.
 * @return Open file or NULL (if does not exist).
 */
static FILE *find_entry(const char *term) {
	// $TERMINFO
	const char *env_terminfo = getenv("TERMINFO");
	if (env_terminfo != NULL) {
		FILE *entry = try_open(env_terminfo, term);
		if (entry != NULL) {
			return entry;
		}
	}

	// $HOME/.terminfo
	const char *env_home = getenv("HOME");
	if (env_home != NULL) {
		uint32_t db_path_len = strlen(env_home) + strlen("/.terminfo") + 1;
		char db_path[db_path_len];
		sprintf(db_path, "%s/.terminfo", env_home);

		FILE *entry = try_open(db_path, term);
		if (entry != NULL) {
			return entry;
		}
	}

	// $TERMINFO_DIRS
	const char *env_terminfo_dirs = getenv("TERMINFO_DIRS");
	if (env_terminfo_dirs != NULL) {
		char *copy = strdup(env_terminfo_dirs);

		// Directories are colon-separated
		char *dir = strtok(copy, ":");
		while (dir != NULL) {
			FILE *entry = try_open(dir, term);
			if (entry != NULL) {
				free(copy);
				return entry;
			}

			dir = strtok(NULL, ":");
		}

		free(copy);
	}

	// System databases
	const char **sysdb_trav = sysdb_path;
	const char *sysdb;
	while ((sysdb = *sysdb_trav++) != NULL) {
		FILE *entry = try_open(sysdb, term);
		if (entry != NULL) {
			return entry;
		}
	}

	return NULL;
}

/**
 * @brief Try opening the entry in a certain terminfo database directory.
 *
 * @param[in] db_path - Path to database.
 * @param[in] term - Terminal name.
 * @return Open file or NULL (if does not exist).
 */
static FILE *try_open(const char *db_path, const char *term) {
	// Path format: TERMINFO/FIRST_LETTER/TERMINAL \0
	uint32_t length = strlen(db_path) + 3 + strlen(term) + 1;
	char full_path[length];
	snprintf(full_path, length, "%s/%c/%s", db_path, term[0], term);

	return fopen(full_path, "r");
}

/**
 * @brief Parse terminfo entry.
 *
 * @param[in] terminfo - Terminfo file.
 * @return true - Success.\n
 *         false - Failed to parse.
 */
static bool parse(FILE *terminfo) {
	// Parse header
	// Reference: 'man term'
	uint16_t header[6];
	if (fread(header, sizeof(uint16_t), 6, terminfo) != 6) {
		fprintf(stderr, "[nanorl] error: corrupted terminfo entry\n");
		fprintf(stderr, "[nanorl] warning: continuning in dumb mode\n");
		return false;
	}

	uint32_t number_size;
	switch (header[0]) {
	case MAGIC_INT16:
		number_size = sizeof(int16_t);
		break;
	case MAGIC_INT32:
		number_size = sizeof(int32_t);
		break;
	default:
		return false;
	}

	uint32_t string_start = header[1] + header[2];
	// Extra padding byte
	if (string_start & 1) {
		string_start++;
	}
	string_start += number_size * header[3];

	// Load strings section
	if (fseek(terminfo, string_start, SEEK_CUR) < 0) {
		fprintf(stderr, "[nanorl] error: corrupted terminfo entry\n");
		fprintf(stderr, "[nanorl] warning: continuning in dumb mode\n");
		return false;
	}
	uint32_t strings_len = header[4];
	int16_t strings[strings_len];
	if (fread(strings, sizeof(int16_t), header[4], terminfo) != header[4]) {
		fprintf(stderr, "[nanorl] error: corrupted terminfo entry\n");
		fprintf(stderr, "[nanorl] warning: continuning in dumb mode\n");
		return false;
	}

	// Load strings table
	uint32_t strings_table_len = header[5];
	char strings_table[strings_table_len];
	if (fread(strings_table, sizeof(char), header[5], terminfo) != header[5]) {
		fprintf(stderr, "[nanorl] error: corrupted terminfo entry\n");
		fprintf(stderr, "[nanorl] warning: continuning in dumb mode\n");
		return false;
	}

	// Lookup all relevant capability
	lookup_strings(strings, strings_len, strings_table, strings_table_len,
				   input_seq_indices, TII_COUNT, inputs);
	lookup_strings(strings, strings_len, strings_table, strings_table_len,
				   output_seq_indices, TIO_COUNT, outputs);
	lookup_strings(strings, strings_len, strings_table, strings_table_len,
				   special_seq_indices, TIS_COUNT, specials);

#if CUSTOM_ESCAPES == 1
	lookup_strings(strings, strings_len, strings_table, strings_table_len,
				   custom_seq_indices, TIC_COUNT, customs);
#endif // CUSTOM_ESCAPES

	return true;
}

/**
 * @brief Lookup requested strings in the terminfo data.
 *
 * @param[in] strings - terminfo file strings section.
 * @param[in] strings_len - Length of 'strings'.
 * @param[in] strings_table - terminfo file strings table.
 * @param[in] strings_table_len - Length of 'strings_table'.
 * @param[in] indices - Requested string indices.
 * @param[in] length - Length of 'indices'.
 * @param[out] buf - Looked up data will be placed here.
 */
static void lookup_strings(const int16_t *strings,
						   uint32_t strings_len,
						   const char *strings_table,
						   uint32_t strings_table_len,
						   const uint32_t *indices,
						   uint32_t length,
						   char **buf) {
	for (uint32_t i = 0; i < length; i++) {
		// Safely extract index from 'strings'
		if (indices[i] >= strings_len) {
			buf[i] = NULL;
			continue;
		}
		int16_t offset = strings[indices[i]];

		// Safely extract value from 'strings_table'
		if (offset < 0 || (uint32_t)offset >= strings_table_len) {
			buf[i] = NULL;
			continue;
		}
		const char *sequence = strings_table + offset;

		// Check if it empty or goes out-of-bounds
		uint32_t remaining_len = strings_table_len - (uint32_t)offset;
		uint32_t sequence_len = strnlen(sequence, remaining_len);
		if (sequence_len == 0 || sequence_len == remaining_len) {
			buf[i] = NULL;
			continue;
		}

		buf[i] = strdup(sequence);
	}
}

#if DEBUG == 1
#include <c-utils/uchar.h>
#include <c-utils/ustring.h>

#include "io.h"

/**
 * @brief Dump a stored terminfo table.
 *
 * @param[in] term - Terminal name.
 */
static void dump_table(char **table, uint32_t len) {
	for (uint32_t i = 0; i < len; i++) {
		const char *raw = table[i];
		if (raw == NULL) {
			printf("NULL,\n");
			continue;
		}

		uchar *conv = utf8_decode(raw, NULL);

		printf("\"");
		uint32_t str_len = ustrlen(conv);
		for (uint32_t j = 0; j < str_len; j++) {
			input_buf buf;
			bool is_ctrl = nrl_io_parse_control(conv[j], &buf);
			if (is_ctrl) {
				putchar(buf.text[0]);
				putchar(buf.text[1]);
			} else {
				putchar((char)conv[j]);
			}
		}
		printf("\",\n");
	}
}

/**
 * @brief Dump loaded terminfo results.
 *
 * @param[in] term - Terminal name.
 */
static void dump_tables(const char *term) {
	printf("Terminal: %s\n", term);

	printf("Inputs table\n");
	printf("============\n");
	dump_table(inputs, TII_COUNT);
	printf("============\n");

	printf("Outputs table\n");
	printf("============\n");
	dump_table(outputs, TIO_COUNT);
	printf("============\n");

	printf("Specials table\n");
	printf("============\n");
	dump_table(specials, TIS_COUNT);
	printf("============\n");

#if CUSTOM_ESCAPES == 1
	printf("Customs table\n");
	printf("============\n");
	dump_table(customs, TIC_COUNT);
	printf("============\n");
#endif // CUSTOM_ESCAPES
}
#endif // DEBUG
