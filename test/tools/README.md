# 多提供节点共享内存测试工具

`multi_provider_shmem_test.cpp`由原 `example/03_multi_provider_shmem.cpp` 迁移，
用于硬件环境下的功能验证，不属于自动运行的单元测试。

程序先按成员顺序普通映射池，对每个成员对应的全部内存写入不同字节值，再解除映射，
以 4 MiB 粒度交织映射同一个池并逐字节校验。各成员容量可以不同，后续轮次跳过已映射完的成员。
NONCACHE/ONLY_IMPORT_NONCACHE 模式直接访问；其他 cache 模式在访问前后切换 ownership。
创建、普通映射、交织映射成功后都等待输入 `c`；输入关闭时进入清理流程。

## 编译

在仓库根目录执行，需具备项目构建依赖：

```shell
cmake -S . -B build/multi-provider-test -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TEST=ON -DDEBUG_UT=OFF -DDEBUG_FUZZ=OFF -DENABLE_PTRACER=OFF
cmake --build build/multi-provider-test --target multi_provider_shmem_test --parallel 8
```

程序位于 `build/multi-provider-test/test/tools/multi_provider_shmem_test`。
运行时确保动态库加载路径包含配套 SDK 及其依赖；不要与旧版 SDK 混用。
执行 `install` 目标时，工具安装到构建目录的 `output_test/bin`。

## 运行

需要 UB 硬件、运行中的 UBSE 和 ubsmd，以及与示例相同的接口权限。
每个指定的 Socket须有指定大小的可用内存。

```shell
# 默认每个成员 128 MiB，NONCACHE，SDK 日志级别 info
./build/multi-provider-test/test/tools/multi_provider_shmem_test 2 provider-0 provider-1

# 自定义大小，以 MiB 为单位，自动启用 CUSTOM_SIZE
./build/multi-provider-test/test/tools/multi_provider_shmem_test \
    --log-level 0 --flags 0x2 2 provider-0 128 provider-1 256

# 两台主机各提供两个 Socket，共四个成员、768 MiB
./build/multi-provider-test/test/tools/multi_provider_shmem_test \
    4 provider-0:0 128 provider-0:1 256 provider-1:0 128 provider-1:1 256

# 仅允许 provider-0 和 reader 映射，两个 Socket 都来自 provider-0
./build/multi-provider-test/test/tools/multi_provider_shmem_test \
    --region provider-0 --region reader 2 provider-0:0 provider-0:1

# cache 模式
./build/multi-provider-test/test/tools/multi_provider_shmem_test \
    --log-level 1 --flags 0 2 provider-0 64 provider-1 128
```

每个 `--region` 指定一台物理主机，名单须包含所有提供节点，当前最多 16 台。不指定时使用全量节点。
工具会在创建节点执行映射。若创建节点不在名单内，建池可成功，首次映射应失败。

选项必须放在成员数前。日志级别：0=debug、1=info、2=warning、3=error、4=critical。
`--flags` 接受十进制或 `0x` 十六进制创建 flags，不是映射时的 `MAP_*`。
成员数量为 2～256，每项写作 `hostname[:socket_id]`。Socket ID 使用十进制，省略时默认为 0，不能为 `UINT32_MAX`。
同一主机可以指定不同 Socket。`provider-0` 与 `provider-0:0` 视为重复成员。显式大小必须为 4 MiB 的正整数倍。
不支持 WITH_LOCK；不支持 MEM_ANONYMOUS，因为首次解除映射后还要重新映射同一个池。

此工具会遍历整个池，内存需求及耗时随成员数和大小增长。清理时 unmap 最多尝试两次；
仍失败则保留池并打印名称，不直接删除仍在使用的对象。
简洁的交织映射用法见 [03 示例](../../example/03_interleaved_shmem.cpp)。
