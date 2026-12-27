#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* Host services for the compiler. Its option parsing lives in schc.schepf. */
static int argument_count;
static char **arguments;
static const char *output_path;
static int emit_llvm;
static char *workspace;
static char *ir_path;
static char *artifact_path;

void __schc_init(int argc, char **argv) {
    argument_count = argc;
    arguments = argv;
}

int __schc_arg_count(void) {
    return argument_count;
}

int __schc_arg_byte(int index, int offset) {
    if (index < 0 || index >= argument_count || offset < 0 ||
        (size_t)offset >= strlen(arguments[index])) {
        return 0;
    }
    return (unsigned char)arguments[index][offset];
}

static int report(const char *path) {
    fprintf(stderr, "schc: %s: %s\n", path, strerror(errno));
    return 1;
}

static char *append_path(const char *prefix, size_t prefix_length, const char *suffix) {
    size_t suffix_length = strlen(suffix);
    char *path = malloc(prefix_length + suffix_length + 1);
    if (path != NULL) {
        memcpy(path, prefix, prefix_length);
        memcpy(path + prefix_length, suffix, suffix_length + 1);
    }
    return path;
}

static void cleanup(void) {
    if (ir_path != NULL) unlink(ir_path);
    if (artifact_path != NULL) unlink(artifact_path);
    if (workspace != NULL) rmdir(workspace);
    free(ir_path);
    free(artifact_path);
    free(workspace);
}

int __schc_prepare(int source_index, int output_index, int llvm) {
    const char *source_path = arguments[source_index];
    emit_llvm = llvm;
    output_path = output_index != 0 ? arguments[output_index] : (llvm ? "a.ll" : "a.out");

    struct stat source_info, output_info;
    if (stat(source_path, &source_info) < 0) return report(source_path);
    if (!S_ISREG(source_info.st_mode)) {
        fprintf(stderr, "schc: source is not a regular file: %s\n", source_path);
        return 1;
    }
    if (stat(output_path, &output_info) == 0) {
        if (source_info.st_dev == output_info.st_dev && source_info.st_ino == output_info.st_ino) {
            fputs("schc: output must be different from the source file\n", stderr);
            return 1;
        }
        if (!S_ISREG(output_info.st_mode)) {
            fprintf(stderr, "schc: output is not a regular file: %s\n", output_path);
            return 1;
        }
    } else if (errno != ENOENT) {
        return report(output_path);
    }

    const char *slash = strrchr(output_path, '/');
    size_t directory_length = slash != NULL ? (size_t)(slash - output_path) + 1 : 0;
    workspace = append_path(output_path, directory_length, ".schc.XXXXXX");
    if (workspace == NULL) return report(output_path);
    if (mkdtemp(workspace) == NULL) {
        int status = report(output_path);
        free(workspace);
        workspace = NULL;
        return status;
    }
    if (atexit(cleanup) != 0) {
        fprintf(stderr, "schc: cannot register cleanup for %s\n", workspace);
        cleanup();
        return 1;
    }
    ir_path = append_path(workspace, strlen(workspace), "/program.ll");
    artifact_path = append_path(workspace, strlen(workspace), "/result");
    if (ir_path == NULL || artifact_path == NULL) return report(output_path);

    int input = open(source_path, O_RDONLY);
    if (input < 0) return report(source_path);
    int redirected = dup2(input, STDIN_FILENO);
    int error = errno;
    if (input != STDIN_FILENO) close(input);
    if (redirected < 0) {
        errno = error;
        return report(source_path);
    }
    int output = open(ir_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (output < 0) return report(ir_path);
    redirected = dup2(output, STDOUT_FILENO);
    error = errno;
    if (output != STDOUT_FILENO) close(output);
    if (redirected < 0) {
        errno = error;
        return report(ir_path);
    }
    return 0;
}

int __schc_finish(void) {
    if (output_path == NULL) return 0;  /* Raw stdin/stdout bootstrap mode. */
    if (fflush(stdout) == EOF) return report(ir_path);

    const char *driver_source = __FILE__;
    const char *slash = strrchr(driver_source, '/');
    size_t directory_length = slash != NULL ? (size_t)(slash - driver_source) + 1 : 0;
    char *file_runtime = append_path(driver_source, directory_length, "file.c");
    if (file_runtime == NULL) return report("file.c");

    char *llvm_args[] = {"clang", "-O3", "-S", "-emit-llvm", "-Wno-override-module",
                         "-x", "ir", "-", "-o", artifact_path, NULL};
    char *link_args[] = {"clang", "-Wno-override-module", "-x", "ir", "-", "-x", "c",
                         file_runtime, "-o", artifact_path, NULL};
    pid_t child = fork();
    if (child == 0) {
        int input = open(ir_path, O_RDONLY);
        if (input < 0 || dup2(input, STDIN_FILENO) < 0) _exit(report(ir_path));
        if (input != STDIN_FILENO) close(input);
        execvp("clang", emit_llvm ? llvm_args : link_args);
        _exit(report("clang"));
    }
    free(file_runtime);
    if (child < 0) return report("clang");
    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) return report("clang");
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) return 1;
    if (rename(artifact_path, output_path) < 0) return report(output_path);
    return 0;
}
