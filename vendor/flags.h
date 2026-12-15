#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Flags commonly have a(n)
// - name
// - abbreviation
// - description of the flag
// - argument count (if SIZE_MAX, any number of arguments)
// - arguments following the flag
// - is the flag required or not?
// - are the arguments optional?

// flags start with a `--` or `-`
// arguments follow flags and don't start with a `-` (negative numbers need to be surrounded by quotations)

// `--help`/`-h` prints registered flags without invoking callbacks or requiring
// required flags. Required flags are listed first under `Required Flags:`;
// optional flags follow under `Optional Flags:`, with help listed first there.
// Argument counts use brackets when arguments are optional and angle brackets
// when they are required.
// SIZE_MAX argument counts are displayed as `any`. The names are displayed with
// their standard `--` and `-` prefixes.

/* Example:
$ main -h
> Required Flags:
>   (--required | -r) [0] - Does nothing
> Optional Flags:
>   (--help | -h) [0] - Print this help message
>   (--test | -t) <1> - Print out the following argument
*/

// result codes for flags_parse()
#define SUCCESS 0
#define HELP_FLAG 1
#define INVALID_ARG_LIST 2
#define TOO_MANY_FLAGS 3
#define MALLOC_FAILURE 4
#define UNEXPECTED_ARG 5
#define UNKNOWN_FLAG 6
#define MISSING_REQUIRED_ARGS 7

typedef char* cstring;

typedef struct {
	cstring name;
    cstring abbreviation;
    cstring description;
    size_t argument_count;
    bool optional_args;
    bool is_required_flag;
	void (*flag_fn)(int count, cstring* args);
	cstring* default_values;
	size_t default_count;
} CLIFlag;

typedef struct FlagRegistration {
	CLIFlag* flag;
	bool seen;
	struct FlagRegistration* next;
} FlagRegistration;

typedef struct {
	CLIFlag* flag;
	int argument_count;
	cstring* arguments;
	cstring* owned_arguments;
} ParsedFlag;

// Creates a new CLI Flag and registers it with the flag parser
// Names may be supplied with or without their leading dashes. Callback arguments
// are borrowed strings from argv and are valid for the duration of the callback.
// Required arguments consume exactly arg_count values; optional arguments consume
// up to arg_count. Use SIZE_MAX for an unbounded number of arguments.
CLIFlag* flags_new(const cstring full_name, const cstring abbreviation, const cstring description, size_t arg_count, bool optional_args, bool is_required_flag, void (*flag_fn)(int count, cstring* args));

// Replaces a flag's defaults with copies of values. Defaults are used when the
// flag is omitted and to fill missing optional arguments. Required flags still
// have to be explicitly supplied. Pass count 0 to clear.
// Returns 0 on success and nonzero for invalid input or allocation failure.
int flags_set_defaults(CLIFlag* flag, size_t count, const cstring const* values);

// Frees given cli flag and removes it from the flag parser registry 
void flags_free(CLIFlag* flag);

// Frees every registered flag and clears the registry. Pointers returned by
// new_flag become invalid; calling this function more than once is safe.
void flags_free_registered(void);

// Parse program cli flags and run the callbacks for each registered flag
// Returns 0 on success and nonzero for invalid, unknown, or missing required flags.
int flags_parse(int argc, cstring* argv);