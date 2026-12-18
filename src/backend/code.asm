cal :kill_lord_demon
hlc
:fib
pop [4]
push [4]
push 1
push -1
mul
add
push 0
je :endif0
push [4]
push 2
push -1
mul
add
push 0
je :endif1
push [4]
push [5]
push [6]
push [7]
push [4]
push 1
push -1
mul
add
cal :fib
pop [7]
pop [6]
pop [5]
pop [4]
push rax
push [4]
push [5]
push [6]
push [7]
push [4]
push 2
push -1
mul
add
cal :fib
pop [7]
pop [6]
pop [5]
pop [4]
push rax
add
pop [5]
push [5]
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
:kill_lord_demon
in
pop [7]
push [4]
push [5]
push [6]
push [7]
push [7]
cal :fib
pop [7]
pop [6]
pop [5]
pop [4]
push rax
pop [6]
push [6]
out
pop rdx
push 0
pop rax
ret
push 0
pop rax
ret
