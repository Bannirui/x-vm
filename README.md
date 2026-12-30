VM
---

## 1 BUILD

```sh
cmake -B build -S .
cmake --build build
```

## 2 QUICK START

```sh
# 读取汇编代码生成vm机器码
./build/app/vmc ./examples/fib.asm ./examples/fib.vm

# 加载vm机器码执行
./build/app/vmi ./examples/fib.vm
```