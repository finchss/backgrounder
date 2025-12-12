#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <getopt.h>

static void print_usage(const char *prog) {
    fprintf(stderr, "Usage: %s [OPTIONS] -- COMMAND [ARGS...]\n", prog);
    fprintf(stderr, "\nLaunch a program in the background with I/O redirection.\n");
    fprintf(stderr, "\nOptions:\n");
    fprintf(stderr, "  -o, --stdout FILE   Redirect stdout to FILE\n");
    fprintf(stderr, "  -e, --stderr FILE   Redirect stderr to FILE\n");
    fprintf(stderr, "  -b, --both FILE     Redirect both stdout and stderr to FILE\n");
    fprintf(stderr, "  -h, --help          Show this help message\n");
    fprintf(stderr, "\nBy default, stdin/stdout/stderr are redirected to /dev/null.\n");
    fprintf(stderr, "\nExamples:\n");
    fprintf(stderr, "  %s -- sleep 100\n", prog);
    fprintf(stderr, "  %s -o /tmp/out.log -- my_program arg1 arg2\n", prog);
    fprintf(stderr, "  %s -o /tmp/out.log -e /tmp/err.log -- my_program\n", prog);
    fprintf(stderr, "  %s -b /tmp/combined.log -- my_program\n", prog);
}

static int redirect_fd(int fd, const char *path, int flags) {
    int new_fd = open(path, flags, 0644);
    if (new_fd < 0) {
        perror(path);
        return -1;
    }
    if (dup2(new_fd, fd) < 0) {
        perror("dup2");
        close(new_fd);
        return -1;
    }
    close(new_fd);
    return 0;
}

int main(int argc, char *argv[]) {
    const char *stdout_file = NULL;
    const char *stderr_file = NULL;
    const char *both_file = NULL;

    static struct option long_options[] = {
        {"stdout", required_argument, 0, 'o'},
        {"stderr", required_argument, 0, 'e'},
        {"both",   required_argument, 0, 'b'},
        {"help",   no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "+o:e:b:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'o':
                stdout_file = optarg;
                break;
            case 'e':
                stderr_file = optarg;
                break;
            case 'b':
                both_file = optarg;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    if (optind >= argc) {
        fprintf(stderr, "Error: No command specified.\n");
        print_usage(argv[0]);
        return 1;
    }

    if (both_file && (stdout_file || stderr_file)) {
        fprintf(stderr, "Error: Cannot use -b with -o or -e.\n");
        return 1;
    }

    char **cmd_argv = &argv[optind];

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid > 0) {
        /* Parent: print child PID and exit */
        printf("%d\n", pid);
        return 0;
    }

    /* Child process */

    /* Create new session to detach from terminal */
    if (setsid() < 0) {
        perror("setsid");
        _exit(1);
    }

    /* Redirect stdin to /dev/null */
    if (redirect_fd(STDIN_FILENO, "/dev/null", O_RDONLY) < 0) {
        _exit(1);
    }

    /* Redirect stdout */
    if (both_file) {
        if (redirect_fd(STDOUT_FILENO, both_file, O_WRONLY | O_CREAT | O_APPEND) < 0) {
            _exit(1);
        }
    } else if (stdout_file) {
        if (redirect_fd(STDOUT_FILENO, stdout_file, O_WRONLY | O_CREAT | O_APPEND) < 0) {
            _exit(1);
        }
    } else {
        if (redirect_fd(STDOUT_FILENO, "/dev/null", O_WRONLY) < 0) {
            _exit(1);
        }
    }

    /* Redirect stderr */
    if (both_file) {
        /* Duplicate stdout to stderr */
        if (dup2(STDOUT_FILENO, STDERR_FILENO) < 0) {
            _exit(1);
        }
    } else if (stderr_file) {
        if (redirect_fd(STDERR_FILENO, stderr_file, O_WRONLY | O_CREAT | O_APPEND) < 0) {
            _exit(1);
        }
    } else {
        if (redirect_fd(STDERR_FILENO, "/dev/null", O_WRONLY) < 0) {
            _exit(1);
        }
    }

    /* Execute the command */
    execvp(cmd_argv[0], cmd_argv);

    /* If execvp returns, it failed */
    /* Can't use stderr reliably here since it may be redirected */
    _exit(127);
}
