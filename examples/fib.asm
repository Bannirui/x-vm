  # asm源码
# 斐波那契数
    push 0
    push 1
label:
    dup 1
    dup 1
    plus #代码后注释1
    jmp label # 代码后注释2