# Boost.Asio Coroutine Stack Allocator Comparison

This project demonstrates the different [Boost.Context stack allocators](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack.html) used with [Boost.Asio stackful coroutines](https://www.boost.org/doc/libs/1_84_0/doc/html/boost_asio/overview/composition/spawn.html). Each coroutine recursively counts lines in a file, stressing the stack to demonstrate overflow behavior.

## Build

```bash
make all       # build all variants
make segmented # requires GCC with -fsplit-stack support
```

## Stack Overflow Behavior

| Allocator | Stack Size | Binary | On Overflow |
|---|---|---|---|
| [fixedsize_stack](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack/fixedsize.html) | 64K (small) | `line_counter_fixedsize_small` | Silent heap corruption (`malloc` uses `sbrk`/heap for small allocations) |
| [fixedsize_stack](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack/fixedsize.html) | 1MB | `line_counter_fixedsize` | Immediate SIGSEGV (`malloc` uses `mmap` for allocations >128K) |
| [protected_fixedsize_stack](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack/protected_fixedsize.html) | 64K (small) | `line_counter_protected_small` | Immediate SIGSEGV (explicit guard page via `mprotect`) |
| [protected_fixedsize_stack](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack/protected_fixedsize.html) | 1MB | `line_counter_protected` | Immediate SIGSEGV (explicit guard page via `mprotect`) |
| [pooled_fixedsize_stack](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack/pooled_fixedsize.html) | 1MB | `line_counter_pooled` | Silent corruption of adjacent pool stack, eventual crash |
| [segmented_stack](https://www.boost.org/doc/libs/1_84_0/libs/context/doc/html/context/stack/segmented.html) | 512K initial | `line_counter_segmented` | Grows automatically, no overflow |

