cal :kill_lord_demon
hlc
:fib
pop [0]
push [0]
push 1
push -1
mul
add
push 0
je :endif0
push [0]
push 2
push -1
mul
add
push 0
je :endif1
push [0]
push [1]
push [2]
push [3]
push [4]
push [5]
push [6]
push [0]
push 1
push -1
mul
add
cal :fib
pop [6]
pop [5]
pop [4]
pop [3]
pop [2]
pop [1]
pop [0]
push rax
push [0]
push [1]
push [2]
push [3]
push [4]
push [5]
push [6]
push [0]
push 2
push -1
mul
add
cal :fib
pop [6]
pop [5]
pop [4]
pop [3]
pop [2]
pop [1]
pop [0]
push rax
add
pop [1]
push [1]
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
:cycle
pop [2]
push 9999
pop [4]
push [2]
push 0
je :endif2
push [0]
push [1]
push [2]
push [3]
push [4]
push [5]
push [6]
push [2]
push 1
push -1
mul
add
cal :cycle
pop [6]
pop [5]
pop [4]
pop [3]
pop [2]
pop [1]
pop [0]
push rax
pop [3]
push [0]
push [1]
push [2]
push [3]
push [4]
push [5]
push [6]
push [2]
cal :fib
pop [6]
pop [5]
pop [4]
pop [3]
pop [2]
pop [1]
pop [0]
push rax
pop [3]
push [2]
out
pop rdx
push [3]
out
pop rdx
push [4]
out
pop rdx
push 0
pop rax
ret
:endif2
push 0
pop rax
ret
push 0
pop rax
ret
:kill_lord_demon
in
pop [6]
push [0]
push [1]
push [2]
push [3]
push [4]
push [5]
push [6]
push [6]
cal :cycle
pop [6]
pop [5]
pop [4]
pop [3]
pop [2]
pop [1]
pop [0]
push rax
push 0
pop rax
ret
push 0
pop rax
ret
