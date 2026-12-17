cal :main
hlc

:fib
    pop [3]
    push [3]
    push 1
    push -1
    mul
    add
    push 0
    je :endif0
    push [3]
    push 2
    push -1
    mul
    add
    push 0
    je :endif1
    push [3]
    push [4]
    push [5]
    push [3]
    push 1
    push -1
    mul
    add
    cal :fib
    pop [5]
    pop [4]
    pop [3]
    push rax
    push [3]
    push [4]
    push [5]
    push [3]
    push 2
    push -1
    mul
    add
    cal :fib
    pop [5]
    pop [4]
    pop [3]
    push rax
    add
    pop [4]
    push [4]
    pop rax
    ret
    :endif1
    :endif0
    push 1
    pop rax
    ret
    push 0
    pop rax
    ret

:main
    push [3]
    push [4]
    push [5]
    push 20
    cal :fib
    pop [5]
    pop [4]
    pop [3]
    push rax
    pop [5]
    push [5]
    out
    pop rdx
    push 0
    pop rax
    ret
    push 0
    pop rax
    ret
