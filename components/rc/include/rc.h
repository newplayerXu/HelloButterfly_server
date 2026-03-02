/*
 * ppm8.h
 *
 *  Created on: 23 feb 2021
 *      Author: andrea
 */

#ifndef COMPONENTS_RC_INCLUDE_RC_H_
#define COMPONENTS_RC_INCLUDE_RC_H_
#include <stdint.h>
#include <esp_err.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/rmt_types.h"


#define RC_MAX_CHANNELS 30  /*最大频道，预留到 30 通道*/

typedef enum {
	RC_THROTTLE = 0,
	RC_ROLL,
	RC_PITCH,
	RC_YAW,
	RC_AUX1,
	RC_AUX2,
	RC_AUX3,
	RC_AUX4,
	RC_AUX5,
	RC_AUX6,
	RC_AUX7,
	RC_AUX8,
	RC_AUX9,
	RC_AUX10,
	RC_AUX11,
	RC_AUX12
	,RC_AUX13
	,RC_AUX14
	,RC_AUX15
	,RC_AUX16
	,RC_AUX17
	,RC_AUX18
	,RC_AUX19
	,RC_AUX20
	,RC_AUX21
	,RC_AUX22
	,RC_AUX23
	,RC_AUX24
	,RC_AUX25
	,RC_AUX26
} RC_STICK;     /*操纵杆*/

typedef union {
	uint8_t array[RC_MAX_CHANNELS]; /*最大频道*/
	struct {
		uint8_t throttle; /*升降通道*/
		uint8_t roll;     /*横滚角控制通道*/
		uint8_t pitch;    /*俯仰角控制通道*/
		uint8_t yaw;      /*偏航角控制通道*/
		uint8_t aux1;
		uint8_t aux2;
		uint8_t aux3;
		uint8_t aux4;
		uint8_t aux5;
		uint8_t aux6;
		uint8_t aux7;
		uint8_t aux8;
		uint8_t aux9;
		uint8_t aux10;
		uint8_t aux11;
		uint8_t aux12;
		uint8_t aux13;
		uint8_t aux14;
		uint8_t aux15;
		uint8_t aux16;
		uint8_t aux17;
		uint8_t aux18;
		uint8_t aux19;
		uint8_t aux20;
		uint8_t aux21;
		uint8_t aux22;
		uint8_t aux23;
		uint8_t aux24;
		uint8_t aux25;
		uint8_t aux26;
	} fields; /*数组字段*/
} rc_stick_to_channel_t; /*操纵杆通道*/

typedef struct {
	uint16_t min;        /*最小*/
	uint16_t max;       /*最大*/
	uint16_t center;   /*中心*/
	uint16_t value;   /*值*/
} rc_stick_range_t;  /*摇杆范围*/

typedef struct {
    uint8_t channel;    /*通道*/
    uint8_t gpio_num;   /*GPIO*/
    uint8_t clock_div;
    uint8_t mem_block_num;
    uint8_t ticks_thresh;
    uint16_t idle_threshold;
    rc_stick_to_channel_t stick_to_channel;    /*摇杆通道*/
	rc_stick_range_t rc_stick_ranges[RC_MAX_CHANNELS];       /*遥控杆范围*/
	rmt_channel_handle_t rx_channel;
	QueueHandle_t rx_queue;
} rc_t;                    /*处理体*/
typedef rc_t* rc_handle_t;

esp_err_t rc_init(rc_handle_t rc_handle);
esp_err_t rc_start(rc_handle_t rc_handle);
esp_err_t rc_stop(rc_handle_t rc_handle);

extern int t1;
extern int t2;
extern int t3;
extern int t4;
extern int t5;
extern int t6;
extern int t7;
extern int t8;
extern int t9;
extern int t10;
extern int t11;
extern int t12;
extern int t13;
extern int t14;
extern int t15;
extern int t16;
extern int t17;
extern int t18;
extern int t19;
extern int t20;
extern int t21;
extern int t22;
extern int t23;
extern int t24;
extern int t25;
extern int t26;
extern int t27;
extern int t28;
extern int t29;
extern int t30;


#endif /* COMPONENTS_RC_INCLUDE_RC_H_ */