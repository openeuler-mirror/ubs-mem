---
description: 介绍 UBS Memory 对外提供的各种接口。
keywords: [初始化, 共享域, 内存共享, 内存借用]
changefreq: monthly
---

# API接口

## 说明

### 头文件列表

开发代码时所需的头文件如[表1](#table004)所示。

**表 1 <a name="table004"></a>** 头文件列表

|头文件名称|用途|
|--|--|
|ubs_mem_def.h|定义公共的错误码和查询类型。|
|ubs_mem.h|定义了UBS Memory对外接口。|

### 设置进程运行环境

- SDK库和头文件的安装路径取决于软件包格式：

    | 产物 | RPM | DEB |
    |-----|-----|-----|
    | SDK库 | `/usr/lib64/libubsm_sdk.so` | `/usr/lib/<multiarch>/libubsm_sdk.so` |
    | 头文件 | `/usr/include/ubs_mem/` | `/usr/include/ubs_mem/` |

- 使用SDK头文件时，可包含`<ubs_mem/ubs_mem.h>`和`<ubs_mem/ubs_mem_def.h>`；也可以增加编译选项
  `-I/usr/include/ubs_mem`，继续使用原头文件名称。

- RPM和DEB均将SDK库安装到系统库目录，通常无需额外设置`LD_LIBRARY_PATH`。

- 当前版本锁的有效期默认为30s，故障恢复流程受UBS Comm建链重试的次数影响，为保证ubsmd故障恢复功能稳定，需设置如下环境变量：

    ```bash
    export HCOM_CONNECTION_RETRY_TIMES=2
    ```

- 为了保证正常使用UBS Memory SDK功能，需要将用户添加到ubsmd用户组中。

    ```bash
    usermod -aG ubsmd {UBSM-install-user}
    ```

## 接口

### 初始化

#### ubsmem\_init\_attributes

**接口功能**

构造UBSM SDK初始化函数参数，将参数设置为默认值。

**接口格式**

```C++
int ubsmem_init_attributes(ubsmem_options_t *ubsm_shmem_opts);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|ubsm_shmem_opts|ubsmem_options_t *|出参|初始化函数ubsmem_initialize的参数。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_initialize

**接口功能**

UBSM SDK初始化函数，使用UBSM功能前需要调用此函数，依赖UBSM服务。

**接口格式**

```C++
int ubsmem_initialize(const ubsmem_options_t *ubsm_shmem_opts);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|ubsm_shmem_opts|const ubsmem_options_t *|入参|初始化函数入参，需要先通过ubsmem_init_attributes函数对参数进行初始化。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_finalize

**接口功能**

用于退出UBSM SDK功能的函数，回收SDK使用的资源。

**接口格式**

```C++
int ubsmem_finalize(void);
```

**参数说明**

无

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_set\_logger\_level

**接口功能**

设置UBSM打印日志级别。

**接口格式**

```C++
int ubsmem_set_logger_level(int level);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|level|int|入参|打印日志最高级别，对应级别如下：<ul><li>0：debug（默认）</li><li>1：info</li><li>2：warning</li><li>3：error</li><li>4：critical</li></ul>|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_set\_extern\_logger

**接口功能**

自定义UBSM日志打印函数。

**接口格式**

```C++
int ubsmem_set_extern_logger(void (*func)(int level, const char *msg));
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|func|`void (*)(int level, const char *msg)`|入参|UBSM组件日志定向打印函数。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

### 共享域

共享域（region）是一组节点的组合，内存共享和借用都限制在一个指定的共享域内。

#### ubsmem\_lookup\_regions

**接口功能**

查询当前节点的相关拓扑信息，如互联节点数以及对应节点的hostname。

**接口格式**

```C++
int ubsmem_lookup_regions(ubsmem_regions_t *regions);
```

**参数说明<a id="parameter01"></a>**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|regions|ubsmem_regions_t *|出参|互联节点数以及对应节点的hostname。|

相关结构体类型和常量定义：

```C++
#define MAX_HOST_NAME_DESC_LENGTH 64
#define MAX_REGION_NODE_NUM 16
#define MAX_REGIONS_NUM 6

typedef struct {
  char host_name[MAX_HOST_NAME_DESC_LENGTH];  // 需包含 '\0'
  bool affinity;  // 节点亲和，设置为true时则指定从该节点申请共享或借用内存
} ubsmem_region_node_desc_t;

typedef struct {
  int host_num;
  ubsmem_region_node_desc_t hosts[MAX_REGION_NODE_NUM];
} ubsmem_region_attributes_t;

typedef struct {
  int num;
  ubsmem_region_attributes_t region[MAX_REGIONS_NUM];
} ubsmem_regions_t;
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_create\_region

**接口功能**

创建共享域。

>[!NOTE] 说明
>region仅在其创建的节点上有效，并且只能在该节点上使用。

**接口格式**

```C++
int ubsmem_create_region(const char *region_name, size_t size, const ubsmem_region_attributes_t *reg_attr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|region_name|const char *|入参|共享域名称，节点内唯一标识。最大有效长度为47字节（不包括“\0”）。|
|size|size_t|入参|控制资源使用，当前不支持quota，必须填0。|
|reg_attr|const ubsmem_region_attributes_t *|入参|指定属于该共享域的节点以及亲和节点，亲和节点用于创建指定节点的共享内存。相关结构体类型和常量定义请参见ubsmem_lookup_regions章节的[参数说明](#parameter01)。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_lookup\_region

**接口功能**

查询共享域信息。

>[!NOTE] 说明
>region仅在创建它的节点上有效，只能在该节点上查询，其他节点无法查询。

**接口格式**

```C++
int ubsmem_lookup_region(const char *region_name, ubsmem_region_desc_t *region_desc);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|region_name|const char *|入参|共享域名称，节点内唯一标识。最大有效长度为47字节（不包括“\0”）。|
|region_desc|ubsmem_region_desc_t *|出参|共享域信息，如域内节点数、对应节点hostname以及亲和性。|

相关结构体类型和常量定义如下：

```C++
#define MAX_REGION_NAME_DESC_LENGTH 48

typedef struct {
    char region_name[MAX_REGION_NAME_DESC_LENGTH];
    size_t size;
    ubsmem_region_attributes_t region_attr;
} ubsmem_region_desc_t;
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_destroy\_region

**接口功能**

销毁共享域。

>[!NOTE] 说明
>
>- region仅在创建它的节点上有效，只能在该节点上进行删除操作，其他节点无法删除。
>- region删除后，无法通过该region创建共享内存或借用内存，但之前已创建的共享内存或借用内存仍可继续使用。

**接口格式**

```C++
int ubsmem_destroy_region(const char *region_name);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|region_name|const char *|入参|共享域名称，节点内唯一标识。最大有效长度为47字节（不包括“\0”）。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

### 内存共享

#### ubsmem\_shmem\_allocate

**接口功能**

创建共享内存对象。

>[!NOTE] 说明
>
>- 当用户的进程绑定了指定的NUMA节点时，系统会从具有NUMA亲和性的节点申请共享内存。
>- 如果在指定的NUMA节点上申请内存失败，系统会尝试从其他节点申请内存。若希望通过绑定特定NUMA节点来提升性能，需及时判断内存是否成功从目标节点分配。

**接口格式**

```C++
int ubsmem_shmem_allocate(const char *region_name, const char *name, size_t size, mode_t mode, uint64_t flags);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|region_name|const char *|入参|共享域名称（默认域为“default”，包含与当前节点全互联的节点）。|
|name|const char *|入参|共享内存名称。全局唯一标识，最大有效长度为47字节（不包括“\0”），仅允许使用大小写字母、数字、“.”、“:”、“-”和“_”。|
|size|size_t|入参|共享内存size，最小4MB，需为4MB整数倍，单位为字节。<br>该参数的最小值与南向依赖UBSE中的配置项 [obmm.memory.block.size](https://atomgit.com/openeuler/ubs-engine/blob/master/docs/zh/ubse/ubse_configuration_instructions.md) 有关。共享内存以FD的形式进行管理，每个FD管理 `obmm.memory.block.size` 大小的内存。共享内存在导出导入时会以该配置项向上取整对齐。<br>例如：该配置项为128MB，创建共享内存时传入size是4MB，实际上会创建出128MB的共享内存。|
|mode|mode_t|入参|访问权限，Unix文件权限位的 *rwx* 权限控制（ *x* 权限暂不支持，请忽略）。用于控制不同用户对该共享内存的访问权限，若无权限则映射失败。建议值：`S_IRUSR \| S_IWUSR`（即仅创建该共享内存的用户可以访问该共享内存）。|
|flags|uint64_t|入参|创建共享内存的标志信息。flag有效比特位含义请参见[表1 共享内存的flags](#table005)，各有效比特位组合关系参见[表2 共享内存的flags可组合关系](#table006)。|

**表 1 <a id="table005"></a>** 共享内存的flags

|flag|描述|说明|
|--|--|-|
|UBSM_FLAG_CACHE|表示是否支持cache模式。|该模式需要配合ubsmem_shmem_set_ownership接口对共享内存进行读写操作，同时，在BIOS的启动参数中不能配置snoop参数。|
|UBSM_FLAG_NONCACHE|表示是否开启NonCache模式。|该模式需要配合非接力模式，否则不保证数据一致性。|
|UBSM_FLAG_WR_DELAY_COMP|表示在提供共享内存时，开启非接力模式。|-|
|UBSM_FLAG_ONLY_IMPORT_NONCACHE|表示是否开启半NonCache模式，该模式下共享的内存导入方使用NonCache模式，导出方使用Cacheable模式。|该模式下，需要在BIOS的启动参数中配置snoop参数。|
|UBSM_FLAG_MEM_ANONYMOUS|带有该flag的共享内存，在一段时间内（最少5min）没有任何使用方时，UBSE会自动将其回收。|-|
|UBSM_FLAG_MMAP_HUGETLB_PMD|带有该flag的共享内存，映射时会以2MB大页为粒度进行。|-|
|UBSM_FLAG_MULTINODE_CUSTOM_SIZE|按成员指定请求大小，取值为 `0x80UL`。|多节点共享池 V1 使用 `host_sizes[i]`，V2 使用 `providers[i].size`。各项须为 4 MiB 的正整数倍，且总和等于 `size`。未设置时均分总容量，忽略各项大小。|

**表 2 <a id="table006"></a>** 共享内存的flags可组合关系

|flag|UBSM_FLAG_CACHE|UBSM_FLAG_NONCACHE|UBSM_FLAG_WR_DELAY_COMP|UBSM_FLAG_ONLY_IMPORT_NONCACHE|UBSM_FLAG_MEM_ANONYMOUS|UBSM_FLAG_MMAP_HUGETLB_PMD|UBSM_FLAG_MULTINODE_CUSTOM_SIZE|
|--|--|--|--|--|--|--|--|
|**UBSM_FLAG_CACHE**|-|-|-|-|**√**|**√**|**√**|
|**UBSM_FLAG_NONCACHE**|-|-|**√**|-|**√**|**√**|**√**|
|**UBSM_FLAG_WR_DELAY_COMP**|-|**√**|-|**√**|**√**|**√**|**√**|
|**UBSM_FLAG_ONLY_IMPORT_NONCACHE**|-|-|**√**|-|**√**|**√**|**√**|
|**UBSM_FLAG_MEM_ANONYMOUS**|**√**|**√**|**√**|**√**|-|**√**|**√**|
|**UBSM_FLAG_MMAP_HUGETLB_PMD**|**√**|**√**|**√**|**√**|**√**|-|**√**|
|**UBSM_FLAG_MULTINODE_CUSTOM_SIZE**|**√**|**√**|**√**|**√**|**√**|**√**|-|

`UBSM_FLAG_MULTINODE_CUSTOM_SIZE`仅改变多提供节点接口的容量分配方式，不改变其他flags的组合规则。
表中的“√”表示这些标志可出现在同一个合法组合中；使用`UBSM_FLAG_WR_DELAY_COMP`时，仍须同时设置
`UBSM_FLAG_NONCACHE`或`UBSM_FLAG_ONLY_IMPORT_NONCACHE`。多提供节点接口不支持`UBSM_FLAG_WITH_LOCK`。

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_allocate\_with\_provider

**接口功能**

指定节点创建共享内存对象。

**接口格式**

```C++
int ubsmem_shmem_allocate_with_provider(const ubs_mem_provider_t *src_loc, const char *name, size_t size, mode_t mode, uint64_t flags);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|src_loc|const ubs_mem_provider_t *|入参|指定内存创建的节点信息，包括：<ul><li>host_name：节点名称，必填。</li><li>socket_id：指定内存导出的socket id，选填（UINT32_MAX）。</li><li>numa_id：指定内存导出的numa id，选填（UINT32_MAX）。</li><li>port_id：指定内存导出的port id，选填（UINT32_MAX）。</li></ul>|
|name|const char *|入参|共享内存名称。全局唯一标识，最大有效长度为47字节（不包括“\0”），仅允许使用大小写字母、数字、“.”、“:”、“-”和“_”。|
|size|size_t|入参|共享内存size，最小4MB，需为4MB整数倍，单位为字节。<br>该参数的最小值与南向依赖UBSE中的配置项 [obmm.memory.block.size](https://atomgit.com/openeuler/ubs-engine/blob/master/docs/zh/ubse/ubse_configuration_instructions.md) 有关。共享内存以FD的形式进行管理，每个FD管理 `obmm.memory.block.size` 大小的内存。共享内存在导出导入时会以该配置项向上取整对齐。<br>例如：该配置项为128MB，创建共享内存时传入size是4MB，实际上会创建出128MB的共享内存。|
|mode|mode_t|入参|访问权限，Unix文件权限位的 *rwx* 权限控制（ *x* 权限暂不支持，忽略）。|
|flags|uint64_t|入参|创建共享内存的标志信息。flag有效比特位含义请参见[表1 共享内存的flags](#table005)，各有效比特位组合关系参见[表2 共享内存的flags可组合关系](#table006)。|

ubs_mem_provider_t 的结构体如下：

```c
/** Provider selector for ubsmem_shmem_allocate_with_provider(). */
typedef struct {
    /** Required null-terminated provider host name. */
    char host_name[MAX_HOST_NAME_DESC_LENGTH];
    /** Provider socket ID, or UINT32_MAX when unspecified. */
    uint32_t socket_id;
    /** Provider NUMA node ID, or UINT32_MAX when unspecified. */
    uint32_t numa_id;
    /** Provider port ID, or UINT32_MAX when unspecified. */
    uint32_t port_id;
} ubs_mem_provider_t;
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_allocate\_with\_multi\_provider

**接口功能**

原接口（V1）保留原有参数布局。所有提供节点使用同一个 Socket ID，默认不限制映射节点范围，访问仍需满足 Unix 权限。需要为不同成员选择 Socket 或指定映射节点名单时，请使用下节的 V2 接口。

在指定的多个内存提供节点上创建共享内存池。池成员的顺序由`host_names`数组中的节点顺序确定。

>[!NOTE] 说明
>
>- 内存提供节点数量为2～256。实际可用节点数量受网络拓扑、可用资源及UBSE服务能力限制。
>- 内存提供节点的主机名及其解析得到的节点标识均不得重复。
>- 未设置`UBSM_FLAG_MULTINODE_CUSTOM_SIZE`时，请求总大小在各提供节点之间均匀分配，忽略`host_sizes`；设置该标志时，按照`host_sizes`指定的大小分别分配。
>- 各提供节点的请求大小必须大于0，且为4 MiB的整数倍。实际分配大小由UBSE分配粒度决定，映射长度必须等于各成员实际分配大小之和。
>- 下标为0的成员使用池基础名称，其余成员在基础名称后追加四位十六进制后缀。后缀前两位表示`host_count - 1`，后两位表示提供节点下标。例如，四节点共享内存池`pool`的成员名称分别为`pool`、`pool0301`、`pool0302`和`pool0303`。
>- 共享内存池的映射和删除操作应使用对应的多提供节点接口，并传入池基础名称。

同一 ubsmd 内，多节点池 create/delete 与 map/unmap 共用服务端互斥锁，锁覆盖成员发现、创建/删除及失败补偿，避免删除正在创建中的池成员。该锁仅在当前 daemon 内生效，不保证跨 daemon 的分布式事务或整池操作的原子性。

**接口格式**

```C++
int ubsmem_shmem_allocate_with_multi_provider(const char *name, size_t size, mode_t mode, uint64_t flags,
                                             const ubs_mem_providers_t *providers);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|name|const char *|入参|非空且全局唯一的共享内存池基础名称，有效长度为1～43字节，不包括“\0”。字符规则与普通共享内存名称相同，须为成员后缀预留四字节。|
|size|size_t|入参|共享内存池的请求总大小，单位为字节。均分模式下必须能被`host_count`整除，且每个节点的大小为4 MiB的整数倍；自定义模式下必须等于有效`host_sizes`项之和。|
|mode|mode_t|入参|各池成员的Unix读写权限位，用于控制映射访问权限。|
|flags|uint64_t|入参|共享内存创建标志，标志含义及组合规则参见[表1 共享内存的flags](#table005)和[表2 共享内存的flags可组合关系](#table006)。不支持`UBSM_FLAG_WITH_LOCK`；支持设置`UBSM_FLAG_MULTINODE_CUSTOM_SIZE`，以指定各提供节点的分配大小。该自定义标志不适用于普通及单提供节点创建接口。|
|providers|const ubs_mem_providers_t *|入参|非空的提供节点集合，定义及字段含义如下。|

数据结构说明：

```C++
#define MAX_MULTINODE_HOST_NUM 256
#define MAX_HOST_NAME_DESC_LENGTH 64

typedef struct {
    uint32_t socket_id;
    uint32_t host_count;
    char host_names[MAX_MULTINODE_HOST_NUM][MAX_HOST_NAME_DESC_LENGTH];
    size_t host_sizes[MAX_MULTINODE_HOST_NUM];
} ubs_mem_providers_t;
```

|字段名|描述|
|--|--|
|socket_id|所有提供节点共同使用的socket平面标识，必须显式指定。取值为`UINT32_MAX`时返回`UBSM_ERR_PARAM_INVALID`。不支持为各节点分别指定socket平面、NUMA节点或端口；NUMA节点和端口由UBSE选择。|
|host_count|有效提供节点数量，取值范围为`[2, MAX_MULTINODE_HOST_NUM]`。|
|host_names|按创建顺序填写的节点名称数组，仅使用下标`[0, host_count)`。每项必须非空，并在64字节容量内包含结尾NUL。|
|host_sizes|每个节点的请求大小，单位为字节。仅在设置`UBSM_FLAG_MULTINODE_CUSTOM_SIZE`时使用；每项必须大于0且为4 MiB的整数倍，有效项之和必须等于`size`。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_allocate\_with\_multi\_provider\_v2

**接口功能**

按 `providers` 数组顺序创建共享内存池。每个成员对应一个主机和一个 Socket，可从同一台或多台主机选取多个 Socket。

>[!NOTE] 说明
>
>- 每个池支持 2～256 个成员。主机名可以重复，但主机名与 Socket ID 的组合必须唯一。解析后的 slot ID 与 Socket ID 组合也必须唯一。
>- 默认按成员数均分总容量，忽略各成员的 `size`。设置 `UBSM_FLAG_MULTINODE_CUSTOM_SIZE` 后按成员指定容量。
>- 每个成员的请求大小必须为 4 MiB 的正整数倍。UBSE 校验同一节点各 Socket 的合计容量。映射长度必须等于各成员实际分配大小之和。
>- 下标为0的成员使用池基础名称，其余成员在基础名称后追加四位十六进制后缀。后缀前两位表示`provider_count - 1`，后两位表示成员下标。例如，四成员共享内存池`pool`的成员名称分别为`pool`、`pool0301`、`pool0302`和`pool0303`。
>- 共享内存池的映射和删除操作应使用对应的多提供节点接口，并传入池基础名称。

同一 ubsmd 内，多节点池 create/delete 与 map/unmap 共用服务端互斥锁，锁覆盖成员发现、创建/删除及失败补偿，避免删除正在创建中的池成员。该锁仅在当前 daemon 内生效，不保证跨 daemon 的分布式事务或整池操作的原子性。

**接口格式**

```C++
int ubsmem_shmem_allocate_with_multi_provider_v2(const char *name, size_t size, mode_t mode, uint64_t flags,
                                             const ubs_mem_providers_v2_t *providers);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|name|const char *|入参|非空且全局唯一的共享内存池基础名称，有效长度为1～43字节，不包括“\0”。字符规则与普通共享内存名称相同，须为成员后缀预留四字节。|
|size|size_t|入参|共享内存池的请求总大小，单位为字节。均分模式下必须能被`provider_count`整除，且每个成员的大小为4 MiB的整数倍；自定义模式下必须等于有效`providers[i].size`项之和。|
|mode|mode_t|入参|各池成员的Unix读写权限位，用于控制映射访问权限。|
|flags|uint64_t|入参|共享内存创建标志，标志含义及组合规则参见[表1 共享内存的flags](#table005)和[表2 共享内存的flags可组合关系](#table006)。不支持`UBSM_FLAG_WITH_LOCK`；支持设置`UBSM_FLAG_MULTINODE_CUSTOM_SIZE`，以指定各成员的分配大小。该自定义标志不适用于普通及单提供节点创建接口。|
|providers|const ubs_mem_providers_v2_t *|入参|非空的成员集合，定义及字段含义如下。|

数据结构说明：

```C++
#define MAX_MULTINODE_PROVIDER_NUM 256
#define MAX_SHMEM_REGION_NODE_NUM 256
#define MAX_HOST_NAME_DESC_LENGTH 64

typedef struct {
    char host_name[MAX_HOST_NAME_DESC_LENGTH];
    uint32_t socket_id;
    size_t size;
} ubs_mem_shmem_provider_t;

typedef struct {
    uint32_t node_count;
    char host_names[MAX_SHMEM_REGION_NODE_NUM][MAX_HOST_NAME_DESC_LENGTH];
} ubs_mem_shmem_region_t;

typedef struct {
    uint32_t provider_count;
    ubs_mem_shmem_provider_t providers[MAX_MULTINODE_PROVIDER_NUM];
    const ubs_mem_shmem_region_t *region;
} ubs_mem_providers_v2_t;
```

|字段名|描述|
|--|--|
|provider_count|有效成员数量，范围为 `[2, MAX_MULTINODE_PROVIDER_NUM]`。|
|providers[i].host_name|非空主机名，在 64 字节内以 NUL 结尾。|
|providers[i].socket_id|该主机上的 Socket ID，0 为有效值，禁止使用 `UINT32_MAX`。NUMA 节点和端口由 UBSE 选择。|
|providers[i].size|当前成员的请求字节数，仅在自定义容量模式下使用。|
|region|指向允许映射整池的物理主机名单。传 `NULL` 时使用集群全量节点。结构体和名单须在调用返回前保持有效。|
|region->node_count|显式名单中的主机数。SDK 预留 256 项，当前 UBSE 支持 1～16 台。|
|region->host_names[i]|非空、64 字节内以 NUL 结尾的主机名，不带 Socket。主机名和解析后的 Slot ID 均不得重复。|

**映射范围**

请将 `ubs_mem_providers_v2_t` 初始化为零，再填写成员及可选的 `region`。同一主机的多个 Socket 只需在名单中登记一次。所有提供主机都必须在名单内，创建主机可以不在名单内。创建成功后范围固定，顺序映射和交织映射均受此限制，原有 Unix 权限检查仍然生效。

- 提供者列表或映射名单中的主机名若在拓扑中对应多个 Slot ID，创建返回 `UBSM_ERR_PARAM_INVALID`。未使用的同名主机不影响创建。
- 显式空名单、超过 256 项、重复主机或遗漏提供节点时返回 `UBSM_ERR_PARAM_INVALID`。主机不存在时返回 `UBSM_ERR_NOT_FOUND`。
- 有效名单超过当前 UBSE 上限时返回 `UBSM_ERR_NOT_SUPPORTED`。系统不会自动补充节点或退回全量范围。
- 范围外节点在导入时被 UBSE 拒绝。UBSE 返回 1005 时，映射接口返回 `UBSM_ERR_UBSE`，该错误也可能表示其他底层故障。

**调用示例**

从两台主机各选两个 Socket，按数组顺序创建 32 GiB 的共享池。仅允许 nodeA、nodeB 和 nodeC 映射。nodeC 只使用内存，无须提供内存。

```c
const ubs_mem_shmem_region_t region = {
    .node_count = 3,
    .host_names = {"nodeA", "nodeB", "nodeC"},
};
ubs_mem_providers_v2_t providers = {
    .provider_count = 4,
    .providers = {
        {"nodeA", 0, 4ULL << 30},
        {"nodeA", 1, 8ULL << 30},
        {"nodeB", 0, 8ULL << 30},
        {"nodeB", 1, 12ULL << 30},
    },
    .region = &region,
};
int ret = ubsmem_shmem_allocate_with_multi_provider_v2(
    "pool", 32ULL << 30, 0660, UBSM_FLAG_MULTINODE_CUSTOM_SIZE, &providers);
```

**升级说明**

使用原版 V1 接口的应用可继续使用原有二进制。使用 V2 时，请改用 `ubs_mem_providers_v2_t` 和 `ubsmem_shmem_allocate_with_multi_provider_v2` 并重新编译。两个入口共用新版创建请求，SDK 和 ubsmd 须配套升级。两种方式创建的池均使用现有的导入、映射、释放和删除接口。

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_deallocate

**接口功能**

删除共享内存对象。

**接口格式**

```C++
int ubsmem_shmem_deallocate(const char *name);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|name|const char *|入参|共享内存名称。全局唯一标识，最大有效长度为47字节（不包括“\0”）。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_deallocate\_with\_multi\_provider

**接口功能**

删除多节点共享内存池的全部成员。

>[!NOTE] 说明
>
>- 调用方必须具有各池成员的删除权限。任一成员仍处于使用状态时，删除操作失败；各使用进程应先解除相关映射。
>- 支持对成员缺失的共享内存池执行清理。检测到成员缺失时，服务端记录告警并继续删除剩余成员；成员布局冲突等其他错误将导致删除失败。
>- 删除操作不具备原子性。操作失败时，部分成员可能已被删除；调用方应结合日志确认剩余成员状态，并重试清理操作。
>- `ubsmem_shmem_deallocate()`不支持删除多节点共享内存池的任一成员，包括使用池基础名称的成员。

**接口格式**

```C++
int ubsmem_shmem_deallocate_with_multi_provider(const char *name);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|name|const char *|入参|创建共享内存池时指定的基础名称，有效长度为1～43字节，不包括“\0”。不支持传入自动生成的成员名称。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_map

**接口功能**

映射共享内存对象到本进程地址空间。

>[!NOTE] 说明
>
>- 同一节点可以映射的共享内存的个数上限为18432，该值为硬件限制下的理论上限，实际还会受限于物理拓扑、物理资源及分配策略。
>- 应用进程在每次映射操作中会占用一定数量的FD（File Descriptor，文件描述符），系统默认的FD上限为1024，因此在频繁映射场景下，存在触及FD限制而导致系统映射失败的风险，需要按需修改系统配置。

**接口格式**

```C++
int ubsmem_shmem_map(void *addr, size_t length, int prot, int flags, const char *name, off_t offset, void **local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|addr|void *|入参|指定期望的地址。|
|length|size_t|入参|映射长度。当前仅支持整个共享内存映射，此值必须为共享内存size。|
|prot|int|入参|映射内存权限。当前支持的组合值包含：<ul><li>PROT_NONE</li><li>PROT_READ</li><li>PROT_READ\|PROT_WRITE</li></ul>|
|flags|int|入参|引用系统mmap的取值，可选如下参数：<ul><li>MAP_SHARED</li><li>MAP_FIXED</li><li>MAP_FIXED_NOREPLACE</li></ul>|
|name|const char *|入参|通过 ubsmem_shmem_allocate 创建的共享内存的名称。|
|offset|off_t|入参|映射的起始偏移。当前仅支持整个共享内存映射，此值必须为0。|
|local_ptr|void **|出参|映射成功时得到的本地地址。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_reserve\_gva

**接口功能**

在当前进程中，从调用方指定的地址起预留一段不可访问的虚拟地址空间。未指定地址时使用`0x200000000000`。
参与统一编址的进程分别调用本接口，使用相同的起始地址和偏移映射共享内存。该接口无需初始化SDK。

调用方可使用`MAP_FIXED`将共享内存映射到本进程已预留的范围内。共享内存映射通过`ubsmem_shmem_unmap`释放，
未使用的预留范围通过`munmap`释放。映射失败回滚或解除映射可能释放对应的地址范围，后续复用时需重新确认地址可用。

**接口格式**

```C++
int ubsmem_shmem_reserve_gva(void *addr, size_t length, void **local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|addr|void *|入参|预留起始地址，必须同时满足 4 KiB 和系统页大小对齐要求。传入NULL时使用`0x200000000000`。|
|length|size_t|入参|单次预留长度，单位为字节，须为系统页大小的正整数倍，最大为 128 TiB（2^47 字节）。|
|local_ptr|void **|出参|接收预留起始地址。仅在成功时写入。|

**返回值**

|返回值|含义|
|--|--|
|0|预留成功。|
|6010|起始地址未对齐、长度不符合要求、地址区间溢出或输出指针为空。|
|6021|预留范围与当前进程的已有映射重叠。|
|非0|其他预留失败原因见[错误码](#错误码)。|

#### ubsmem\_shmem\_map\_with\_multi\_provider

**接口功能**

将多节点共享内存池连续映射到本进程地址空间，各成员内存按照创建时的`providers`顺序依次排列。

>[!NOTE] 说明
>
>- 仅支持共享内存池的完整映射，不支持非零偏移或部分映射。映射前校验池成员的完整性及布局一致性；成员缺失或布局不一致时，映射失败。
>- 映射访问权限受创建时指定的`mode`约束，`prot`指定的权限不得超出调用方的访问权限。
>- `flags`使用系统mmap定义的`MAP_*`标志，必须包含`MAP_SHARED`，不支持`MAP_PRIVATE`及`UBSM_FLAG_*`创建标志。
>- 映射成功后，应调用`ubsmem_shmem_unmap()`解除完整映射。`ubsmem_shmem_map()`不支持映射多节点共享内存池的任一成员。
>- 调用`ubsmem_shmem_set_ownership()`调整本地访问权限时，应传入池基础名称。创建属性包含`UBSM_FLAG_NONCACHE`或`UBSM_FLAG_ONLY_IMPORT_NONCACHE`时，该接口返回`UBSM_ERR_PARAM_INVALID`。

**接口格式**

```C++
int ubsmem_shmem_map_with_multi_provider(void *addr, size_t length, int prot, int flags, const char *name,
                                        off_t offset, void **local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|addr|void *|入参|期望的映射地址；为NULL时由系统选择。非空地址须按系统页大小对齐，固定地址标志的含义遵循系统mmap约定。|
|length|size_t|入参|共享内存池的实际总大小，单位为字节，必须等于所有成员实际创建大小之和。UBSE向上取整分配时，该值可能大于创建时请求的`size`。|
|prot|int|入参|映射访问权限，支持`PROT_NONE`、`PROT_READ`、`PROT_WRITE`及`PROT_READ \| PROT_WRITE`。|
|flags|int|入参|系统mmap映射标志，必须包含`MAP_SHARED`；可按需组合`MAP_FIXED`或`MAP_FIXED_NOREPLACE`。|
|name|const char *|入参|创建共享内存池时指定的基础名称，有效长度为1～43字节，不包括“\0”。|
|offset|off_t|入参|映射起始偏移，仅允许为0。|
|local_ptr|void **|出参|用于接收映射起始地址的输出参数，不得为NULL。仅在映射成功时写入有效地址。|

成员大小依次为`S0`、`S1`和`S2`时，连续映射的布局为：

```text
[host0: S0][host1: S1][host2: S2]
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_map\_interleaved

**接口功能**

将多节点共享内存池按照固定块大小交织映射到本进程地址空间。

>[!NOTE] 说明
>
>- 仅支持完整池映射，成员完整性、访问权限和映射标志的要求与多提供节点连续映射相同。
>- 每轮按照创建时的`providers`顺序，依次映射各成员的一个交织块。各成员大小不一致时，已完成全部内存映射的成员不再参与后续轮次。
>- `interleave_size`须大于0、按系统页大小对齐，并能整除每个节点的实际创建大小。启用`UBSM_FLAG_MMAP_HUGETLB_PMD`时还须满足2 MiB大页对齐要求。单个交织块支持跨越同一提供节点的多个底层内存块（memId）。
>- 当前实现通过分段mmap建立交织布局。较小的交织粒度会增加映射次数及进程的虚拟内存区域（VMA）数量；当VMA数量达到`vm.max_map_count`限制时，即使物理内存充足，映射仍可能返回`ENOMEM`（`Cannot allocate memory`）。
>- 部署前应根据映射总大小和交织粒度评估VMA数量，并为进程已有映射及其他映射操作预留余量。映射次数过多时，应适当增大交织粒度，或由管理员调整`vm.max_map_count`。调高该参数仅放宽VMA数量限制，不减少映射操作和内核元数据开销，也不保证映射成功。
>- 应调用`ubsmem_shmem_unmap()`解除完整映射。在创建属性允许的情况下，`ubsmem_shmem_set_ownership()`支持调整完整映射或局部地址区间的本地访问权限。

不考虑跨memId边界的额外拆分时，交织段数为`length / interleave_size`。不同提供节点的相邻映射通常不能合并为同一VMA，应按分段数量估算所需容量；实际VMA数量取决于底层映射行为。例如，4 GiB内存采用4 KiB交织粒度时，交织段数为1,048,576。可在目标主机上查看配置，并按实际需求临时调整：

```bash
# 查看每个进程允许的最大VMA数量。
cat /proc/sys/vm/max_map_count

# 示例：为上述单次映射及进程其他映射预留余量，具体取值应根据实际负载确定。
sudo sysctl -w vm.max_map_count=2097152
```

上述调整在系统重启后不保留。需要持久配置时，应按照部署环境的系统管理规范配置`sysctl`参数。

多节点池映射失败时，客户端执行一次设备描述符关闭、地址解除映射和服务端引用释放操作，并记录清理失败日志，不保留回滚重试队列。attach 成功后，客户端临时登记正在建立映射的成员名称；正式映射元数据保存成功或失败回滚结束后移除临时记录。IPC 重连后的资源核对同时上报临时记录和正式映射元数据中的成员名称，由服务端清理未使用的记录。

**接口格式**

```C++
int ubsmem_shmem_map_interleaved(void *addr, size_t length, int prot, int flags, const char *name,
                                size_t interleave_size, void **local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|addr|void *|入参|期望的映射地址；为NULL时由系统选择。非空地址须按系统页大小对齐。|
|length|size_t|入参|共享内存池的实际总大小，单位为字节，必须等于各成员实际创建大小之和，不支持部分映射。|
|prot|int|入参|映射访问权限，支持`PROT_NONE`、`PROT_READ`、`PROT_WRITE`及`PROT_READ \| PROT_WRITE`。|
|flags|int|入参|系统mmap映射标志，必须包含`MAP_SHARED`，不支持`MAP_PRIVATE`；可按需组合固定地址标志。|
|name|const char *|入参|创建共享内存池时指定的基础名称，有效长度为1～43字节，不包括“\0”。|
|interleave_size|size_t|入参|交织块大小，单位为字节。均分模式下须满足`(length / provider_count) % interleave_size == 0`；不等长模式下须分别整除每个成员的实际创建大小。|
|local_ptr|void **|出参|用于接收映射起始地址的输出参数，不得为NULL。仅在映射成功时写入有效地址。|

例如，三个提供节点的实际分配大小分别为`2C`、`C`和`3C`，交织块大小为`C`。各节点的交织块从0开始编号，按虚拟地址递增顺序排列如下：

```text
[host0: 块0][host1: 块0][host2: 块0][host0: 块1][host2: 块1][host2: 块2]
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_unmap

**接口功能**

解除映射共享内存对象，支持普通共享内存、多提供节点连续映射和交织映射。

>[!NOTE] 说明
>
>- 解除失败时，用户可以根据[错误码](#错误码)进行重试。
>- 解除失败后，该虚拟地址将禁止访问。

**接口格式**

```C++
int ubsmem_shmem_unmap(void *local_ptr, size_t length);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|local_ptr|void *|入参|普通映射、多提供节点连续映射或交织映射返回的起始地址，必须与对应映射接口返回值严格一致，不能增加偏移量。|
|length|size_t|入参|对应映射的完整长度。多节点池使用整个池的映射长度，不支持按成员或交织块分别unmap。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_lookup\_cluster\_statistic

**接口功能**

查询集群节点内存信息。

**接口格式**

```C++
int ubsmem_lookup_cluster_statistic(ubsmem_cluster_info_t* info);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|info|ubsmem_cluster_info_t*|出参|集群的节点内存信息。相关结构体和常量定义如下。|

结构体和常量定义：

```C++
#define MAX_HOST_NUM 16
#define MAX_NUMA_NUM 32
#define MAX_NUMA_RESV_LEN 16
#define MAX_HOST_NAME_DESC_LENGTH 64

typedef struct {
  uint32_t slot_id;    // 节点唯一标识，采用slot id，与UBS Engine一致
  uint32_t socket_id;
  uint32_t numa_id;
  uint32_t mem_lend_ratio;  // 池化内存借出比例上限
  uint64_t mem_total;       // 节点内存总量，单位字节
  uint64_t mem_free;        // 内存空闲量，单位字节
  uint64_t mem_borrow;      // 借用的内存量，单位字节
  uint64_t mem_lend;        // 借出的内存量，单位字节
  uint8_t resv[MAX_NUMA_RESV_LEN];
} ubsmem_numa_mem_t;

typedef struct {
  char host_name[MAX_HOST_NAME_DESC_LENGTH];
  int numa_num;
  ubsmem_numa_mem_t numa[MAX_NUMA_NUM];
} ubsmem_host_info_t;

typedef struct {
  int host_num;   // Number of available nodes in the cluster
  ubsmem_host_info_t host[MAX_HOST_NUM];
} ubsmem_cluster_info_t;
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_faults\_register

**接口功能**

订阅共享内存故障事件，当共享内存发生故障时，会调用注册的事件通知函数。

>[!NOTE] 说明
>用户在调用该接口前，需加入ubse属组，并具备ubse的mem.shm类接口权限，具体配置请参见[UBSE 配置说明](https://atomgit.com/openeuler/ubs-engine/blob/master/docs/zh/ubse/ubse_configuration_instructions.md)文档。

**接口格式**

```C++
int ubsmem_shmem_faults_register(shmem_faults_func registerFunc);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|registerFunc|shmem_faults_func|入参|共享内存故障事件响应处理函数，类型定义及故障类型枚举定义如下：|

相关类型定义：

```C++
typedef int32_t (*shmem_faults_func)(const char *shm_name, ubsmem_fault_type_t fault_type);
```

ubsmem_fault_type_t枚举定义：

```C++
typedef enum {
    UBMEM_ATOMIC_DATA_ERR = 0,
    UBMEM_READ_DATA_ERR,
    UBMEM_FLOW_POISON,
    UBMEM_FLOW_READ_AUTH_POISON,
    UBMEM_FLOW_READ_AUTH_RESPERR,
    UBMEM_TIMEOUT_POISON,
    UBMEM_TIMEOUT_RESPERR,
    UBMEM_READ_DATA_POISON,
    UBMEM_READ_DATA_RESPERR,
    UBMEM_MAR_NOPORT_VLD_INT_ERR,
    UBMEM_MAR_FLUX_INT_ERR,
    UBMEM_MAR_WITHOUT_CXT_ERR,
    UBMEM_RSP_BKPRE_OVER_TIMEOUT_ERR,
    UBMEM_MAR_NEAR_AUTH_FAIL_ERR,
    UBMEM_MAR_FAR_AUTH_FAIL_ERR,
    UBMEM_MAR_TIMEOUT_ERR,
    UBMEM_MAR_ILLEGAL_ACCESS_ERR,
    UBMEM_REMOTE_READ_DATA_ERR_OR_WRITE_RESPONSE_ERR,
    UBMEM_HEALTHY = 1000,
} ubsmem_fault_type_t;
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_local\_nid\_query

**接口功能**

查询该节点在超节点域中的节点ID。

>[!NOTE] 说明
>用户在调用该接口前，需加入ubse属组，并具备ubse的topo类接口权限，具体配置请参见[UBSE 配置说明](https://atomgit.com/openeuler/ubs-engine/blob/master/docs/zh/ubse/ubse_configuration_instructions.md)文档。

**接口格式**

```C++
int ubsmem_local_nid_query(uint32_t* nid);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|nid|uint32_t*|出参|该节点在超节点域中的节点ID。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_ipc\_suspend

**接口功能**

暂停当前进程与ubsmd之间的IPC连接。服务端确认暂停请求后，SDK停止IPC客户端。

>[!NOTE] 说明
>
>- 调用前必须完成`ubsmem_initialize()`初始化。本接口作用于当前进程的IPC连接，不针对单个共享内存对象。
>- 暂停成功后，已有内存映射保持有效，可继续通过已有地址访问内存。服务端不会因本次IPC连接断开而执行对应进程的内存泄漏清理。
>- 暂停期间，依赖IPC通信的接口不可用，返回`UBSM_ERR_IPC_SUSPENDED`。应调用`ubsmem_shmem_ipc_resume()`并确认恢复成功后，再执行此类操作。
>- 当前进程已处于暂停状态时，重复调用返回成功。暂停或恢复等状态切换尚未完成时，调用可能返回`UBSM_ERR_BUSY`。
>- 调用方应协调各线程的接口调用顺序，避免暂停、恢复与资源管理操作并发执行。接口返回失败时，应结合返回值和日志确认状态，不应假定IPC连接仍处于正常运行状态。

**接口格式**

```C++
int ubsmem_shmem_ipc_suspend(void);
```

**参数说明**

无

**返回值**

|返回值|描述|
|--|--|
|0|操作成功，当前进程的IPC连接已暂停。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_ipc\_resume

**接口功能**

恢复当前进程与ubsmd之间的IPC连接，并通知服务端解除该进程的暂停状态。

>[!NOTE] 说明
>
>- 调用前必须完成`ubsmem_initialize()`初始化。通常在`ubsmem_shmem_ipc_suspend()`之后调用本接口。
>- 恢复过程根据当前状态启动IPC客户端、重新建立服务端连接并发送恢复请求。仅在返回成功后，方可继续调用依赖IPC通信的接口。
>- 当前进程的IPC连接已处于正常运行状态时，重复调用返回成功。其他状态切换尚未完成时，调用可能返回`UBSM_ERR_BUSY`。
>- 恢复失败不表示已有内存映射失效，但不能据此认定IPC通信已恢复。调用方应结合返回值和日志处理故障，并重试恢复操作。
>- 本接口不重新创建共享内存对象，也不替代映射或解除映射操作。

**接口格式**

```C++
int ubsmem_shmem_ipc_resume(void);
```

**参数说明**

无

**返回值**

|返回值|描述|
|--|--|
|0|操作成功，当前进程的IPC连接处于正常运行状态。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_set\_ownership

**接口功能**

修改共享内存在本地的权限信息，同时刷新cache。

>[!NOTE] 说明
>
>- 只有已经映射到本地的共享内存才可以调用此接口。
>- 创建属性包含`UBSM_FLAG_NONCACHE`或`UBSM_FLAG_ONLY_IMPORT_NONCACHE`时，接口返回`UBSM_ERR_PARAM_INVALID`，不执行底层权限切换。该约束适用于普通映射、连续跨节点映射和交织映射的完整或局部区间；即使局部区间对应本地CC成员，也不例外。

**接口格式**

```C++
int ubsmem_shmem_set_ownership(const char *name, void *start, size_t length, int prot);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|name|const char *|入参|通过 ubsmem_shmem_allocate 创建的共享内存的名称。|
|start|void *|入参|由 ubsmem_shmem_map、ubsmem_shmem_map_with_multi_provider 或 ubsmem_shmem_map_interleaved 得到的地址。支持刷新某一段地址的共享内存。|
|length|size_t|入参|要修改权限/刷新cache的地址范围长度。最小值为内核页的大小，且内存地址需与mmap分配的起始地址保持内核页的大小对齐。|
|prot|int|入参|内存权限。当前支持的组合值包含：<ul><li>PROT_NONE</li><li>PROT_READ</li><li>PROT_READ\|PROT_WRITE</li></ul>|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_lookup

**接口功能**

根据名称查询指定共享内存的信息。

**接口格式**

```C++
int ubsmem_shmem_lookup(const char *name, ubsmem_shmem_info_t *shm_info);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|name|const char*|入参|查询的共享内存名称。最大有效长度为47字节（不包括“\0”），仅允许使用大小写字母、数字、“-”和“_”。|
|shm_info|ubsmem_shmem_info_t *|出参|对应共享的信息。相关结构体和常量定义如下：<pre class="screen">#define MAX_SHM_NAME_LENGTH 48<br>#define MAX_MEMID_NUM 2048<br><br>typedef struct {<br>    char name[MAX_SHM_NAME_LENGTH + 1];<br>    size_t size;<br>    uint32_t mem_num;<br>    uint64_t mem_unit_size;<br>    uint64_t mem_id_list[MAX_MEMID_NUM];<br>} ubsmem_shmem_info_t;</pre>|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_shmem\_list\_lookup

**接口功能**

查询指定前缀的共享内存信息。

**接口格式**

```C++
int ubsmem_shmem_list_lookup(const char *prefix, ubsmem_shmem_desc_t shm_list[], uint32_t *shm_cnt);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|prefix|const char *|入参|查询的共享内存前缀名，最大有效长度为47字节，不包括结尾NUL。|
|shm_list|ubsmem_shmem_desc_t []|出参|查到的共享信息，调用方需提前准备一个ubsmem_shmem_desc_t类型的数组。相关结构体和常量定义如下：<pre class="screen">#define MAX_SHM_NAME_LENGTH 48<br><br>typedef struct {<br>char name[MAX_SHM_NAME_LENGTH + 1];<br>size_t size;<br>} ubsmem_shmem_desc_t;</pre>|
|shm_cnt|uint32_t *|出/入参|<ul><li>作为入参，表示shm_list数组的大小。</li><li>作为出参，表示查到的共享内存个数。</li></ul>|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

### 内存借用

#### ubsmem\_lease\_malloc

**接口功能**

申请内存。

>[!NOTE] 说明
>同一节点可以借用内存的个数上限为16384。该值为硬件限制下的理论上限，实际还会受限于物理拓扑、物理资源及分配策略。

**接口格式**

```C++
int ubsmem_lease_malloc(const char *region_name, size_t size, ubsmem_distance_t mem_distance, uint64_t flags, void **local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|region_name|const char *|入参|共享域名称（默认域为“default”，包含与当前节点全互联的节点）。节点内唯一标识，最大有效长度为47字节（不包括“\0”），仅允许使用大小写字母、数字、“-”和“_”。|
|size|size_t|入参|申请的内存size。最小4MB，需为4MB整数倍，单位为字节。<br>该参数的最小值与南向依赖UBSE中的配置项 [obmm.memory.block.size](https://atomgit.com/openeuler/ubs-engine/blob/master/docs/zh/ubse/ubse_configuration_instructions.md) 有关。共享内存以FD的形式进行管理，每个FD管理 `obmm.memory.block.size` 大小的内存。共享内存在导出导入时会以该配置项向上取整对齐。<br>例如：该配置项为128MB，创建共享内存时传入size是4MB，实际上会创建出128MB的共享内存。|
|mem_distance|ubsmem_distance_t|入参|节点连接模式，当前仅支持直连借用，即 `DISTANCE_DIRECT_NODE` 取值为0。|
|flags|uint64_t|入参|借用的标志信息。如果为0，默认进行FD借用。当前支持以下flags：<ul><li>UBSM_FLAG_MMAP_HUGETLB_PMD：表示以2MB大页粒度进行映射。</li><li>UBSM_FLAG_MALLOC_WITH_NUMA：表示借用以远端NUMA呈现。与UBSM_FLAG_MMAP_HUGETLB_PMD不可同时指定，设置该flag借用最小值为128MB。</li></ul>|
|local_ptr|void **|出参|申请后得到的本地地址。|

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem\_lease\_malloc\_with\_location

**接口功能**

申请指定节点的内存。

**接口格式**

```C++
int ubsmem_lease_malloc_with_location(const ubs_mem_location_t *src_loc, size_t size, uint64_t flags, void **local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|src_loc|const ubs_mem_location_t *|入参|指定借出内存节点的信息，包括slot_id、socket_id、numa_id和port_id。|
|size|size_t|入参|申请的内存size。最小4MB，需为4MB整数倍，单位为字节。<br>该参数的最小值与南向依赖UBSE中的配置项 [obmm.memory.block.size](https://atomgit.com/openeuler/ubs-engine/blob/master/docs/zh/ubse/ubse_configuration_instructions.md) 有关。共享内存以FD的形式进行管理，每个FD管理 `obmm.memory.block.size` 大小的内存。共享内存在导出导入时会以该配置项向上取整对齐。<br>例如：该配置项为128MB，创建共享内存时传入size是4MB，实际上会创建出128MB的共享内存。|
|flags|uint64_t|入参|借用的标志信息。如果为0，默认进行FD借用。当前支持以下flags：<ul><li>UBSM_FLAG_MMAP_HUGETLB_PMD：表示以2MB大页粒度进行映射。</li><li>UBSM_FLAG_MALLOC_WITH_NUMA：表示借用以远端NUMA呈现。与UBSM_FLAG_MMAP_HUGETLB_PMD不可同时指定，设置该flag借用最小值为128MB。</li></ul>|
|local_ptr|void **|出参|申请后得到的本地地址。|

ubs_mem_location_t 的结构体如下：

```c
/** Exact provider topology for ubsmem_lease_malloc_with_location(). */
typedef struct {
    /** Unique provider node slot ID. */
    uint32_t slot_id;
    /** Provider socket ID. */
    uint32_t socket_id;
    /** Provider NUMA node ID. */
    uint32_t numa_id;
    /** Provider port ID selecting the borrowing link. */
    uint32_t port_id;
} ubs_mem_location_t;
```

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

#### ubsmem_lease_malloc_with_multi_provider

申请一段连续的私有内存，按数组顺序映射 2～16 个远端提供位置。每个位置由 `slot_id`、`socket_id`、`numa_id` 确定，`port_id` 选择链路。同一节点可指定不同 Socket 或 NUMA。重复位置、包含本节点、任一成员申请或映射失败时，整单失败。

```c
int ubsmem_lease_malloc_with_multi_provider(const ubs_mem_lease_providers_t *providers,
                                             size_t size, uint64_t flags, void **local_ptr);
```

| 参数 | 说明 |
| --- | --- |
| `providers` | `provider_count` 为位置数。每项的 `location` 沿用单位置借用参数 |
| `size` | 整池字节数，每个位置的份额必须为正且按 4 MiB 对齐 |
| `flags` | 传 0 时按位置均分且要求能整除。传 `UBSM_FLAG_MULTINODE_CUSTOM_SIZE` 时各项 `size` 之和必须等于总容量。仅支持普通 FD 模式 |
| `local_ptr` | 成功返回 `UBSM_OK` 后取得整池基址。失败时不返回部分映射 |

以下示例假设 SDK 已初始化，指定位置均为可借用的远端位置。

```c
ubs_mem_lease_providers_t providers = {
    .provider_count = 2,
    .providers = {
        {.location = {1, 0, 0, 0}, .size = 4ULL << 30},
        {.location = {2, 0, 0, 0}, .size = 8ULL << 30},
    }
};
void *base = NULL;
int ret = ubsmem_lease_malloc_with_multi_provider(&providers, 12ULL << 30,
                                                 UBSM_FLAG_MULTINODE_CUSTOM_SIZE, &base);
if (ret == UBSM_OK) {
    /* 使用完毕并停止所有访问后整体释放。 */
    ret = ubsmem_lease_free(base);
}
```

需要配套升级 SDK 和 ubsmd。部分归还失败时保留原基址用于重试，应用不得继续访问该地址。

#### ubsmem\_lease\_free

**接口功能**

释放普通、指定位置或多位置借用接口申请的整段内存。

**接口格式**

```C++
int ubsmem_lease_free(void *local_ptr);
```

**参数说明**

|参数名|数据类型|参数类型|描述|
|--|--|--|--|
|local_ptr|void *|入参|借用接口返回的完整映射基址。|

>[!NOTE] 说明
>
>- 若传入的参数不是通过 ubsmem\_lease\_malloc 或 ubsmem\_lease\_malloc\_with\_location 申请的内存（即为无效内存地址），系统将检测并打印告警日志，避免引发系统异常。
>- 若传入的参数是通过 ubsmem\_lease\_malloc 或 ubsmem\_lease\_malloc\_with\_location 申请的内存，无论内存是否成功释放，该虚拟地址都将无法访问。
>- 释放该段内存时，UBSM不会主动清除其中的数据，需用户自行处理以确保安全性。
>- 若传入NULL，则忽略，并返回相应错误码。

**返回值**

|返回值|描述|
|--|--|
|0|操作成功。|
|非0|操作失败。具体错误码根据返回值不同参考[错误码](#错误码)。|

## 使用示例

典型代码示例如下所示：

### 初始化

```C++
#include <iostream>
#include "ubs_mem_def.h"
#include "ubs_mem.h"


int ubs_mem_initialize_demo()
{
    /* Initialize ubs-mem library. */
    ubsmem_options_t ubsm_shmem_opts;
    int ret = ubsmem_init_attributes(&ubsm_shmem_opts);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to initialize attributes. ret: " << ret << std::endl;
        return -1;
    }
    ret = ubsmem_initialize(&ubsm_shmem_opts);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to initialize ubs-mem. ret: " << ret << std::endl;
        return -1;
    }
    /* Initialize ubs-mem library succeeded. */


    /* Do your work here... */


    /* finalize ubs-mem library. */
    ret = ubsmem_finalize();
    if (ret != UBSM_OK) {
        std::cerr << "Failed to finalize ubs-mem. ret: " << ret << std::endl;
        return -1;
    }
    return 0;
}
```

### 内存借用

大数据和数据库场景使用本接口借入远端内存，对远端内存进行读写。

```C++
#include <iostream>
#include "ubs_mem_def.h"
#include "ubs_mem.h"

int ubs_mem_lease_demo()
{
    /* Initialize ubs-mem library... */

    /* Allocate 4M memory from other host in the default region. */
    std::string region_name = "default";
    size_t size = 0x400000UL;
    ubsmem_distance_t mem_distance = DISTANCE_DIRECT_NODE;
    uint64_t flags = 0;
    void *addr = nullptr;
    auto ret = ubsmem_lease_malloc(region_name.c_str(), size, mem_distance, flags, &addr);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to allocate remote memory. ret: " << ret << std::endl;
        return -1;
    }
    /* Allocate memory succeeded. */

    /* Do your work here... */

    /* Free memory. */
    ret = ubsmem_lease_free(addr);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to free remote memory. ret: " << ret << std::endl;
        return -1;
    }
    return 0;
}
```

### 创建共享内存

大数据和数据库场景使用共享内存一写多读的功能，在多个节点共享数据。

```C++
#include <iostream>
#include "ubs_mem_def.h"
#include "ubs_mem.h"
#include <cstring>

int ubs_mem_create_share_memory_demo()
{
    /* Initialize ubs-mem library... */

    /* Construct region attributes. */
    ubsmem_region_attributes_t attr{};
    attr.host_num = 2;
    (void)strncpy(attr.hosts[0].host_name, "host01", MAX_HOST_NAME_DESC_LENGTH);
    attr.hosts[0].affinity = true;
    (void)strncpy(attr.hosts[1].host_name, "host02", MAX_HOST_NAME_DESC_LENGTH);
    attr.hosts[1].affinity = true;

    /* Create a region. */
    std::string region_name = "region";
    auto ret = ubsmem_create_region(region_name.c_str(), 0, &attr);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to create region. ret: " << ret << std::endl;
        return -1;
    }

    /* Create a 4M shared memory. */
    std::string shared_name = "shared_mem";
    size_t size = 0x400000UL;
    uint64_t flags = UBSM_FLAG_ONLY_IMPORT_NONCACHE | UBSM_FLAG_WR_DELAY_COMP;
    ret = ubsmem_shmem_allocate(region_name.c_str(), shared_name.c_str(), size, 0600, flags);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to create shared memory. ret: " << ret << std::endl;
        return -1;
    }
    /* Create the shared memory succeeded. */

    /* Do your work here... */

    /* Delete the shared memory. */
    ret = ubsmem_shmem_deallocate(shared_name.c_str());
    if (ret != UBSM_OK) {
        std::cerr << "Failed to deallocate shared memory. ret: " << ret << std::endl;
        return -1;
    }
    return 0;
}
```

### 映射共享内存

```C++
#include <iostream>
#include "ubs_mem_def.h"
#include "ubs_mem.h"
#include <sys/mman.h>

int ubs_mem_share_memory_map_demo()
{
    /* Create shared memory... */

    /* Map a shared memory. */
    std::string shared_name = "shared_mem";
    size_t length = 0x400000UL;
    void *address = nullptr;
    auto ret = ubsmem_shmem_map(nullptr, length, PROT_WRITE | PROT_READ, MAP_SHARED, shared_name.c_str(), 0, &address);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to map shared memory. ret: " << ret << std::endl;
        return -1;
    }
    /* Map the shared memory succeeded. */

    /* Do your work here... */

    /* Flush and invalidate the data cache after accessing shared memory to ensure coherency. */
    /* Note: Cache flush/invalidate is invalid for non-cacheable shared memory — skip this step. */
    ret = ubsmem_shmem_set_ownership(shared_name.c_str(), address, length, PROT_NONE);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to set shared memory. ret: " << ret << std::endl;
        return -1;
    }

    /* Unmap the shared memory. */
    ret = ubsmem_shmem_unmap(address, length);
    if (ret != UBSM_OK) {
        std::cerr << "Failed to unmap shared memory. ret: " << ret << std::endl;
        return -1;
    }
    return 0;
}
```

## 错误码

|错误码|标识符|含义|
|--|--|--|
|0|UBSM_OK|成功。|
|6010|UBSM_ERR_PARAM_INVALID|传入参数无效。|
|6011|UBSM_ERR_NOPERM|没有对应权限。|
|6012|UBSM_ERR_MEMORY|内存操作失败，如拷贝等。|
|6013|UBSM_ERR_UNIMPL|功能未实现。|
|6014|UBSM_CHECK_RESOURCE_ERROR|资源检查失败。|
|6015|UBSM_ERR_MEMLIB|MEM LIB失败。|
|6016|UBSM_ERR_NO_NEEDED|默认共享域，无需创建。|
|6017|UBSM_ERR_BUSY|资源忙碌。|
|6018|UBSM_ERR_IPC_SUSPENDED|当前进程的IPC连接已暂停，调用依赖IPC通信的接口前须先恢复连接。|
|6020|UBSM_ERR_NOT_FOUND|资源不存在。|
|6021|UBSM_ERR_ALREADY_EXIST|资源已存在。|
|6022|UBSM_ERR_MALLOC_FAIL|申请内存失败。|
|6023|UBSM_ERR_RECORD|资源记录失败。|
|6024|UBSM_ERR_IN_USING|共享正在被使用，不能删除。|
|6025|UBSM_ERR_NOT_SUPPORTED|操作不支持。|
|6026|UBSM_ERR_SHM_POOL_INCOMPLETE|多节点共享内存池缺少必要成员，无法完整映射。|
|6027|UBSM_ERR_SHM_POOL_LAYOUT_CONFLICT|多节点共享内存池的成员布局或映射元数据不一致，例如成员大小、数量、flags或memId数量冲突。|
|6040|UBSM_ERR_NET|网络错误。|
|6050|UBSM_ERR_UBSE|UBSE接口报错。|
|6051|UBSM_ERR_OBMM|OBMM接口报错。|
|6060|UBSM_ERR_LOCK_NOT_SUPPORTED|锁操作不支持。|
|6061|UBSM_ERR_LOCK_ALREADY_LOCKED|锁已被锁定。|
|6062|UBSM_ERR_DLOCK|dlock内部错误。|
|6099|UBSM_ERR_BUFF|未知错误。|

> [!NOTE] 说明
>
> - 多节点池普通映射接口`ubsmem_shmem_map_with_multi_provider()`和交织映射接口`ubsmem_shmem_map_interleaved()`均可返回6026或6027。
> - 映射元数据校验失败时，`ubsmem_shmem_set_ownership()`也可返回6027。
> - 收到这些错误后，应结合ubsmd和SDK日志检查池成员是否缺失、成员大小及布局是否一致，不应盲目删除仍在使用的池。
> - 删除接口允许成员缺失，因此“池不完整”并不意味着无法清理残留成员。
> - 这两个公开错误码从1.1.1版本开始提供，分别对应内部`MXM_ERR_SHM_POOL_INCOMPLETE`和
`MXM_ERR_SHM_POOL_LAYOUT_CONFLICT`；此前均归类为`UBSM_ERR_BUFF`（6099）。已有公开错误码数值保持不变。
