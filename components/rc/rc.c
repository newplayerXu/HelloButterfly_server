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

/************************************************************************
 ****************** A P I  实                        现 ******************
 ************************************************************************/




static bool rmt_rx_done_cb(rmt_channel_handle_t channel, const rmt_rx_done_event_data_t *edata, void *user_ctx) {
	QueueHandle_t queue = (QueueHandle_t) user_ctx;
	BaseType_t hp_task_woken = pdFALSE;
	xQueueSendFromISR(queue, edata, &hp_task_woken);
	return hp_task_woken == pdTRUE;
}
esp_err_t rc_init(rc_handle_t rc_handle) {
	printf("PPM RX 初始化开始 ... \n");
	printf("Gpio Pin [%d] ... \n", rc_handle->gpio_num);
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
		.signal_range_min_ns = 5000, /* 简单滤波，忽略过短脉冲 */
		.signal_range_max_ns = (uint64_t)rc_handle->idle_threshold * 1000000000ULL / resolution_hz,
	};

	printf("遥控开始 ... \n");
	uint16_t value[8] = {0,0,0,0,0,0,0,0};

	while (1) {
		ESP_ERROR_CHECK(rmt_receive(rc_handle->rx_channel, rx_symbols, sizeof(rx_symbols), &rx_config));
		rmt_rx_done_event_data_t rx_data;
		if (xQueueReceive(rc_handle->rx_queue, &rx_data, pdMS_TO_TICKS(1000)) != pdTRUE) {
			printf("未收到数据\n");
			return ESP_OK;
		}

		int channels = rx_data.num_symbols - 1;
		if (channels <= 0) {
			printf("未收到数据\n");
			return ESP_OK;
		}

		for (int i = 0; i < channels && i < RC_MAX_CHANNELS; i++) {
			value[i] = (uint16_t)((rx_data.received_symbols[i].duration0 + rx_data.received_symbols[i].duration1) * 1000000UL / resolution_hz);
		}

		t1 = value[0];  //速度
		t2 = value[1];  //转向
		t3 = value[2];
		t4 = value[3];
		t5 = value[4];
		t6 = value[5];

		if(value[RC_THROTTLE] >= 1500 && value[RC_PITCH] <= 910) {
		  printf("未收到数据\n");
		  return ESP_OK;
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