#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>


typedef struct node { // creates node object for linked list
    char *word;
    int count;
    double frequency;
    struct node *next;
} node;


typedef struct file_result {
    char *path;
    int total_words;
    node *head;
} file_result;


typedef struct comparison {
    char *file1;
    char *file2;
    double jsd;
    int total_words;
} comparison;


#define BUFSIZE 1024
#define MAX_FILES 1024
file_result results[MAX_FILES];
int result_count = 0;


//Prototypes:
file_result process_file(char *path);
node *update_word_count(char *word, node *head);
void free_linked_list(node *t);




// recursive function
void recursive_traversal (char *path) {

    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror(path);
        return;
    }

    int path_len = strlen(path);

    struct dirent *de;
    de = readdir(dir);


    while (de != NULL) {

        if (de->d_name[0] == '.') {
            de = readdir(dir);
            continue;
        }
       
        int name_len = strlen(de->d_name);
        char *file_path = malloc(path_len+name_len+2);
        if (file_path == NULL) {
            perror("malloc");
            de = readdir(dir);
            continue;
        }
        memcpy(file_path, path, path_len);
        file_path[path_len] = '/';
        memcpy(file_path+path_len+1, de->d_name, name_len+1);


        struct stat sb;
        int stat_result = stat(file_path, &sb);
        if (stat_result == -1) {
            perror(file_path);
            de = readdir(dir);
            free(file_path);
            continue;
        }
       
        if (S_ISDIR(sb.st_mode)) {
            recursive_traversal(file_path);
        }
        else {
            if (name_len >= 4) {
                char *file_ending = de->d_name + (name_len - 4);
                if (strcmp(file_ending, ".txt") == 0) {
                    file_result r = process_file(file_path);
                    if (r.path != NULL && result_count < MAX_FILES) {
                        results[result_count] = r;
                        result_count++;
                    }
                }
            }
        }

        free(file_path);
        de = readdir(dir);

    }

    closedir(dir);
   
}





//analyzes the file, gathers total words, traverses through the text
file_result process_file(char *path) {


    node *head = NULL;
    int total_words = 0;
    char buf[BUFSIZE];


    file_result result;
    result.path = NULL;
    result.total_words = 0;
    result.head = NULL;

   
    int file = open(path, O_RDONLY);
    if (file == -1) {
        perror(path);
        return result;
    }

    ssize_t read_bytes = read(file, buf, BUFSIZE);

    int capacity = 16;
    char *current_word = malloc(capacity * sizeof(char));
    if (current_word == NULL) {
        perror("malloc");
        close(file);
        return result;
    }
    int current_length = 0;


    while (read_bytes > 0) {

        for (int i = 0; i < read_bytes; i++) {

            unsigned char ch = (unsigned char) buf[i];
            if (isalnum(ch) || ch == '-') {
                if (current_length+1 >= capacity) {

                    int new_capacity = capacity * 2;
                    char *new_word = realloc(current_word, new_capacity * sizeof(char));
                    if (new_word == NULL) {
                        free(current_word);
                        close(file);
                        return result;
                    }

                    current_word = new_word;
                    capacity = new_capacity;

                }

                current_word[current_length] = tolower(ch);
                current_length++;
            }

            if (isspace(ch)) {
                if (current_length > 0) {
                    current_word[current_length] = '\0';
                    head = update_word_count(current_word, head);
                    total_words++;
                    current_length = 0;
                }
            }
        }

        read_bytes = read(file, buf, BUFSIZE);

    }
       
    if (read_bytes == -1) {
        fprintf(stderr, "ERROR: Unable to read the file\n");
        free(current_word);
        close(file);
        return result;
    }


    if (current_length > 0) {
        current_word[current_length] = '\0';
        head = update_word_count(current_word, head);
        total_words++;
        current_length = 0;
    }


    char *copied_path = malloc(strlen(path)+1);
    if (copied_path == NULL) {
        perror("malloc");
        free(current_word);
        close(file);
        free_linked_list(head);
        return result;
    }

    strcpy(copied_path, path);

    result.path = copied_path;
    result.total_words = total_words;
    result.head = head;

    free(current_word);
    close(file);

    return result;

}




node *update_word_count(char *word, node *head) {

    node *node_to_insert;
    node *current;
    node *prev;

    if (head == NULL) {

        node *first = malloc(sizeof(node));
        if (first == NULL) {
            return head;
        }
       
        char *copied_word = malloc(strlen(word) + 1);
        if (copied_word == NULL) {
            free(first);
            return head;
        }
        strcpy(copied_word, word);

        first->word = copied_word;
        first->count = 1;
        first->next = NULL;

        return first;

    }


    if (strcmp(word, head->word) < 0) {

        node *before = malloc(sizeof(node));
        if (before == NULL) {
            return head;
        }

        char *copied_word = malloc(strlen(word)+1);
        if (copied_word == NULL) {
            free(before);
            return head;
        }
        strcpy(copied_word, word);


        before->word = copied_word;
        before->count = 1;
        before->next = head;
       
        return before;

    }
   
    current = head;
    while (current != NULL) {

        if (strcmp(word, current->word) == 0) {
            current->count++;
            return head;
        }

        current = current->next;
       
    }


    current = head;
    prev = NULL;
    while (current != NULL && strcmp(word,current->word) > 0) {
        prev = current;
        current = current->next;
    }


    node_to_insert = malloc(sizeof(node));
    if (node_to_insert == NULL) {
        return head;
    }


    char *copied_word = malloc(strlen(word)+1);
    if (copied_word == NULL) {
        free(node_to_insert);
        return head;
    }
    strcpy(copied_word, word);


    node_to_insert->word = copied_word;
    node_to_insert->count = 1;
    node_to_insert->next = current;

    prev->next = node_to_insert;

    return head;

}




void calculate_frequency(node *head, int total_words) {

    node *current = head;
    while (current != NULL) {
        current->frequency = (double) current->count / total_words;
        current = current->next;
    }

}




void free_linked_list(node *t) {

    while (t != NULL) {
        node *next = t->next;
        free(t->word);
        free(t);
        t = next;
    }
   
}


double compute_jsd(file_result a, file_result b) {
   node *p1 = a.head;
   node *p2 = b.head;

   double kld1 = 0.0, kld2 = 0.0;

   while (p1 || p2) {
       double f1 = 0, f2 = 0;

       if (p1 && p2) {
           int cmp = strcmp(p1->word, p2->word);
           if (cmp == 0) {
               f1 = p1->frequency;
               f2 = p2->frequency;
               p1 = p1->next;
               p2 = p2->next;
           } else if (cmp < 0) {
               f1 = p1->frequency;
               p1 = p1->next;
           } else {
               f2 = p2->frequency;
               p2 = p2->next;
           }
       } else if (p1) {
           f1 = p1->frequency;
           p1 = p1->next;
       } else {
           f2 = p2->frequency;
           p2 = p2->next;
       }


       double m = 0.5 * (f1 + f2);


       if (f1 > 0) kld1 += f1 * log2(f1 / m);
       if (f2 > 0) kld2 += f2 * log2(f2 / m);
   }


   return sqrt(0.5 * kld1 + 0.5 * kld2);
}




int cmp_pairs(const void *a, const void *b) {
   return ((comparison *)b)->total_words - ((comparison *)a)->total_words;
}




void compute_all_jsd(file_result *results, int count) {
    int n = count * (count - 1) / 2;

    comparison *pairs = malloc(sizeof(comparison) * n);
    if (!pairs) {
        perror("malloc"); 
        exit(EXIT_FAILURE);
    }

    int k = 0;

   for (int i = 0; i < count; i++) {
       for (int j = i + 1; j < count; j++) {
           pairs[k].file1 = results[i].path;
           pairs[k].file2 = results[j].path;
           pairs[k].jsd = compute_jsd(results[i], results[j]);
           pairs[k].total_words =
               results[i].total_words + results[j].total_words;
           k++;
       }
   }

   qsort(pairs, n, sizeof(comparison), cmp_pairs);

   for (int i = 0; i < n; i++) {
       printf("%.5f %s %s\n", pairs[i].jsd, pairs[i].file1, pairs[i].file2);
   }


   free(pairs);
}




int main (int argc, char **argv) {

    struct stat sb;

    if (argc < 2) {
        fprintf(stderr, "No files or directories provided\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 1; i < argc; i++) {
        // we start at 1 instead of 0 would be argv[0] which is just the program name
        int f_d = stat(argv[i], &sb);
        if (f_d == -1) {
            perror(argv[i]);
            continue;
        }
        else {

            if (S_ISDIR(sb.st_mode)) {
                recursive_traversal(argv[i]);
            }
            else if (S_ISREG(sb.st_mode)) {

                file_result r = process_file(argv[i]);
                if (r.path != NULL && result_count < MAX_FILES) {
                    results[result_count] = r;
                    result_count++;
                }
               
            }

        }
    }


    if (result_count < 2) {
        fprintf(stderr, "ERROR: Fewer than 2 valid text files found\n");
        for (int i = 0; i < result_count; i++) {
            free_linked_list(results[i].head);
            free(results[i].path);
        }
        return EXIT_FAILURE;
    }


    for (int i = 0; i < result_count; i++) {
        calculate_frequency(results[i].head, results[i].total_words);
    }

    compute_all_jsd(results, result_count);

    for (int i = 0; i < result_count; i++) {
        free_linked_list(results[i].head);
        free(results[i].path);
    }


    return EXIT_SUCCESS;

}