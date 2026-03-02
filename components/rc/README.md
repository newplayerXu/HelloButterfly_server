# RC 组件使用说明

## 功能
基于 RMT 硬件接收 PPM（最多 8 通道），解析出各通道脉宽并缓存到 `rc_handle->rc_stick_ranges[i].value`，同时提供最小/最大/中心值追踪。

## 依赖
- ESP-IDF RMT 驱动（`driver`）
- FreeRTOS 队列
- 已在本组件的 `CMakeLists.txt` 中声明 `REQUIRES driver`

## 接入步骤
1. **CMake**：在主组件 `main/CMakeLists.txt` 的 `idf_component_register` 中加入 `rc` 依赖，例如：
   ```cmake
   idf_component_register(
     SRCS "ble_spp_server_demo.c"
     INCLUDE_DIRS "."
     REQUIRES driver bt nvs_flash rc
   )
   ```
2. **头文件**：在使用处添加 `#include "rc.h"`。
3. **配置句柄 `rc_t`**：按硬件与采样需求填写：
   - `channel`：RMT 通道编号（0/1/2...）。
   - `gpio_num`：接收 PPM 信号的 GPIO。
   - `clock_div`：RMT 时钟分频（80MHz / clock_div = 计数频率）。例如 80 → 1MHz，1 tick = 1µs。
   - `mem_block_num`：RMT 内存块数量（通常 1）。
   - `ticks_thresh`：预留字段，当前未在驱动里使用。
   - `idle_threshold`：空闲阈值（tick 数）；超过此值认为是一帧间隔，例如 9000 对应约 9ms（在 1MHz 分辨率下）。
   - 其它字段由驱动内部填充（`rx_channel`、`rx_queue`、`stick_to_channel`、`rc_stick_ranges`）。
4. **初始化与启动**：
   ```c
   static rc_t rc_cfg = {
       .channel = 0,
       .gpio_num = 2,
       .clock_div = 80,       // 1 MHz 计数
       .mem_block_num = 1,
       .ticks_thresh = 0,
       .idle_threshold = 9000 // 约 9 ms 帧间隔
   };

   static void rc_task(void *arg) {
       ESP_ERROR_CHECK(rc_init(&rc_cfg));  // 配置 GPIO、RMT、队列、通道映射
       ESP_ERROR_CHECK(rc_start(&rc_cfg)); // 阻塞循环接收解析
       vTaskDelete(NULL);
   }

   void app_main(void) {
       ... // 其它初始化
       xTaskCreate(rc_task, "rc_task", 4096, NULL, 10, NULL);
       ...
   }
   ```
5. **读取数据**：
   - `rc_cfg.rc_stick_ranges[i].value` 保存最新脉宽（微秒级）。索引与 `RC_STICK` 枚举对应。
   - `t1..t6` 是组件内的全局变量，分别保存前 6 个通道的当前值。
   - `rc_stick_ranges[i].min/max/center` 会在接收过程中更新（中心初始为 0，需自行根据 min/max 计算）。
6. **停止**（可选）：调用 `rc_stop(&rc_cfg);` 将禁用 RMT 通道。

## 运行特性与注意事项
- `rc_start` 内部是一个无限循环，会阻塞当前任务；必须放在独立任务中运行。
- 若 1 秒内未收到数据，当前实现返回 `ESP_OK` 并退出循环（打印“未收到数据”）。
- `idle_threshold` 决定帧间隔检测：阈值过小会误判断开，过大可能把异常脉冲算入数据。
- RMT 资源冲突：确保 `channel` 和 `gpio_num` 未被其他驱动占用。
- 控制台冲突：组件默认使用 `printf` 输出；若你把 UART0 作为业务口，请注意 IDF Monitor 可能无法写入。

## 通道映射（默认）
初始化时已写死映射：
- THROTTLE→2, ROLL→1, PITCH→3, YAW→4, AUX1→6, AUX2→5, AUX3→7, AUX4→8
如需调整，可修改 `rc_init` 中的 `stick_to_channel.fields.*` 赋值。

## 常见问题
- **没有任何数据/总是“未收到数据”**：检查 PPM 线是否接对引脚、是否有下拉、`idle_threshold` 是否过小。
- **通道值抖动**：适当增大 `clock_div`（降低分辨率），或在应用层做滤波。
- **与其他 RMT 功能冲突**：更换 `channel` 或 `gpio_num`，避免共用。
