#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include "label_map.h"
#include <string.h>
#include <stdio.h>

static void          free_entry(Entry *e);
static void          free_entries(Entry *e);
static unsigned long hash_function(char *s);
static Entry        *entry_init(char *id, Command *command);

bool label_map_init(LabelMap *map, int capacity) {
    // STUDENT TODO: Initialize the fields of the label map
    if (capacity <= 0) {
        return false;
    }
    map->capacity = capacity;
    map->entries = calloc(capacity, sizeof(Entry));
    return map->entries != NULL;
}

/**
 * @brief Frees the resources for a `singular` entry.
 *
 * @param e The pointer to the entry to free.
 */
static void free_entry(Entry *e) {
    // STUDENT TODO: Free a *singular* entry
    // Do not free children; see below
    if (e != NULL) {
        free(e);
    }
}

/**
 * @brief Frees the given list of entries.
 *
 * @param e A pointer to the first entry to free.
 */
static void free_entries(Entry *e) {
    // STUDENT TODO: Free an entry and its children
    Entry *curr = e;
    Entry *next;
    while (curr != NULL) {
        next = curr->next;
        free_entry(curr);
        curr = next;
    }
}

void label_map_free(LabelMap *map) {
    // STUDENT TODO: Free the entries associated with this hashmap
    // Do not free the pointer itself, as you do not know whether it was allocated on the heap
    for (int i = 0; i < map->capacity; i++) {
        free_entries(map->entries[i]);
    }
    free(map->entries);
}

/**
 * @brief Returns a hash of the specified id.
 *
 * @param s The string to hash.
 * @return The hash of `s`
 */
static unsigned long hash_function(char *s) {
    unsigned long i = 0;
    for (int j = 0; s[j]; j++) {
        i += s[j];
    }

    return i;
}

/**
 * @brief Initializes the given entry's state.
 *
 * @param id The id associated with this entry.
 * @param command The command associated with this entry.
 * @return True if the entry was initialized successfully, false otherwise.
 */
static Entry *entry_init(char *id, Command *command) {
    // STUDENT TODO: Initialize the entry and its fields
    Entry *entry = calloc(1, sizeof(Entry));
    if (!entry) {
        return NULL;
    }
    entry->id = id;
    entry->command = command;
    return entry;
}

bool put_label(LabelMap *map, char *id, Command *command) {
    // STUDENT TODO: Put the given command into the bucket associated with this label
    // It is okay for the command to be null
    
    //Cut the lexeme off at proper place, it stores too much
    char *temp = id;
    while (*temp != ':') {
        temp++;
    }
    *temp = '\0';
    unsigned long index = hash_function(id) % map->capacity;
    //printf("INDEX BEFORE:%ld\n", (long int) index);

    Entry *curr = map->entries[index];
    Entry *trail = NULL;
    while (curr != NULL && strcmp(id, curr->id) != 0) { // While the IDs are not the same (& not null)
        trail = curr;
        curr = curr->next;
    }
    if (curr != NULL) { // ids are same, must replace
        curr->command = command;
    } else { // reached end of bucket
        if (trail != NULL) {
            trail->next = entry_init(id, command);
        } else { // for beginning case when nothing is in bucket
            map->entries[index] = entry_init(id, command);
        }
    }
    return true;
}

Entry *get_label(LabelMap *map, char *id) {
    // STUDENT TODO: Retrieve the value associated with this label
    unsigned long index = hash_function(id) % map->capacity;
    Entry *curr = map->entries[index];
    //printf("INDEX AFTER:%ld\n", (long int) index);
    while (curr != NULL && strcmp(id, curr->id) != 0) { // While the IDs are not the same (& not null)
        curr = curr->next;
    }
    if (curr != NULL) { // ids are same, found what to return
        return curr;
    }
    printf("Label not found: %s\n", id);
    return NULL;
}
