clear

clang++ ../PROGRAMMING_LANGUAGE/src/common/debugging.cpp \
        ../PROGRAMMING_LANGUAGE/src/backend/assembler.cpp \
        -Wc++14-compat -Wmissing-declarations -Wcast-align -Wcast-qual -Wchar-subscripts -Wbitwise-instead-of-logical -Wbitwise-instead-of-logical -Wconversion  -Wctor-dtor-privacy -Wempty-body -Wfloat-equal -Wformat-nonliteral -Wformat-security -Wformat-signedness -Wlogical-op-parentheses -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith -Wshadow-all -Wsign-conversion -Winteger-overflow -Wfixed-point-overflow -Wmissing-noreturn -Wswitch-default -Wswitch-enum -Wundef  -Wunreachable-code-aggressive -Wunused -Wno-missing-field-initializers -Wno-narrowing -Wno-old-style-cast -Wstack-protector -Werror=vla -fsanitize=address,undefined -Wall -Wextra \
        -o /Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/bin/asm

/Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/bin/asm /Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/src/backend/code.asm

clang++  ../PROGRAMMING_LANGUAGE/src/common/debugging.cpp \
         ../PROGRAMMING_LANGUAGE/src/common/stack.cpp \
         ../PROGRAMMING_LANGUAGE/src/backend/processor.cpp \
         -Wall -Wextra -Weffc++ -Wc++14-compat -Wmissing-declarations -Wcast-align -Wcast-qual -Wchar-subscripts -Wbitwise-instead-of-logical -Wbitwise-instead-of-logical -Wconversion  -Wctor-dtor-privacy -Wempty-body -Wfloat-equal -Wformat-nonliteral -Wformat-security -Wformat-signedness -Wlogical-op-parentheses -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith -Wshadow-all -Wsign-conversion -Winteger-overflow -Wfixed-point-overflow -Wmissing-noreturn -Wswitch-default -Wswitch-enum -Wundef  -Wunreachable-code-aggressive -Wunused -Wno-missing-field-initializers -Wno-narrowing -Wno-old-style-cast -Wstack-protector -Werror=vla -fsanitize=address,undefined -Wall -Wextra \
        -o /Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/bin/processor

/Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/bin/processor
