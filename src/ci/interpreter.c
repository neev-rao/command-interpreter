#include "interpreter.h"
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "command_type.h"
#include "mem.h"

static bool    cond_holds(Interpreter *intr, BranchCondition cond);
static int64_t fetch_number_value(Interpreter *intr, Operand *op, bool is_im);
static bool    print_base(Interpreter *intr, Command *cmd);



void interpreter_init(Interpreter *intr, LabelMap *map) {
    if (!intr) {
        return;
    }

    intr->had_error  = false;
    intr->label_map  = map;
    intr->is_greater = false;
    intr->is_equal   = false;
    intr->is_less    = false;
    intr->the_stack  = NULL;

    for (size_t i = 0; i < NUM_VARIABLES; i++) {
        intr->variables[i] = 0;
    }
}

void interpret(Interpreter *intr, Command *commands) {
    if (!intr || !commands) {
        return;
    }

    Command *current = commands;
    while (current && !intr->had_error) {
        switch (current->type) {
            // STUDENT TODO: process the commands and take actions as appropriate
            default:
                break;
            case CMD_MOV:
                intr->variables[current->destination.num_val] = current->val_a.num_val;
                current = current->next;
                break;
            case CMD_ADD:
                if (current->is_b_immediate) {
                    intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] + current->val_b.num_val;
                } else {
                    intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] + intr->variables[current->val_b.num_val];
                }
                current = current->next;
                break;
            case CMD_SUB:
                if (current->is_b_immediate) {
                    intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] - current->val_b.num_val;
                } else {
                    intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] - intr->variables[current->val_b.num_val];
                }
                current = current->next;
                break;
            case CMD_CMP:
                intr->is_equal = false;
                intr->is_greater = false;
                intr->is_less = false;
                if (current->is_b_immediate) {
                    if (intr->variables[current->val_a.num_val] > current->val_b.num_val) {
                        intr->is_greater = true;
                    } else if (intr->variables[current->val_a.num_val] < current->val_b.num_val) {
                        intr->is_less = true;
                    } else {
                        intr->is_equal = true;
                    }
                } else {
                    if (intr->variables[current->val_a.num_val] > intr->variables[current->val_b.num_val]) {
                        intr->is_greater = true;
                    } else if (intr->variables[current->val_a.num_val] < intr->variables[current->val_b.num_val]) {
                        intr->is_less = true;
                    } else {
                        intr->is_equal = true;
                    }
                }
                current = current->next;
                break;
            case CMD_CMP_U:
                intr->is_equal = false;
                intr->is_greater = false;
                intr->is_less = false;
                if (current->is_b_immediate) {
                    if ((uint64_t)intr->variables[current->val_a.num_val] > (uint64_t)current->val_b.num_val) {
                        intr->is_greater = true;
                    } else if ((uint64_t)intr->variables[current->val_a.num_val] < (uint64_t)current->val_b.num_val) {
                        intr->is_less = true;
                    } else {
                        intr->is_equal = true;
                    }
                } else {
                    if ((uint64_t)intr->variables[current->val_a.num_val] > (uint64_t)intr->variables[current->val_b.num_val]) {
                        intr->is_greater = true;
                    } else if ((uint64_t)intr->variables[current->val_a.num_val] < (uint64_t)intr->variables[current->val_b.num_val]) {
                        intr->is_less = true;
                    } else {
                        intr->is_equal = true;
                    }
                }
                current = current->next;
                break;
            case CMD_PRINT:
                print_base(intr, current);
                current = current->next;
                break;
            case CMD_AND:
                intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] & intr->variables[current->val_b.num_val];
                current = current->next;
                break;
            case CMD_EOR:
                intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] ^ intr->variables[current->val_b.num_val];
                current = current->next;
                break;
            case CMD_ORR:
                intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] | intr->variables[current->val_b.num_val];
                current = current->next;
                break;
            case CMD_LSL:
                intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] << current->val_b.num_val;
                current = current->next;
                break;
            case CMD_LSR:
                intr->variables[current->destination.num_val] = (uint64_t) intr->variables[current->val_a.num_val] >> current->val_b.num_val;
                current = current->next;
                break;
            case CMD_ASR:
                intr->variables[current->destination.num_val] = intr->variables[current->val_a.num_val] >> current->val_b.num_val;
                current = current->next;
                break;
            case CMD_LOAD:
                if (current->is_b_immediate) {
                    // Clear to prevent remaining bytes from messing with new value
                    intr->variables[current->destination.num_val] = 0;
                    if (!mem_load((uint8_t *) &(intr->variables[current->destination.num_val]), (size_t) current->val_b.num_val, current->val_a.num_val)) {
                        intr->had_error = true;
                        break;
                    }
                } else {
                    // Need to store to prevent edge case of assigning variable contents to itself (cuz we clear it before)
                    int64_t contents = intr->variables[current->val_b.num_val];
                    // Clear to prevent remaining bytes from messing with new value
                    intr->variables[current->destination.num_val] = 0;
                    if (!mem_load((uint8_t *) &(intr->variables[current->destination.num_val]), contents, current->val_a.num_val)) {
                        intr->had_error = true;
                        break;
                    }  
                }
                current = current->next;
                break;
            case CMD_STORE:
                if (current->is_a_immediate) {
                    if (!mem_store((uint8_t *) &(intr->variables[current->destination.num_val]), current->val_a.num_val, current->val_b.num_val)) {
                        intr->had_error = true;
                        break;
                    }                
                } else {
                    if (!mem_store((uint8_t *) &(intr->variables[current->destination.num_val]), intr->variables[current->val_a.num_val], current->val_b.num_val)) {
                        intr->had_error = true;
                        break;
                    }  
                }
                current = current->next;
                break;
            case CMD_PUT: {
                uint8_t *curr = (uint8_t *) current->val_a.str_val;
                size_t offset;
                if (current->is_b_immediate) {
                    offset = current->val_b.num_val;
                } else {
                    offset = intr->variables[current->val_b.num_val];
                }
                while (*curr != '"') {
                    if (!mem_store(curr, offset, 1)) {
                        intr->had_error = true;
                        break;
                    }
                    curr++;
                    offset++;
                }
                char nul = '\0';
                if (!mem_store((uint8_t *) &nul, offset, 1)) {
                    intr->had_error = true;
                    break;
                }
                current = current->next;
                break;
            }
            case CMD_BRANCH: {
                bool cond = false;
                if (current->branch_condition == BRANCH_ALWAYS) {
                    cond = true;
                } else if(current->branch_condition == BRANCH_EQUAL && intr->is_equal) {
                    cond = true;
                } else if(current->branch_condition == BRANCH_GREATER_EQUAL && (intr->is_equal || intr->is_greater)) {
                    cond = true;
                } else if (current->branch_condition == BRANCH_GREATER && intr->is_greater) {
                    cond = true;
                } else if (current->branch_condition == BRANCH_LESS_EQUAL && (intr->is_equal || intr->is_less)) {
                    cond = true;
                } else if (current->branch_condition == BRANCH_LESS && intr->is_less) {
                    cond = true;
                } else if (current->branch_condition == BRANCH_NOT_EQUAL && !intr->is_equal) {
                    cond = true;
                }
                if (cond) {
                    char *label = current->val_a.str_val;
                    Entry *entry = get_label(intr->label_map, label);
                    if (entry != NULL) {
                        current = entry->command;
                    } else {
                        intr->had_error = true;
                    }
                } else {
                    current = current->next;
                }
                break;
            }
            case CMD_CALL: {
                StackEntry *record = calloc(1, sizeof(StackEntry));
                if (!record) {
                    intr->had_error = true;
                    break;
                }
                record->command = current->next;
                Entry *entry = get_label(intr->label_map, current->val_a.str_val);
                if (!entry) {
                    intr->had_error = true;
                    free(record);
                    break;
                }
                current = entry->command;
                for (int i = 0; i < NUM_VARIABLES; i++) {
                    record->variables[i] = intr->variables[i];
                }
                record->next = intr->the_stack;
                intr->the_stack = record;
                break;
            }
            case CMD_RET:
                if (intr->the_stack == NULL) {
                    //END INTERPRETATION WITHOUT ERROR
                    return;
                }
                StackEntry *old = intr->the_stack;
                current = intr->the_stack->command;
                for (int i = 1; i < NUM_VARIABLES; i++) {
                    intr->variables[i] = intr->the_stack->variables[i];
                }
                intr->the_stack = intr->the_stack->next;
                free(old);
                break;
        }
    }

    // Week 4: free the stack at the end
}

void print_interpreter_state(Interpreter *intr) {
    if (!intr) {
        return;
    }

    printf("Error: %d\n", intr->had_error);
    printf("Flags:\n");
    printf("Is greater: %d\n", intr->is_greater);
    printf("Is equal: %d\n", intr->is_equal);
    printf("Is less: %d\n", intr->is_less);

    printf("\n");

    printf("Variable values:\n");
    for (size_t i = 0; i < NUM_VARIABLES; i++) {
        printf("x%zu: %" PRId64 "", i, intr->variables[i]);

        if (i < NUM_VARIABLES - 1) {
            printf(", ");
        }

        if ((i + 1) % 8 == 0) {
            printf("\n");
        }
    }

    printf("\n");
}

/**
 * @brief Fetches the appropriate value from the given operand.
 *
 * @param intr The pointer to the interpreter holding variable state.
 * @param op The operand used to fetch the value.
 * @param is_im A boolean representing whether this value is an immediate or
 * must be read in from the interpreter state.
 * @return The fetched value.
 */
static int64_t fetch_number_value(Interpreter *intr, Operand *op, bool is_im) {
    // STUDENT TODO: Fetch either a variable from the interpreter's state or directly output a value
    return -1;
}

/**
 * @brief Determines whether a given branch condition holds.
 *
 * @param intr The pointer to the interpreter holding the result of the
 * comparison.
 * @param cond The condition to check.
 * @return True if the given condition holds, false otherwise.
 */
static bool cond_holds(Interpreter *intr, BranchCondition cond) {
    // STUDENT TODO: Determine whether a given condition holds using the interpreter's state
    return false;
}

/**
 * @brief Prints the given command's value in a specified base.
 *
 * @param intr The pointer to the interpreter holding variable state.
 * @param cmd The command being processed.
 * @return True whether the print was successful, false otherwise.
 */
static bool print_base(Interpreter *intr, Command *cmd) {
    long long num = 0;
    // var base case
    if (!(cmd->is_a_immediate)) {
        num = intr->variables[cmd->val_a.num_val];
    } else { // num base
        num = cmd->val_a.num_val;
    }
    // Decimal, heX, Binary, String cases
    if (cmd->val_b.base == 'd') {
        printf("%lld\n", num);
    } else if (cmd->val_b.base == 'x') {
        printf("0x%llx\n", (unsigned long long) num);
    } else if (cmd->val_b.base == 'b') {
        unsigned long long unsignedNum = (unsigned long long) num;
        char binary[65];
        int index = 0;
        if (unsignedNum == 0) {
            printf("0b0\n");
            return 0;
        }
        while (unsignedNum != 0) {
            binary[index++] = (unsignedNum % 2) + '0';
            unsignedNum /= 2;
        }
        printf("0b");
        for (int i = index - 1; i >= 0; i--) {
            printf("%c", binary[i]);
        }
        printf("\n");
        return true;
    } else if (cmd->val_b.base == 's') {
        size_t offset;
        if (cmd->is_a_immediate) { // num s case
            offset = cmd->val_a.num_val; 
        } else { // var s case
            offset = intr->variables[cmd->val_a.num_val];
        }
        char temp = 'X';
        while (temp != '\0') {
            mem_load((uint8_t *) &temp, offset, 1);
            if (temp != '\0') {
                printf("%c", temp);
                offset++;
            }
        }
        printf("\n");
        return true;
    } 
    else {
        return false;
    }
    return true;  
}