#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flags.h"

// --- INTERNALS ---
static FlagRegistration* registered_flags;

static cstring copy_string(const cstring source) {
	size_t length = strlen(source);
	if (length == SIZE_MAX) {
		return NULL;
	}

	cstring copy = malloc(length + 1);
	if (copy != NULL) {
		memcpy(copy, source, length + 1);
	}
	return copy;
}

static bool is_flag_argument(const cstring argument) {
	return argument[0] == '-';
}

static const cstring strip_prefix(const cstring value, const cstring prefix) {
	size_t prefix_length = strlen(prefix);
	return (strncmp(value, prefix, prefix_length) == 0)? value + prefix_length : value;
}

static bool is_help_argument(const cstring argument) {
	return strcmp(argument, "--help") == 0 || strcmp(argument, "-h") == 0;
}

static void print_flag_help(const CLIFlag* flag) {
	printf("  (--%s | -%s) %c", strip_prefix(flag->name, "--"),
		strip_prefix(flag->abbreviation, "-"), flag->optional_args ? '[' : '<');
	if (flag->argument_count == SIZE_MAX) {
		printf("any");
	} else {
		printf("%zu", flag->argument_count);
	}
	printf("%c - %s\n", flag->optional_args ? ']' : '>', flag->description);
}

static int print_help(void) {
	size_t registration_count = 0;
	size_t required_count = 0;
	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		registration_count++;
		if (registration->flag->is_required_flag) {
			required_count++;
		}
	}

	if (registration_count > SIZE_MAX / sizeof(CLIFlag*)) {
		fprintf(stderr, "Too many registered flags to print help\n");
		return 1;
	}
	CLIFlag** flags = (registration_count == 0)? NULL : malloc(registration_count * sizeof(CLIFlag*));
	if (registration_count > 0 && flags == NULL) {
		fprintf(stderr, "Failed to allocate memory while printing help\n");
		return 1;
	}

	size_t index = registration_count;
	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		flags[--index] = registration->flag;
	}

	if (required_count > 0) {
		printf("Required Flags:\n");
		for (index = 0; index < registration_count; index++) {
			CLIFlag* flag = flags[index];
			if (flag->is_required_flag) {
				print_flag_help(flag);
			}
		}
	}

	printf("Optional Flags:\n");
	printf("  (--help | -h) [0] - Print this help message\n");
	for (index = 0; index < registration_count; index++) {
		CLIFlag* flag = flags[index];
		if (!flag->is_required_flag) {
			print_flag_help(flag);
		}
	}

	free(flags);
	return HELP_FLAG;
}

static FlagRegistration* find_registration(const cstring argument) {
	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		const cstring name = strip_prefix(registration->flag->name, "--");
		const cstring abbreviation = strip_prefix(registration->flag->abbreviation, "-");

		if ((strncmp(argument, "--", 2) == 0 && strcmp(argument + 2, name) == 0) ||
			(strncmp(argument, "-", 1) == 0 && argument[1] != '-' && strcmp(argument + 1, abbreviation) == 0)) {
			return registration;
		}
	}
	return NULL;
}

static void reset_seen_flags(void) {
	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		registration->seen = false;
	}
}

static void free_default_values(cstring* values, size_t count) {
	for (size_t index = 0; index < count; index++) {
		free(values[index]);
	}
	free(values);
}

static void free_parsed_flags(ParsedFlag* parsed_flags, int parsed_count) {
	for (int index = 0; index < parsed_count; index++) {
		free(parsed_flags[index].owned_arguments);
	}
	free(parsed_flags);
}

// --- PUBLIC API ---

CLIFlag* flags_new(const cstring full_name, const cstring abbreviation, const cstring description, size_t arg_count, bool optional_args, bool is_required_flag, void (*flag_fn)(int count, cstring* args)) {
	if (full_name == NULL || full_name[0] == '\0' || abbreviation == NULL || abbreviation[0] == '\0' ||
		description == NULL || flag_fn == NULL) {
		return NULL;
	}
	if (strcmp(strip_prefix(full_name, "--"), "help") == 0 ||
		strcmp(strip_prefix(abbreviation, "-"), "h") == 0) {
		return NULL;
	}

	CLIFlag* temp = malloc(sizeof(CLIFlag));
	if (temp == NULL) {
		return NULL;
	}

	temp->name = copy_string(full_name);
	if (temp->name == NULL) {
		free(temp);
		return NULL;
	}

	temp->abbreviation = copy_string(abbreviation);
	if (temp->abbreviation == NULL) {
		free(temp->name);
		free(temp);
		return NULL;
	}

	temp->description = copy_string(description);
	if (temp->description == NULL) {
		free(temp->name);
		free(temp->abbreviation);
		free(temp);
		return NULL;
	}

	temp->argument_count = arg_count;
	temp->optional_args = optional_args;
	temp->is_required_flag = is_required_flag;
	temp->flag_fn = flag_fn;
	temp->default_values = NULL;
	temp->default_count = 0;

	for (FlagRegistration* current = registered_flags; current != NULL; current = current->next) {
		if (strcmp(strip_prefix(current->flag->name, "--"), strip_prefix(temp->name, "--")) == 0 ||
			strcmp(strip_prefix(current->flag->abbreviation, "-"), strip_prefix(temp->abbreviation, "-")) == 0) {
			free(temp->name);
			free(temp->abbreviation);
			free(temp->description);
			free(temp);
			return NULL;
		}
	}

	FlagRegistration* registration = malloc(sizeof(FlagRegistration));
	if (registration == NULL) {
		free(temp->name);
		free(temp->abbreviation);
		free(temp->description);
		free(temp);
		return NULL;
	}
	registration->flag = temp;
	registration->seen = false;
	registration->next = registered_flags;
	registered_flags = registration;

	return temp;
}

int flags_set_defaults(CLIFlag* flag, size_t count, const cstring const* values) {
	if (flag == NULL || count > (size_t)INT_MAX || (count > 0 && values == NULL) ||
		(flag->argument_count != SIZE_MAX && count > flag->argument_count)) {
		return 1;
	}

	cstring* defaults = NULL;
	if (count > 0) {
		defaults = calloc(count, sizeof(cstring));
		if (defaults == NULL) { // if failed to allocate, return FAILURE
			return 1;
		}

		for (size_t index = 0; index < count; index++) {
			if (values[index] == NULL) { // NULL check
				free_default_values(defaults, count);
				return 1;
			}

			defaults[index] = copy_string(values[index]); // copy over defaults

			if (defaults[index] == NULL) { // NULL check
				free_default_values(defaults, count);
				return 1;
			}
		}
	}

	// sanitize default values for a flag
	free_default_values(flag->default_values, flag->default_count);

	// initialize default values for a flag
	flag->default_values = defaults;
	flag->default_count = count;
	return 0;
}

int flags_parse(int argc, cstring* argv) {
	if (argc < 0 || (argc > 0 && argv == NULL)) {
		fprintf(stderr, "Invalid argument list\n");
		return INVALID_ARG_LIST;
	}

	reset_seen_flags();
	size_t registration_count = 0;
	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		registration_count++;
	}
	if (registration_count > SIZE_MAX - (size_t)argc ||
		registration_count > (size_t)INT_MAX - (size_t)argc) {
		fprintf(stderr, "Too many registered flags to parse\n");
		return TOO_MANY_FLAGS;
	}
	size_t parsed_capacity = registration_count + (size_t)argc;
	ParsedFlag* parsed_flags = (parsed_capacity == 0)? NULL : calloc(parsed_capacity, sizeof(ParsedFlag));
	if (parsed_capacity > 0 && parsed_flags == NULL) {
		fprintf(stderr, "Failed to allocate memory while parsing flags\n");
		return MALLOC_FAILURE;
	}

	int parsed_count = 0;
	for (int index = 1; index < argc;) {
		if (argv[index] == NULL || !is_flag_argument(argv[index])) {
			fprintf(stderr, "Unexpected argument: %s\n", (argv[index] == NULL)? "(null)" : argv[index]);
			free_parsed_flags(parsed_flags, parsed_count);
			reset_seen_flags();
			return UNEXPECTED_ARG;
		}

		if (is_help_argument(argv[index])) {
			free_parsed_flags(parsed_flags, parsed_count);
			reset_seen_flags();
			return print_help();
		}

		FlagRegistration* registration = find_registration(argv[index]);
		if (registration == NULL) {
			fprintf(stderr, "Unknown flag: %s\n", argv[index]);
			free_parsed_flags(parsed_flags, parsed_count);
			reset_seen_flags();
			return UNKNOWN_FLAG;
		}

		size_t available = (size_t)(argc - index - 1);
		size_t argument_count = 0;
		size_t limit = registration->flag->argument_count;
		if (limit == SIZE_MAX) {
			while (argument_count < available &&
				argv[index + 1 + (int)argument_count] != NULL &&
				!is_flag_argument(argv[index + 1 + (int)argument_count])) {
				argument_count++;
			}
		} else if (registration->flag->optional_args) {
			while (argument_count < available && argument_count < limit &&
				argv[index + 1 + (int)argument_count] != NULL &&
				!is_flag_argument(argv[index + 1 + (int)argument_count])) {
				argument_count++;
			}
		} else {
			argument_count = limit;
			if (argument_count > available) {
				fprintf(stderr, "Flag %s requires %zu argument(s)\n", argv[index], argument_count);
				free_parsed_flags(parsed_flags, parsed_count);
				reset_seen_flags();
				return MISSING_REQUIRED_ARGS;
			}
			for (size_t argument = 0; argument < argument_count; argument++) {
				if (argv[index + 1 + (int)argument] == NULL ||
					is_flag_argument(argv[index + 1 + (int)argument])) {
					fprintf(stderr, "Flag %s requires %zu argument(s)\n", argv[index], argument_count);
					free_parsed_flags(parsed_flags, parsed_count);
					reset_seen_flags();
					return MISSING_REQUIRED_ARGS;
				}
			}
		}

		registration->seen = true;
		parsed_flags[parsed_count].flag = registration->flag;
		parsed_flags[parsed_count].argument_count = (int)argument_count;
		parsed_flags[parsed_count].arguments = argv + index + 1;
		parsed_flags[parsed_count].owned_arguments = NULL;
		if (registration->flag->optional_args && registration->flag->default_count > argument_count) {
			size_t merged_count = registration->flag->default_count;
			cstring* merged_arguments = calloc(merged_count, sizeof(cstring));
			if (merged_arguments == NULL) {
				fprintf(stderr, "Failed to allocate memory while parsing flag defaults\n");
				free_parsed_flags(parsed_flags, parsed_count + 1);
				reset_seen_flags();
				return MALLOC_FAILURE;
			}
			for (size_t argument = 0; argument < merged_count; argument++) {
				merged_arguments[argument] = (argument < argument_count)? argv[index + 1 + (int)argument]
					: registration->flag->default_values[argument];
			}
			parsed_flags[parsed_count].argument_count = (int)merged_count;
			parsed_flags[parsed_count].arguments = merged_arguments;
			parsed_flags[parsed_count].owned_arguments = merged_arguments;
		}
		parsed_count++;
		index += 1 + (int)argument_count;
	}

	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		if (registration->flag->is_required_flag && !registration->seen) {
			fprintf(stderr, "Required flag --%s was not provided\n",
				strip_prefix(registration->flag->name, "--"));
			free_parsed_flags(parsed_flags, parsed_count);
			reset_seen_flags();
			return MISSING_REQUIRED_ARGS;
		}
	}

	for (FlagRegistration* registration = registered_flags; registration != NULL; registration = registration->next) {
		if (!registration->seen && registration->flag->default_count > 0) {
			parsed_flags[parsed_count].flag = registration->flag;
			parsed_flags[parsed_count].argument_count = (int)registration->flag->default_count;
			parsed_flags[parsed_count].arguments = registration->flag->default_values;
			parsed_flags[parsed_count].owned_arguments = NULL;
			parsed_count++;
		}
	}

	for (int index = 0; index < parsed_count; index++) {
		parsed_flags[index].flag->flag_fn(parsed_flags[index].argument_count, parsed_flags[index].arguments);
	}

	free_parsed_flags(parsed_flags, parsed_count);
	reset_seen_flags();
	return SUCCESS;
}

void flags_free(CLIFlag* flag) {
	if (flag == NULL) {
		return;
	}

	FlagRegistration** registration = &registered_flags;
	while (*registration != NULL) {
		if ((*registration)->flag == flag) {
			FlagRegistration* removed = *registration;
			*registration = removed->next;
			free(removed);
			break;
		}
		registration = &(*registration)->next;
	}

	free(flag->name);
	free(flag->abbreviation);
	free(flag->description);
	free_default_values(flag->default_values, flag->default_count);
	free(flag);
}

void flags_free_registered(void) {
	while (registered_flags != NULL) {
		FlagRegistration* registration = registered_flags;
		registered_flags = registration->next;

		CLIFlag* flag = registration->flag;
		free(registration);
		free(flag->name);
		free(flag->abbreviation);
		free(flag->description);
		free_default_values(flag->default_values, flag->default_count);
		free(flag);
	}
}
