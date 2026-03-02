/*
 * ppm8.c
 *
 *  Created on: 23 feb 2021
 *      Author: andrea
 */

#include <rc.h>
#include <driver/gpio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/rmt_rx.h"

int t1;
int t2;
int t3;
int t4;
int t5;
int t6;
int t7;
int t8;
int t9;
int t10;
int t11;
int t12;
int t13;
int t14;
int t15;
int t16;
int t17;
int t18;
int t19;
int t20;
int t21;
int t22;
int t23;
int t24;
int t25;
int t26;
int t27;
int t28;
int t29;
int t30;

/************************************************************************
 ****************** A P I  实                        现 ******************
 ************************************************************************/




static bool rmt_rx_done_cb(rmt_channel_handle_t channel, const rmt_rx_done_event_data_t *edata, void *user_ctx) {
	QueueHandle_t queue = (QueueHandle_t) user_ctx;
	BaseType_t hp_task_woken = pdFALSE;
	xQueueSendFromISR(queue, edata, &hp_task_woken);
	return hp_task_woken == pdTRUE;
}

static esp_err_t rc_reinit_channel(rc_handle_t rc_handle) {
	uint32_t resolution_hz = 80000000UL / rc_handle->clock_div;
	rmt_rx_channel_config_t rx_chan_config = {
		.clk_src = RMT_CLK_SRC_DEFAULT,
		.resolution_hz = resolution_hz,
		.mem_block_symbols = rc_handle->mem_block_num * 64,
		.gpio_num = rc_handle->gpio_num,
		.flags.with_dma = false,
	};

	if (rc_handle->rx_channel) {
		rmt_disable(rc_handle->rx_channel);
		rmt_del_channel(rc_handle->rx_channel);
		rc_handle->rx_channel = NULL;
	}

	esp_err_t err = rmt_new_rx_channel(&rx_chan_config, &rc_handle->rx_channel);
	if (err != ESP_OK) return err;

	if (rc_handle->rx_queue == NULL) {
		rc_handle->rx_queue = xQueueCreate(1, sizeof(rmt_rx_done_event_data_t));
	}
	rmt_rx_event_callbacks_t cbs = {
		.on_recv_done = rmt_rx_done_cb,
	};
	err = rmt_rx_register_event_callbacks(rc_handle->rx_channel, &cbs, rc_handle->rx_queue);
	if (err != ESP_OK) return err;

	return rmt_enable(rc_handle->rx_channel);
}


esp_err_t rc_init(rc_handle_t rc_handle) {
	printf("PPM RX 初始化开始 ... \n");
	printf("Gpio Pin [%d] ... \n", rc_handle->gpio_num);
	// PPM 常见空闲为低、电平跳高为脉冲；使用下拉更稳定
	gpio_pulldown_en(rc_handle->gpio_num);
	gpio_set_direction(rc_handle->gpio_num, GPIO_MODE_INPUT);

	printf("配置 RMT 模块 ... \n");
	uint32_t resolution_hz = 80000000UL / rc_handle->clock_div; /* APB 80MHz */
	rmt_rx_channel_config_t rx_chan_config = {
		.clk_src = RMT_CLK_SRC_DEFAULT,
		.resolution_hz = resolution_hz,
		.mem_block_symbols = rc_handle->mem_block_num * 64,
		.gpio_num = rc_handle->gpio_num,
		.flags.with_dma = false,
	};

	ESP_ERROR_CHECK(rmt_new_rx_channel(&rx_chan_config, &rc_handle->rx_channel));

	if (rc_handle->rx_queue == NULL) {
		rc_handle->rx_queue = xQueueCreate(1, sizeof(rmt_rx_done_event_data_t));
	}
	rmt_rx_event_callbacks_t cbs = {
		.on_recv_done = rmt_rx_done_cb,
	};
	ESP_ERROR_CHECK(rmt_rx_register_event_callbacks(rc_handle->rx_channel, &cbs, rc_handle->rx_queue));
	ESP_ERROR_CHECK(rmt_enable(rc_handle->rx_channel));

	printf("设置操纵杆通道映射map ... \n");
	rc_handle->stick_to_channel.fields.throttle = 2;
	rc_handle->stick_to_channel.fields.roll = 1;
	rc_handle->stick_to_channel.fields.pitch = 3;
	rc_handle->stick_to_channel.fields.yaw = 4;
	rc_handle->stick_to_channel.fields.aux1 = 6;
	rc_handle->stick_to_channel.fields.aux2 = 5;
	rc_handle->stick_to_channel.fields.aux3 = 7;
	rc_handle->stick_to_channel.fields.aux4 = 8;
	rc_handle->stick_to_channel.fields.aux5 = 9;
	rc_handle->stick_to_channel.fields.aux6 = 10;
	rc_handle->stick_to_channel.fields.aux7 = 11;
	rc_handle->stick_to_channel.fields.aux8 = 12;
	rc_handle->stick_to_channel.fields.aux9 = 13;
	rc_handle->stick_to_channel.fields.aux10 = 14;
	rc_handle->stick_to_channel.fields.aux11 = 15;
	rc_handle->stick_to_channel.fields.aux12 = 16;
	rc_handle->stick_to_channel.fields.aux13 = 17;
	rc_handle->stick_to_channel.fields.aux14 = 18;
	rc_handle->stick_to_channel.fields.aux15 = 19;
	rc_handle->stick_to_channel.fields.aux16 = 20;
	rc_handle->stick_to_channel.fields.aux17 = 21;
	rc_handle->stick_to_channel.fields.aux18 = 22;
	rc_handle->stick_to_channel.fields.aux19 = 23;
	rc_handle->stick_to_channel.fields.aux20 = 24;
	rc_handle->stick_to_channel.fields.aux21 = 25;
	rc_handle->stick_to_channel.fields.aux22 = 26;
	rc_handle->stick_to_channel.fields.aux23 = 27;
	rc_handle->stick_to_channel.fields.aux24 = 28;
	rc_handle->stick_to_channel.fields.aux25 = 29;
	rc_handle->stick_to_channel.fields.aux26 = 30;
	printf("已设置操纵杆通道映射map\n");
	printf("- Throttle: %d\n", rc_handle->stick_to_channel.array[RC_THROTTLE]);
	printf("- Roll ...: %d\n", rc_handle->stick_to_channel.array[RC_ROLL]);
	printf("- Pitch ..: %d\n", rc_handle->stick_to_channel.array[RC_PITCH]);
	printf("- Yaw ....: %d\n", rc_handle->stick_to_channel.array[RC_YAW]);
	printf("- Aux1 ...: %d\n", rc_handle->stick_to_channel.array[RC_AUX1]);
	printf("- Aux2 ...: %d\n", rc_handle->stick_to_channel.array[RC_AUX2]);
	printf("- Aux3 ...: %d\n", rc_handle->stick_to_channel.array[RC_AUX3]);
	printf("- Aux4 ...: %d\n", rc_handle->stick_to_channel.array[RC_AUX4]);
	for (uint8_t i = 0; i < RC_MAX_CHANNELS; i++) {
		rc_handle->rc_stick_ranges[i].min = 0;
		rc_handle->rc_stick_ranges[i].max = 0;
		rc_handle->rc_stick_ranges[i].center = 0;
	}

	printf("PPM RX 已初始化\n");

	return ESP_OK;
}

esp_err_t rc_start(rc_handle_t rc_handle) {
	int channel = rc_handle->channel;
	uint32_t resolution_hz = 80000000UL / rc_handle->clock_div;
	printf("在[%d]频道上启动 RC ... \n", channel);

	static rmt_symbol_word_t rx_symbols[128];
	rmt_receive_config_t rx_config = {
		.signal_range_min_ns = 10, /* 不滤掉短脉冲，避免超出硬件下限限制 */
		.signal_range_max_ns = (uint64_t)rc_handle->idle_threshold * 1000000000ULL / resolution_hz,
	};

	printf("遥控开始 ... \n");
	uint16_t value[RC_MAX_CHANNELS] = {0};
	uint16_t filtered[RC_MAX_CHANNELS] = {0}; /* 简单一阶低通滤波 */

	uint32_t timeout_ticks = pdMS_TO_TICKS(200);
	uint16_t empty_cnt = 0;

	while (1) {
		esp_err_t rx_err = rmt_receive(rc_handle->rx_channel, rx_symbols, sizeof(rx_symbols), &rx_config);
		if (rx_err == ESP_ERR_INVALID_STATE) {
			/* 通道可能被停用，先尝试直接 enable；失败再 disable/enable */
			if (rmt_enable(rc_handle->rx_channel) != ESP_OK) {
				rmt_disable(rc_handle->rx_channel);
				rmt_enable(rc_handle->rx_channel);
			}
			vTaskDelay(pdMS_TO_TICKS(5));
			continue;
		}
		if (rx_err != ESP_OK) {
			printf("rmt_receive error: 0x%x\n", rx_err);
			vTaskDelay(pdMS_TO_TICKS(10));
			continue;
		}

		rmt_rx_done_event_data_t rx_data;
		if (xQueueReceive(rc_handle->rx_queue, &rx_data, timeout_ticks) != pdTRUE) {
			if (++empty_cnt % 10 == 0) {
				printf("未收到数据，已等待 %u 次\n", empty_cnt);
			}
			continue; // 不退出，继续等待
		}
		empty_cnt = 0;

		int channels = rx_data.num_symbols - 1;
		if (channels <= 0) {
			printf("未收到数据\n");
			continue;
		}

		for (int i = 0; i < channels && i < RC_MAX_CHANNELS; i++) {
			value[i] = (uint16_t)((rx_data.received_symbols[i].duration0 + rx_data.received_symbols[i].duration1) * 1000000UL / resolution_hz);
			if (filtered[i] == 0) {
				filtered[i] = value[i];
			} else {
				/* 一阶低通：75%旧值 + 25%新值，平滑抖动 */
				filtered[i] = (uint16_t)((filtered[i] * 3 + value[i]) / 4);
			}
		}

		t1 = filtered[0];  //速度
		t2 = filtered[1];  //转向
		t3 = filtered[2];
		t4 = filtered[3];
		t5 = filtered[4];
		t6 = filtered[5];
		t7 = filtered[6];
		t8 = filtered[7];
		t9 = filtered[8];
		t10 = filtered[9];
		t11 = filtered[10];
		t12 = filtered[11];
		t13 = filtered[12];
		t14 = filtered[13];
		t15 = filtered[14];
		t16 = filtered[15];
		t17 = filtered[16];
		t18 = filtered[17];
		t19 = filtered[18];
		t20 = filtered[19];
		t21 = filtered[20];
		t22 = filtered[21];
		t23 = filtered[22];
		t24 = filtered[23];
		t25 = filtered[24];
		t26 = filtered[25];
		t27 = filtered[26];
		t28 = filtered[27];
		t29 = filtered[28];
		t30 = filtered[29];

		if(value[RC_THROTTLE] >= 1500 && value[RC_PITCH] <= 910) {
		  printf("未收到数据\n");
		  continue;
		} else {
			for (int i = 0; i < channels && i < RC_MAX_CHANNELS; i++) {
				rc_handle->rc_stick_ranges[i].value = value[i];
				if (rc_handle->rc_stick_ranges[i].min == 0
						|| rc_handle->rc_stick_ranges[i].min
								> rc_handle->rc_stick_ranges[i].value) {
					rc_handle->rc_stick_ranges[i].min =
							rc_handle->rc_stick_ranges[i].value;
				}
				if (rc_handle->rc_stick_ranges[i].max == 0
						|| rc_handle->rc_stick_ranges[i].max
								< rc_handle->rc_stick_ranges[i].value) {
					rc_handle->rc_stick_ranges[i].max =
							rc_handle->rc_stick_ranges[i].value;
				}
			}
		}
	}
}

esp_err_t rc_stop(rc_handle_t rc_handle) {
	return rmt_disable(rc_handle->rx_channel);
}