#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int ends_with(const char *text, const char *suffix) {
    size_t text_len = strlen(text);
    size_t suffix_len = strlen(suffix);

    return suffix_len > 0 &&
           text_len >= suffix_len &&
           strcmp(text + text_len - suffix_len, suffix) == 0;
}

static int is_regular_file(const char *path) {
    struct stat info;

    return stat(path, &info) == 0 && S_ISREG(info.st_mode);
}

static char *join_path(const char *directory, const char *file_name) {
    size_t dir_len = strlen(directory);
    size_t name_len = strlen(file_name);
    int need_slash = dir_len > 0 && directory[dir_len - 1] != '/';
    char *path = malloc(dir_len + (size_t)need_slash + name_len + 1);

    if (path == NULL) {
        return NULL;
    }

    sprintf(path, "%s%s%s", directory, need_slash ? "/" : "", file_name);
    return path;
}

static char *make_pair_path(const char *directory,
                            const char *file_name,
                            const char *delete_suffix,
                            const char *pair_suffix) {
    size_t dir_len = strlen(directory);
    size_t file_len = strlen(file_name);
    size_t delete_len = strlen(delete_suffix);
    size_t pair_len = strlen(pair_suffix);
    size_t base_len = file_len - delete_len;
    int need_slash = dir_len > 0 && directory[dir_len - 1] != '/';
    char *path = malloc(dir_len + (size_t)need_slash + base_len + pair_len + 1);
    size_t pos = 0;

    if (path == NULL) {
        return NULL;
    }

    memcpy(path + pos, directory, dir_len);
    pos += dir_len;

    if (need_slash) {
        path[pos++] = '/';
    }

    memcpy(path + pos, file_name, base_len);
    pos += base_len;
    memcpy(path + pos, pair_suffix, pair_len);
    pos += pair_len;
    path[pos] = '\0';

    return path;
}

static void print_usage(const char *program_name) {
    printf("Использование:\n");
    printf("  %s <каталог> <удаляемый_суффикс> <суффикс_пары>\n",
           program_name);
    printf("\nПример:\n");
    printf("  %s ./files .tmp .txt\n", program_name);
}

int main(int argc, char *argv[]) {
    const char *directory_name;
    const char *delete_suffix;
    const char *pair_suffix;
    DIR *directory;
    struct dirent *entry;
    int removed_count = 0;
    int error_count = 0;

    if (argc != 4) {
        print_usage(argv[0]);
        return 1;
    }

    directory_name = argv[1];
    delete_suffix = argv[2];
    pair_suffix = argv[3];

    if (delete_suffix[0] == '\0' || pair_suffix[0] == '\0') {
        fprintf(stderr, "Ошибка: суффиксы не должны быть пустыми.\n");
        return 1;
    }

    if (strcmp(delete_suffix, pair_suffix) == 0) {
        fprintf(stderr, "Ошибка: суффиксы должны быть разными.\n");
        return 1;
    }

    directory = opendir(directory_name);
    if (directory == NULL) {
        fprintf(stderr, "Не удалось открыть каталог '%s': %s\n",
                directory_name, strerror(errno));
        return 1;
    }

    while ((entry = readdir(directory)) != NULL) {
        char *file_path;
        char *pair_path;

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0 ||
            !ends_with(entry->d_name, delete_suffix) ||
            strlen(entry->d_name) == strlen(delete_suffix)) {
            continue;
        }

        file_path = join_path(directory_name, entry->d_name);
        pair_path = make_pair_path(directory_name, entry->d_name,
                                   delete_suffix, pair_suffix);

        if (file_path == NULL || pair_path == NULL) {
            fprintf(stderr, "Не удалось выделить память.\n");
            free(file_path);
            free(pair_path);
            error_count++;
            continue;
        }

        if (is_regular_file(file_path) && is_regular_file(pair_path)) {
            if (remove(file_path) == 0) {
                printf("Удален файл: %s\n", file_path);
                removed_count++;
            } else {
                fprintf(stderr, "Не удалось удалить '%s': %s\n",
                        file_path, strerror(errno));
                error_count++;
            }
        }

        free(pair_path);
        free(file_path);
    }

    if (closedir(directory) != 0) {
        fprintf(stderr, "Ошибка при закрытии каталога '%s': %s\n",
                directory_name, strerror(errno));
        error_count++;
    }

    printf("Удалено файлов: %d\n", removed_count);

    return error_count == 0 ? 0 : 1;
}
