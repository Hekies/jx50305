/***************************************************************************
 *
 * Copyright 2023-2024
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_user_guide.md*/
/*brief: 手机APP与耳机通信开发指南*/

1. 概述与设计哲学
本指南旨在详细阐述所提供代码中手机APP与耳机固件之间的通信架构、核心流程和关键机制。该架构的核心设计哲学是分层解耦、事件驱动、协议无关，并以**TWS（真无线立体声）**应用场景为中心，旨在实现代码的高度模块化、可维护性和可扩展性。通过理解本指南，开发者可以快速上手，进行二次开发、功能拓展或协议移植。

2. 软件分层架构
固件在应用层（ux_app）内部采用了经典的分层设计思想。数据和指令的流动方向清晰，各层职责明确。

目录结构树
为了更好地理解代码文件的组织方式，以下是ux_app模块的目录结构：
ux_app/
├── ux_app_baseus_protocol_v2/
│   ├── Makefile
│   ├── ux_app_common_build_packet.cpp
│   ├── ux_app_common_handle_packet.cpp
│   ├── ux_app_common_init.cpp
│   ├── ux_app_common_init.h
│   ├── ux_app_common_parse_payload.cpp
│   └── ux_app_common_public.h
├── ux_app_soundpeats_protocol/
│   ├── Makefile
│   ├── ux_app_common_build_packet.cpp
│   ├── ux_app_common_handle_packet.cpp
│   ├── ux_app_common_init.cpp
│   ├── ux_app_common_init.h
│   ├── ux_app_common_parse_payload.cpp
│   └── ux_app_common_public.h
├── Makefile
├── ux_app_ble_adv.cpp
├── ux_app_ble_adv.h
├── ux_app_gatt_server.cpp
├── ux_app_gatt_server.h
├── ux_app_module_handler.cpp
├── ux_app_module_handler.h
├── ux_app_protocol_manager.cpp
├── ux_app_protocol_manager.h
├── ux_app_spp_client.cpp
└── ux_app_spp_client.h
根目录: 包含各层次的核心通用代码和主Makefile。
协议子目录: 每个子目录（如ux_app_baseus_protocol_v2）代表一套独立的协议实现，包含其特有的封包、解包和初始化逻辑。

2.1 分层示意图
+------------------------------------------------------+
|                      业务层 (Protocol)                |  <-- 协议特定层 (例如: Baseus, SoundPEATS)
|    (负责具体协议的封包、解包、命令ID与功能映射)          |
|    ux_app_common_build_packet.cpp / _parse_payload.cpp |
+------------------------------------------------------+
                         ^
                         | 数据/指令
                         v
+------------------------------------------------------+
|                     中间层 (Dispatch)                  |  <-- 协议调度与管理
|    (负责协议调度、数据分发、接口统一)                    |
|             ux_app_protocol_manager.cpp                |
+------------------------------------------------------+
                         ^
                         | 数据/指令
                         v
+------------------------------------------------------+
|                      功能层 (Module)                   |  <-- 固件核心功能
|    (负责具体功能的实现，如电量、ANC、EQ等)             |
|              ux_app_module_handler.cpp                 |
+------------------------------------------------------+
                         ^
                         | 数据/指令
                         v
+------------------------------------------------------+
|                      通信层 (Communication)            |  <-- 底层数据传输
|    (负责SPP/GATT/BLE广播等底层通信协议)                |
|  ux_app_spp_client.cpp / _gatt_server.cpp / _ble_adv.cpp |
+------------------------------------------------------+

2.2 各层职责详解
业务层 (Protocol Layer): 这是最顶层的协议实现层。它直接面向特定厂商的APP通信协议，负责将功能层返回的通用数据打包成符合特定协议格式的数据包，或者将从APP接收到的特定协议数据包解析成功能层可以理解的指令和参数。
中间层 (Dispatch Layer): 承上启下的核心调度层。它向上为业务层提供统一的数据收发接口，屏蔽了底层通信方式（SPP或GATT）的差异；向下则调用相应的功能模块来执行具体操作。
功能层 (Module/Function Layer): 这是固件核心功能的集合，与具体通信协议无关。它负责实现如获取电池电量、设置EQ模式、切换ANC等实际功能。
通信层 (Communication Layer): 负责处理最底层的原始数据传输。它实现了蓝牙SPP和GATT服务的具体逻辑。

2.3 分层设计的意义
低耦合与高内聚: 每一层只关注自己的核心职责。例如，功能层无需关心数据是通过SPP还是GATT传输的。
高可维护性: 当需要修改某个功能时（如切换杜比音效时），只需修改功能层的代码，不会影响到协议和通信层。
高可扩展性与复用性: 这是此架构最大的优势。如果要接入一个全新的APP协议，开发者几乎不需要改动功能层和通信层。只需新建一个协议目录，实现该协议的封包解包逻辑，并在Makefile中增加一个新选项即可。

3. 核心通信流程
我们以一个GET命令和一个SET命令为例，追踪其在四层架构中的完整路径。

3.1 GET命令示例：获取电池电量 (GET_BATTERY_LEVEL_EVENT)
数据流向示意图:

   APP端                                                                       耳机固件端
+-------+                                +---------------------------------------------------------------------------------+
| 发送GET | --SPP/GATT--> [通信层] --> [中间层] --> [业务层-解析] --> [功能层-执行] --> [业务层-打包] --> [中间层] --> [通信层] --SPP/GATT--> |
|  请求   |                                                                                                                 | 接收响应
+-------+       (原始字节流)           (pkt)       (params)         (module_data)       (pkt)                  (原始字节流)      +--------+
流程详解:

APP -> 通信层: APP发送请求电量的指令。
通信层 -> 中间层: 原始数据被传递给ux_app_protocol_manager，并由ux_app_common_parse_packet函数处理。
中间层 -> 业务层 (解析): ux_app_common_handle_business根据命令ID找到对应的解析函数ux_app_parse_payload_get_battery_level。
业务层 -> 功能层 (执行): ux_app_module_handle_get_battery_level从底层获取电量值，并填充到ux_app_module_battery_level_t结构体中。
功能层 -> 业务层 (打包): ux_app_common_build_get_battery_level函数将电量值按照协议格式打包。
业务层 -> 中间层 -> 通信层 (响应): ux_app_common_build_rsp组装最终的响应包，通过ux_app_protocol_manager_send_data将数据包发回给APP。

3.2 SET命令示例：设置空间音效 (SET_SPATIAL_SOUND_EVENT)
数据流向示意图:

   APP端                                                                     耳机固件端
+-------+                               +---------------------------------------------------------------------------------------------------+
| 发送SET | --SPP/GATT--> [通信层] --> [中间层] --> [业务层-解析] --> [功能层-验证] --> [功能层-执行] --> [业务层-打包] --> [中间层] --> [通信层] --SPP/GATT--> |
|  请求   |                               (ux_app_module_validate) (audio_set_dolby_mode)                                                   | 接收响应
+-------+                                                                                                                                   +--------+
                                                                                                                                                    ^
                                                                                                                                                    |
                                                                                              [功能层-状态变更] --> [业务层] --> ... --> [通信层] -----+
                                                                                                 (主动上报Notify)
流程详解:

解析: ux_app_parse_payload_set_spatial_sound被调用，解析出APP想要设置的模式。
验证与执行:
验证: 在执行前，ux_app_module_validate验证器会检查先决条件（如是否在通话中）。
执行: 若验证通过，ux_app_module_handle_set_spatial_sound被调用，它使用双向转换接口将协议模式值转为底层音频模块能识别的值，然后调用audio_set_dolby_mode()执行。
打包响应: ux_app_common_build_set_spatial_sound被调用，将执行结果（成功/失败）打包到响应包中。
响应与通知: 响应包发送给APP告知结果。随后，代码还可能通过ux_app_protocol_manager_notify_spatial_sound主动上报一次最新状态，确保APP界面同步。

4. 关键技术与设计解析
4.1 协议兼容性设计
该代码库通过编译时配置，实现了一套代码兼容多种通信协议。
Makefile选择: 在ux_app/Makefile中，通过变量PROTOCOL_SELECTION来选择当前要编译的协议。
条件编译: Makefile根据选择，定义不同的宏（如__BASEUS_APP_PROTOCOL_V2__ 、__SOUNDPEATS_APP_PROTOCOL__ ）并包含不同的子目录。
协议隔离: 所有与特定协议相关的代码（如封包、解包、UUID定义）都被隔离在各自的子目录中（如ux_app_baseus_protocol_v2），核心代码保持通用。

4.2 验证器（Validator）的作用
在功能层ux_app_module_handler.cpp中，引入了验证器机制 (g_module_validator)。
作用: 在执行某些SET命令（如切换EQ、进入OTA模式）之前，进行前置条件检查。例如，协议规定在通话中不能切换EQ ，或在电量过低时不能进入OTA。
实现: ux_app_common_init_validator函数会注册一个验证函数ux_app_common_module_validator。当功能层的ux_app_module_validate被调用时 ，实际执行的是这个注册的函数。
// 注册验证器
ux_app_module_int_validator((module_validator_func_t)ux_app_common_module_validator, NULL);
// 验证器实现，根据不同的协议要求，可以在此添加或修改验证逻辑
module_validate_result_e ux_app_common_module_validator(ux_app_event_id_t event_id, const cmd_params *params)
{
    switch (event_id)
    {
        case SET_EQ_MODE_EVENT:
            if (ux_app_protocol_manager_is_in_call())
            {
                return VALIDATE_FAIL_IN_CALL;
            }
            break;
        // ... 其他case
    }
    return VALIDATE_PASS;
}

意义:
保护固件稳定: 防止在不安全的状态下执行某些操作，导致系统异常。
统一前置检查: 将所有功能的前置检查逻辑收归一处，便于管理和维护。
兼容协议差异: 不同的APP协议对功能执行的限制条件可能不同。验证器提供了一个统一的入口，可以在其中通过#ifdef等条件编译指令，轻松实现对不同协议特定限制的兼容。

4.3 通信层的设计精要
接口抽象化: 通信层向上提供统一的回调函数注册机制，如ux_app_spp_client_init  和ux_app_gatt_server_init。上层（中间层）只需实现connect_cb, disconnect_cb, receive_cb等回调函数并注册，无需关心数据是通过哪个物理通道到达的。
TWS（主从耳）同步: 当主耳的ux_app_gatt_server_recv_callback收到GATT事件时 ，它会调用ux_app_gatt_server_sync_ble_info函数 ，通过app_ibrt_master_ble_info_send接口将信息同步给从耳。这使得从耳能“感知”到GATT连接的状态和数据，保证了双耳行为的一致性。
连接状态管理: 通信层内部维护了各个通道的连接状态 (is_connected) ，使得上层可以方便地查询APP连接状态。

4.4 环形队列的意义
在ux_app_common_handle_packet.cpp中，common_receive_queue_t 环形队列的引入是处理异步通信数据的关键。
问题: 无论是SPP还是GATT，底层上报的数据流不保证每次都恰好是一个完整的协议包。
解决方案: 代码不直接解析收到的数据，而是先将其全部存入环形队列ux_app_common_queue_add_data。然后，解析函数ux_app_common_try_find_full_packet 会从队列头部开始扫描，寻找符合协议格式的完整数据包。
意义: 这种“生产-消费”模型，将数据接收和数据解析两个步骤解耦。它确保了只有在接收到完整且有效的数据包时，上层逻辑才会被触发，极大地增强了通信的稳定性和鲁棒性。

4.5 统一的通知接口与代码复用
代码中提供了一系列ux_app_common_notify_...接口，如ux_app_common_notify_battery_level。
意义: 这些接口用于实现固件主动向APP上报状态。例如，当用户通过按键切换ANC模式后，固件需要主动通知APP更新UI。
精妙的复用: 这些notify函数复用了处理GET命令的流程。当需要主动上报时，它们会模拟一次内部的GET请求，走完“获取数据->打包->发送”的完整流程，确保了任何一个功能的数据打包逻辑只存在一份，减少了代码冗余。

4.6 广播数据的自适应放置机制
在ux_app_ble_adv.cpp的ux_app_ble_adv_data_prepare函数中，展示了针对BLE广播包31字节限制的智能处理机制。
优先级放置: 代码按数据的重要性决定其存放位置。Flags、TX Power等高优先级数据首先被放入广播包（adv_data）。如果Manufacturer Data放不下，则会将其放入扫描响应包（scan_rsp_data）。
设备名称的灵活处理: 代码会优先尝试将完整设备名放入空间通常更充裕的scan_rsp_data。如果都放不下，代码会动态截取一个最长的短设备名（Short Name）放入剩余空间中。
意义: 这种自适应机制确保了在严格的31字节限制下，关键信息总能被广播出去，最大限度地提升了设备的可发现性和用户体验。

4.7 双向转换接口的意义
在代码中，我们能看到大量类似 _convert_..._to_..._by_table 的函数和 _map 映射表，例如：
ux_app_module_convert_from_extern_to_module_by_table() 
ux_app_parse_payload_convert_from_module_to_payload_by_table() 
ux_app_spatial_sound_map[] 
common_spatial_sound_mode_map[] 
这些接口和数据结构构成了双向转换适配层，其意义至关重要：解耦协议层与功能层。

问题: APP通信协议定义的枚举值（如空间音效：0x01为音乐模式）往往与固件底层音频模块定义的枚举值（如AUDIO_DOLBY_MODE_MUSIC）不同。如果直接在功能层使用协议层的值，会导致功能层代码依赖于具体的协议实现。
解决方案: 通过转换接口，业务层在解析时将协议值转为功能层使用的“模块内部值”；在打包时，再将功能层的“模块内部值”转为协议值。

提高代码可维护性和可扩展性:
当底层音频模块的枚举值发生变化时，我们只需要修改ux_app_module_handler.cpp中的ux_app_spatial_sound_map映射表 ，而无需改动任何协议层的代码。
当需要适配一个新协议，而新协议对空间音效的定义又不同时，我们只需在新协议的ux_app_common_parse_payload.cpp中定义一个新的映射表，而无需改动核心的功能层代码。

统一内部逻辑:
功能层 (ux_app_module_handler) 始终使用一套统一的、内部定义的枚举（如 UX_APP_SPATIAL_SOUND_MUSIC ）。这使得功能层的逻辑非常稳定和清晰，完全不受外部协议多样性的影响。
总之，双向转换接口就像一个“翻译官”，优雅地解决了不同模块间“语言不通”的问题，是实现本架构高内聚、低耦合设计理念的关键一环。

4.8 OTA（空中升级）机制
OTA升级是一个复杂且需要高可靠性的过程，尤其在TWS场景下。该代码库实现了一套完整的、带双耳同步和错误校验的OTA流程。
核心流程: 启动检查 -> 数据传输 -> 数据校验 -> 应用固件 -> 重启

启动检查与同步:
APP发起OTA时，首先发送固件信息（大小、版本）。主耳在ux_app_module_handle_send_firmware_size_version中处理。
前置检查: 会进行严格的检查，包括TWS是否连接 、是否在通话/音乐中 、双耳电量是否高于阈值（如20%） 。任一条件不满足，OTA都会被拒绝。
启动同步: 主耳检查通过后，会调用ota_process_start启动本地OTA会话，然后将启动成功的状态通过app_ibrt_ota_data_send同步给从耳 。从耳收到后，也执行自己的OTA启动流程，并向主耳回复结果。

数据传输与同步:
手机将固件分包发送。主耳在ux_app_module_handle_firmware_transfer_progress中接收数据包。
主耳处理: 主耳接收到数据包后，首先调用ota_process_data将数据写入Flash 。
数据包同步: 主耳处理成功后，会将完整的OTA数据包（包含包序号和固件数据）通过app_ibrt_ota_data_send转发给从耳 。
从耳处理: 从耳在ux_app_common_ota_data_recv中接收到同步来的数据包后，同样调用ota_process_data写入Flash，并向主耳报告处理结果 。如果从耳处理失败，主耳会收到失败状态并终止整个OTA进程，通知APP 。

超时与重传机制:
代码中设计了精密的超时重传逻辑来保证数据传输的可靠性。
接收超时: 在ux_app_common_ota_timeout_handler中，如果主耳在规定时间内（OTA_TRANSMIT_TIMEOUT）没有收到下一个数据包，会主动通知APP传输失败 。
CRC校验失败/乱序包: 如果接收到的数据包CRC校验失败或包序号不连续，会触发重传请求 。

重传请求: ux_app_common_ota_transfer_fail函数会向APP回复一个特殊的响应包，该包中包含了最后成功接收的包序号，APP据此重发后续的数据包 。
通信层同步的禁用:

为了避免数据重复，在OTA开始时，代码会通过ux_app_protocol_manager_gatt_sync_set_enabled(false) 临时禁用通信层的GATT同步机制 。因为OTA本身有自己的、更高效的数据包级同步逻辑，无需通信层再次将整个GATT数据包同步给从耳。OTA结束后，会调用ux_app_protocol_manager_gatt_sync_restore() 恢复该机制 。

5. 如何新增一套APP协议
本架构的强大扩展性使得新增一套协议变得非常流程化。假设需要新增一套名为 "NEW_PROTOCOL" 的协议，请遵循以下步骤：

创建协议目录:
在 ux_app/ 目录下，复制一份现有的协议目录（如 ux_app_baseus_protocol_v2），并重命名为 ux_app_new_protocol。
修改Makefile:  修改 Makefile：

主Makefile (ux_app/Makefile):
主 Makefile (ux_app/Makefile):
添加一个新的elseif分支来处理PROTOCOL_SELECTION。

...
else ifeq ($(strip $(PROTOCOL_SELECTION)), BASEUS_V2)
    PROTOCOL_DIR := ux_app_baseus_protocol_v2
    ccflags-y += -D__BASEUS_APP_PROTOCOL_V2__    
    $(info [INFO] Compiling with PROTOCOL_SELECTION=BASEUS_V2)
else ifeq ($(strip $(PROTOCOL_SELECTION)), NEW_PROTOCOL)  # <-- 新增分支
    PROTOCOL_DIR := ux_app_new_protocol
    ccflags-y += -D__NEW_APP_PROTOCOL__   
    $(info [INFO] Compiling with PROTOCOL_SELECTION=NEW_PROTOCOL)
else
...
endif

子Makefile (ux_app/ux_app_new_protocol/Makefile):
子 Makefile （） ux_app/ux_app_new_protocol/Makefile ：
修改ccflags-y，确保定义的宏与主Makefile中一致 (-D__NEW_APP_PROTOCOL__)。

实现协议细节:
进入 ux_app/ux_app_new_protocol/ 目录，修改以下文件的内容以符合新协议的规范：
ux_app_common_init.h / .cpp: 修改SPP和GATT的UUID ，修改BLE广播包manufacturer_data的构建逻辑 (ux_app_common_adv_data_update)。
ux_app_common_public.h: 定义新协议的命令ID枚举、包头、特征码等常量。
ux_app_common_handle_packet.cpp: 这是适配新协议的核心工作量。必须根据新协议的数据手册，修改以下关键函数：
ux_app_common_try_find_full_packet(): 修改此函数以识别新协议的包头、正确解析包长度，并进行CRC或校验和的验证。
创建或修改主解析函数 (如 ux_app_common_parse_blocks): 此函数需要被重写，以正确地将一个完整的原始数据包分解为命令ID、Payload等部分。
ux_app_common_build_rsp(): 此函数必须被重写，以按照新协议的格式（包头、长度、命令、校验和等）来构建响应包。
ux_app_common_parse_payload.cpp: 根据新协议，为每个命令ID实现对应的ux_app_parse_payload_...函数，正确地从payload中解析出参数。
ux_app_common_build_packet.cpp: 根据新协议，为每个命令ID实现对应的ux_app_common_build_...函数，将功能层返回的数据正确地打包进payload。

编译与测试:
在编译系统顶层，通过传递参数 PROTOCOL_SELECTION=NEW_PROTOCOL 来编译新协议的固件版本。
使用新协议对应的APP进行联调测试。

6. 开发与调试
6.1 统一的命名与编码风格
文件命名: ux_app_[模块名]_[子模块/功能].cpp/h。
函数命名: 使用分层前缀（ux_app_common_build_、ux_app_module_handle_等）和动宾结构。
类型与枚举命名: 结构体以_t结尾 ，枚举以_e结尾。

6.2 调试与日志接口
主要宏定义: APP_LOG_DBG用于打印调试信息 ，APP_LOG_DUMP用于十六进制打印原始数据。
APP_DBG 前缀的意义: 所有通过这两个宏打印的日志，都会自动带上[APP_DBG]的前缀。这个前缀是应用层日志的唯一标识。在串口调试工具中，开发者可以设置关键字过滤，只显示包含 "APP_DBG" 的行，从而屏蔽海量的底层系统日志，极大地提高了调试效率。

6.3 外部模块调用
ux_app_protocol_manager.cpp中封装的接口，如ux_app_protocol_manager_notify_anc_mode，不仅可以被ux_app内部的模块调用，也可以被外部模块（如audio、bt核心模块）调用。这使得ux_app_protocol_manager成为一个应用通信服务中心。