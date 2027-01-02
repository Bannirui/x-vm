push 1.1
push 2.2
push 3.3
swap
dup 0 # 防止因为print_debug破坏栈结构 先复制一份
print_debug # 观察