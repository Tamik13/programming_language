#include <math.h>
#include <string.h>
#include <fcntl.h>
#include <assert.h>

#include "../../include/common/stack.h"
#include "../../include/backend/commands.h"

const double EPSILON         = 1e-6;
const size_t COUNT_REGISTERS = 8;
const size_t HEADER_SIZE     = 23;
const size_t RAM_SIZE        = 2048;

struct cmd_val_s {
    command_s command;
    double    value;
};

struct cpu_s {
    stack_s    stack;
    stack_s    ret_ln;
    double*    registers;
    size_t     pc;
    cmd_val_s* commands;
    size_t     commands_size;
    double*    ram;
};

typedef error_code_e(cmd_fun_t)(cpu_s* const);

struct cmd_to_fun_s {
    cmd_fun_t* const fun;
};

error_code_e processor_start           (cpu_s* const cpu);
error_code_e processor_load_program    (cpu_s* const cpu, const char* const bytecode_file_name);
error_code_e processor_execute_commands(cpu_s* const cpu);
error_code_e processor_push            (cpu_s* const cpu);
error_code_e processor_pop             (cpu_s* const cpu);
error_code_e processor_add             (cpu_s* const cpu);
error_code_e processor_mul             (cpu_s* const cpu);
error_code_e processor_div             (cpu_s* const cpu);
error_code_e processor_sqrt            (cpu_s* const cpu);
error_code_e processor_sin             (cpu_s* const cpu);
error_code_e processor_cos             (cpu_s* const cpu);
error_code_e processor_out             (cpu_s* const cpu);
error_code_e processor_in              (cpu_s* const cpu);
error_code_e processor_jmp             (cpu_s* const cpu);
error_code_e processor_jb              (cpu_s* const cpu);
error_code_e processor_ja              (cpu_s* const cpu);
error_code_e processor_je              (cpu_s* const cpu);
error_code_e processor_jae             (cpu_s* const cpu);
error_code_e processor_jbe             (cpu_s* const cpu);
error_code_e processor_jne             (cpu_s* const cpu);
error_code_e processor_cal             (cpu_s* const cpu);
error_code_e processor_ret             (cpu_s* const cpu);
error_code_e processor_hlc             (cpu_s* const cpu);
error_code_e incorrect_cmd             (cpu_s* const cpu);

void         log_dump_cpu     (cpu_s* const cpu);
error_code_e processor_destroy(cpu_s* const cpu);
double*      get_value        (cpu_s* const cpu);

const cmd_to_fun_s cmd_funcs[] = {{incorrect_cmd}, {processor_push}, {processor_pop},
                                  {processor_add}, {processor_mul},  {processor_div},
                                  {processor_out}, {processor_in},   {processor_sin},
                                  {processor_cos}, {processor_sqrt}, {processor_jmp},
                                  {processor_ja},  {processor_jb},   {processor_je},
                                  {processor_jae}, {processor_jbe},  {processor_jne},
                                  {processor_cal}, {processor_ret},  {processor_hlc}};

int main() {
    cpu_s        cpu        = {};
    error_code_e error_code = INIT_VALUE;

    error_code = processor_start(&cpu);
    if (error_code != SUCCESS) {
        PRINT_ERROR(error_code);
        return error_code;
    }

    error_code = processor_load_program(&cpu, "/Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/src/backend/bytecode.txt");
    if (error_code != SUCCESS) {
        PRINT_ERROR(error_code);
        return error_code;
    }

    error_code = processor_execute_commands(&cpu);
    if (error_code != SUCCESS) {
        PRINT_ERROR(error_code);
        return error_code;
    }

    return 0;
}


error_code_e processor_start(cpu_s* const cpu) {
    log_start();

    STACK_INIT(cpu->stack,  5);
    STACK_INIT(cpu->ret_ln, 5);

    cpu->registers = (double*)calloc(COUNT_REGISTERS, sizeof(double));

    if (cpu->registers == NULL) {
        LOG_ERROR("cant calloc registers");
        return ALLOCATION_ERROR;
    }

    cpu->ram = (double*)calloc(RAM_SIZE, sizeof(double));

    if (cpu->ram == NULL) {
        free(cpu->registers);
        LOG_ERROR("cant calloc ram");
        return ALLOCATION_ERROR;
    }

    cpu->pc            = 0;
    cpu->commands_size = 0;
    cpu->commands      = NULL;

    return SUCCESS;
}


error_code_e processor_load_program(cpu_s* const cpu, const char* const bytecode_file_name) {
    command_s    command             = {};
    double       value               = NAN;
    size_t       file_size           = 0;
    char         buffer[HEADER_SIZE] = "";

    SAFE_CALL(stat_get_size(bytecode_file_name, &file_size), );

    if (file_size == 0) {
        LOG_ERROR("empty file");
        return ALLOCATION_ERROR;
    }

    cpu->commands = (cmd_val_s*)calloc(file_size, sizeof(cmd_val_s));

    if (cpu->commands == NULL) {
        LOG_ERROR("cant calloc commands");
        return ALLOCATION_ERROR;
    }

    FILE* bytecode_file = fopen(bytecode_file_name, "rb");
    if (bytecode_file == NULL) {
        LOG_ERROR("cant open bytecode_file");
        return ERROR_DURING_OPEN;
    }

    fread(buffer, HEADER_SIZE, 1, bytecode_file);

    while (cpu->commands_size < file_size && fread(&command, sizeof(command), 1, bytecode_file) == 1) {
        cpu->commands[cpu->commands_size].command = command;

        if ((PUSH <= command.num && command.num <= POP) || (JMP <= command.num && command.num <= CAL)) {
            if (fread(&value, sizeof(value), 1, bytecode_file) != 1) {
                PRINT_ERROR(INCORRECT_PARAM);
                return INCORRECT_PARAM;
            }
            cpu->commands[cpu->commands_size].value = value;
        }

        cpu->commands_size++;
    }

    if (fclose(bytecode_file) == EOF) {
        LOG_ERROR("cant close bytecode_file");
        return ERROR_DURING_CLOSE;
    }

    cmd_val_s* reduced_commands = (cmd_val_s*)realloc(cpu->commands, sizeof(cmd_val_s) * cpu->commands_size);
    if (reduced_commands == NULL) {
        LOG_ERROR("cnat realloc reduced_commands");
        return ALLOCATION_ERROR;
    }

    cpu->commands = reduced_commands;

    return SUCCESS;
}


error_code_e processor_execute_commands(cpu_s* const cpu) {
    for (;cpu->pc < cpu->commands_size; cpu->pc++) {

        if (cpu->commands[cpu->pc].command.num == HLC) {
            break;
        }

        SAFE_CALL( cmd_funcs[(size_t)cpu->commands[cpu->pc].command.num].fun(cpu), )
    }

    return SUCCESS;
}


error_code_e processor_push(cpu_s* const cpu) {
    double*      addr       = get_value(cpu);

    if (addr == NULL) {
        return INCORRECT_PARAM;
    }

    SAFE_CALL( stack_push(&cpu->stack, *addr), )

    return SUCCESS;
}


error_code_e processor_pop(cpu_s* const cpu) {
    double*      addr       = get_value(cpu);

    if (addr == NULL) {
        return INCORRECT_PARAM;
    }

    SAFE_CALL( stack_pop(&cpu->stack, addr), )

    return SUCCESS;
}


error_code_e processor_add(cpu_s* const cpu) {
    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )
    SAFE_CALL( stack_push(&cpu->stack, first_elem + second_elem), )

    return SUCCESS;
}


error_code_e processor_mul(cpu_s* const cpu) {
    SAFE_CALL( stack_verify(&cpu->stack), )

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )
    SAFE_CALL( stack_push(&cpu->stack, first_elem * second_elem), )

    return SUCCESS;
}


error_code_e processor_div(cpu_s* const cpu) {
    SAFE_CALL( stack_verify(&cpu->stack), )

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (fabs(first_elem) <= EPSILON) {
        LOG_ERROR("divizion by zero");
        return DIVISION_BY_ZERO;
    }

    SAFE_CALL( stack_push(&cpu->stack,  second_elem / first_elem), )

    return SUCCESS;
}


error_code_e processor_sqrt(cpu_s* const cpu) {
    SAFE_CALL( stack_verify(&cpu->stack), )

    if (cpu->stack.size < 1) {
        LOG_ERROR( "processor_sqrt: ERROR stack->size < 1", );
        return INCORRECT_SIZE;
    }

    stack_element_t elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &elem), )
    SAFE_CALL( stack_push(&cpu->stack, sqrt(elem)), )

    return SUCCESS;
}


error_code_e processor_sin(cpu_s* const cpu) {
    SAFE_CALL( stack_verify(&cpu->stack), )

    if (cpu->stack.size < 1) {
        LOG_ERROR("stack->size < 1");
        return INCORRECT_SIZE;
    }

    stack_element_t elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &elem), )
    SAFE_CALL( stack_push(&cpu->stack, sin(elem)), )

    return SUCCESS;
}


error_code_e processor_cos(cpu_s* const cpu) {
    SAFE_CALL( stack_verify(&cpu->stack), )

    if (cpu->stack.size < 1) {
        LOG_ERROR("stack->size < 1");
        return INCORRECT_SIZE;
    }

    stack_element_t elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &elem), )
    SAFE_CALL( stack_push(&cpu->stack, cos(elem)), )

    return SUCCESS;
}


error_code_e processor_out(cpu_s* const cpu) {
    SAFE_CALL( stack_verify(&cpu->stack), )

    if (cpu->stack.size < 1) {
        printf("Stack is void\n");
        return SUCCESS;
    }

    printf("%lg\n", cpu->stack.data[cpu->stack.size - 1]);

    return SUCCESS;
}


error_code_e processor_in(cpu_s* const cpu) {
    assert(cpu != NULL);
    double value = NAN;

    printf("Enter num:");
    scanf("%lg", &value);
    SAFE_CALL( stack_push(&cpu->stack, value), )

    return SUCCESS;
}


error_code_e processor_jmp(cpu_s* const cpu) {
    assert(cpu != NULL);

    cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;

    return SUCCESS;
}


error_code_e processor_jb(cpu_s* const cpu) {
    assert(cpu != NULL);

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (first_elem < second_elem) {
        cpu->pc =  (size_t)cpu->commands[cpu->pc].value - 1;
    }

    return SUCCESS;
}


error_code_e processor_ja(cpu_s* const cpu) {
    assert(cpu != NULL);

    if (cpu->stack.size < 2) {
        LOG_ERROR("tack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (first_elem > second_elem) {
        cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;
    }

    return SUCCESS;
}


error_code_e processor_je(cpu_s* const cpu) {
    assert(cpu != NULL);

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (fabs(first_elem - second_elem) < EPSILON) {
        cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;
    }

    return SUCCESS;
}


error_code_e processor_jae(cpu_s* const cpu) {
    assert(cpu != NULL);

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (first_elem >= second_elem) {
        cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;
    }

    return SUCCESS;
}


error_code_e processor_jbe(cpu_s* const cpu) {
    assert(cpu != NULL);

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (first_elem <= second_elem) {
        cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;
    }

    return SUCCESS;
}



error_code_e processor_jne(cpu_s* const cpu) {
    assert(cpu != NULL);

    if (cpu->stack.size < 2) {
        LOG_ERROR("stack->size < 2");
        return INCORRECT_SIZE;
    }

    stack_element_t  first_elem = 0;
    stack_element_t second_elem = 0;

    SAFE_CALL( stack_pop(&cpu->stack,  &first_elem), )
    SAFE_CALL( stack_pop(&cpu->stack, &second_elem), )

    if (fabs(first_elem - second_elem) > EPSILON) {
        cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;
    }

    return SUCCESS;
}


error_code_e processor_cal(cpu_s* const cpu) {
    assert(cpu != NULL);

    error_code_e error_code = stack_push(&cpu->ret_ln, cpu->pc + 1);
    if (error_code != SUCCESS) {
        return error_code;
    }
    cpu->pc = (size_t)cpu->commands[cpu->pc].value - 1;

    return SUCCESS;
}


error_code_e processor_ret(cpu_s* const cpu) {
    assert(cpu != NULL);
    double value = 0;

    error_code_e error_code = stack_pop(&cpu->ret_ln, &value);
    if (error_code != SUCCESS) {
        return error_code;
    }
    cpu->pc = (size_t)value - 1;

    return SUCCESS;
}


error_code_e processor_dmp(cpu_s* const cpu) {
    assert(cpu != NULL);

    return SUCCESS;
}


error_code_e processor_hlc(cpu_s* const cpu) {
    assert(cpu != NULL);

    SAFE_CALL( processor_destroy(cpu), )

    return SUCCESS;
}


error_code_e incorrect_cmd(cpu_s* const cpu) {
    assert(cpu != NULL);

    return INCORRECT_PARAM;
}


error_code_e processor_destroy(cpu_s* const cpu) {
    assert(cpu != NULL);

    stack_destroy(&cpu->stack);
    stack_destroy(&cpu->ret_ln);
    free(cpu->registers);
    free(cpu->commands);
    free(cpu->ram);
    cpu->pc            = 0;
    cpu->commands_size = 0;

    return SUCCESS;
}


double* get_value(cpu_s* const cpu) {
    if (cpu->commands[cpu->pc].command.ram) {

        if (cpu->commands[cpu->pc].command.konst) {
            return &cpu->ram[(size_t)cpu->commands[cpu->pc].value];

        } else if (cpu->commands[cpu->pc].command.reg) {
            return &cpu->ram[(size_t)cpu->registers[(size_t)cpu->commands[cpu->pc].value]];
        } else {
            return NULL;
        }

    } else if (cpu->commands[cpu->pc].command.konst) {
        if (cpu->commands[cpu->pc].command.num == POP) {
            return NULL;
        }

        return &cpu->commands[cpu->pc].value;

    } else if (cpu->commands[cpu->pc].command.reg) {
        return &cpu->registers[(size_t)cpu->commands[cpu->pc].value];
    }

    return NULL;
}


void log_dump_cpu(cpu_s* const cpu) {
    assert(cpu != NULL);
    error_code_e error_code = INIT_VALUE;


    LOG("FUNCTION: log_dump_cpu");
    LOG("{");

    error_code = stack_verify(&cpu->stack);

    if (error_code == SUCCESS) {
        stack_dmp(&cpu->stack);
    } else {
        LOG("\tstack cant be printed\n");
    }

    LOG("\tip            = %zu\n", cpu->pc);
    LOG("\tcommands_size = %zu\n", cpu->commands_size);
    LOG("\tcommands[%p] {\n",      cpu->commands);

    for (size_t ind = 0; ind < cpu->commands_size; ind++) {

        LOG("\t\t[%zu] = %d%d%d %d", ind, cpu->commands[ind].command.konst, cpu->commands[ind].command.reg,
                                          cpu->commands[ind].command.ram, cpu->commands[ind].command.num);

        if ((PUSH <= cpu->commands[ind].command.num && cpu->commands[ind].command.num <= POP) ||
             (JMP <= cpu->commands[ind].command.num && cpu->commands[ind].command.num <= CAL)) {
            LOG(" %lg", cpu->commands[ind].value);
        }

        if (ind == cpu->pc) {
            LOG(" <[");
        }

        LOG("\n");
    }

    LOG("\t}\n");
    LOG("\tregisters[%p] {\n", cpu->registers);

    for (size_t ind = 0; ind < COUNT_REGISTERS; ind++) {
        LOG("\t\t[%zu] = %lg\n", ind, cpu->registers[ind]);
    }

    LOG("\t}\n");
    LOG("}\n");
}
