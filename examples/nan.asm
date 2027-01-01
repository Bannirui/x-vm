# NaN 测试
# 1. 0.0 / 0.0 产生 NaN 并打印
push 0.0
push 0.0
div
print_debug

# 2. NaN != NaN，比较结果为 false
push 0.0
push 0.0
div
push 0.0
push 0.0
div
eq
print_debug

# 3. NaN 参与算术仍是 NaN
push 0.0
push 0.0
div
push 1.0
plus
print_debug

# 4. NaN 为假值：jmp_if 不跳转，执行下面的分支打印 42
push 0.0
push 0.0
div
jmp_if nan_is_truthy
push 42
print_debug
halt

nan_is_truthy:
push 99
print_debug
halt
