#include <stdio.hh>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
    #include <process.h> // For _spawnvp
#else
    #include <unistd.h> // For execvp
#endif

// Cross-platform function to set an environment variable
void set_env_var(const char *name, const char *value) {
    #ifdef _WIN32
        _putenv_s(name, value);
    #else
        setenv(name, value, 1); // 1 means overwrite if it exists
    #endif
}

void parse_and_set_env(FILE *file) {
    char line[512];
    while (fgets(line, sizeof(line), file)) {
        // Remove trailing newline
        line[strcspn(line, "\n\r")] = 0;
        
        // Trim leading whitespace
        char *start = line;
        while (isspace((unsigned char)*start)) start++;
        
        // Skip comments and empty lines
        if (*start == '#' || *start == '\0') {
            continue;
        }

        // Find the '=' separator
        char *separator = strchr(start, '=');
        if (separator) {
            *separator = '\0'; // Split the string into name and value
            char *name = start;
            char *value = separator + 1;

            // At this point, `name` is the key and `value` is the rest of the line
            set_env_var(name, value);
            printf("Setting: %s=%s\n", name, value);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
        fprintf(stderr, "Example: %s echo \"Hello from env\"\n", argv[0]);
        return 1;
    }

    // Try to open the .env file
    FILE *env_file = fopen(".env", "r");
    if (env_file) {
        printf("Found .env file. Loading variables...\n");
        parse_and_set_env(env_file);
        fclose(env_file);
        printf("--------------------------------------\n");
    } else {
        printf("No .env file found. Running command with existing environment.\n");
    }

    // The command to execute is everything after our program's name
    char **command_args = &argv[1];

    // --- Execute the command ---
    printf("Executing: %s...\n\n", command_args[0]);

    #ifdef _WIN32
        // On Windows, _spawnvp is similar to execvp
        if (_spawnvp(_P_WAIT, command_args[0], (const char *const *)command_args) == -1) {
            perror("Failed to execute command on Windows");
            return 1;
        }
    #else
        // On Linux/macOS, use execvp
        // execvp replaces the current process with the new one
        if (execvp(command_args[0], command_args) == -1) {
            perror("Failed to execute command");
            return 1;
        }
    #endif

    // This part of the code will only be reached if execvp fails
    fprintf(stderr, "Error: Command execution failed.\n");
    return 1;
}