# DUP测试 复制距离栈顶n远的元素
# dup指令只支持+int操作数 如果后面跟着的是label标签 在翻译汇编过程中就会报错
# ERROR: line 8: instruction `dup` expects a non-negative integer stack offset `label2`

push 1.1
push 2.2
push 0

dup 1 # 复制2.2 
dup 0 # 复制栈顶2.2