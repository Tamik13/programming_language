clear

clang++ -std=c++20 -O1 -g3 \
  -Wall -Wextra -Wpedantic \
  -Wconversion -Wsign-conversion -Wshadow-all \
  -Wcast-align -Wcast-qual \
  -Wformat=2 -Wformat-signedness \
  -Wfloat-equal -Wundef \
  -Wswitch-enum -Wswitch-default -Wimplicit-fallthrough \
  -Wmissing-declarations -Wnull-dereference \
  -Werror=vla -Werror=return-type \
  -Wno-dollar-in-identifier-extension \
  -fsanitize=address,undefined,float-divide-by-zero \
  -fsanitize-address-use-after-scope \
  -fno-omit-frame-pointer \
  ../PROGRAMMING_LANGUAGE/src/common/debugging.cpp \
  ../PROGRAMMING_LANGUAGE/src/common/bin_tree.cpp \
  ../PROGRAMMING_LANGUAGE/src/common/create_node.cpp \
  ../PROGRAMMING_LANGUAGE/src/common/symbol_table.cpp \
  ../PROGRAMMING_LANGUAGE/src/frontend/write.cpp \
  ../PROGRAMMING_LANGUAGE/src/frontend/lexer.cpp \
  ../PROGRAMMING_LANGUAGE/src/frontend/parser.cpp \
  ../PROGRAMMING_LANGUAGE/src/backend/postorder_to_asm.cpp \
  ../PROGRAMMING_LANGUAGE/src/main.cpp \
  -o /Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/bin/dbg_version

../PROGRAMMING_LANGUAGE/bin/dbg_version /Users/tamerlannagaev/prodva/PROGRAMMING_LANGUAGE/fib.txt
