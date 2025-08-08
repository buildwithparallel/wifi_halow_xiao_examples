/*
 * Copyright 2022-2023 Morse Micro
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Throughput measurement using iperf.
 *
 * The Iperf parameters are specified using the defines in the file. Additional defines in
 * @c mm_app_loadconfig.c and @c mm_app_common.c are used to configure the network stack and WLAN
 * interface.
 *
 * @note It is assumed that you have followed the steps in the @ref GETTING_STARTED guide and are
 * therefore familiar with how to build, flash, and monitor an application using the MM-IoT-SDK
 * framework.
 *
 * This file demonstrates how to run iperf using the Morse Micro WLAN API.
 */


#include <stdio.h>
#include <string.h>
#include "mmosal.h"
#include "mmwlan.h"
#include "mmipal.h"
#include "mm_app_common.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PING_INTERVAL_MS 3000
#define PING_TIMEOUT_MS 1000

/**
 * Main entry point to the application. This will be invoked in a thread once operating system
 * and hardware initialization has completed. It may return, but it does not have to.
 */
void app_main(void)
{
    printf("\n\nHaLow Ping Demo (Built " __DATE__ " " __TIME__ ")\n\n");

    // Connect to Wi-Fi HaLow AP
    app_wlan_init();
    app_wlan_start();

    // Get gateway IP
    struct mmipal_ip_config ip_config;
    if (mmipal_get_ip_config(&ip_config) != MMIPAL_SUCCESS) {
        printf("Failed to get IP config.\n");
        return;
    }
    printf("Gateway IP: %s\n", ip_config.gateway_addr);

    // Periodically check TCP connectivity to the gateway
    while (1) {
        printf("Checking TCP connectivity to gateway... ");
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            printf("FAIL (socket error)\n");
            mmosal_task_sleep(PING_INTERVAL_MS);
            continue;
        }
        struct sockaddr_in addr = {0};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(80); // HTTP port, can be changed if needed
        if (inet_pton(AF_INET, ip_config.gateway_addr, &addr.sin_addr) != 1) {
            printf("FAIL (inet_pton error)\n");
            close(sock);
            mmosal_task_sleep(PING_INTERVAL_MS);
            continue;
        }
        // Set socket timeout
        struct timeval timeout;
        timeout.tv_sec = PING_TIMEOUT_MS / 1000;
        timeout.tv_usec = (PING_TIMEOUT_MS % 1000) * 1000;
        setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        int result = connect(sock, (struct sockaddr *)&addr, sizeof(addr));
        if (result == 0) {
            printf("OK\n");
        } else {
            printf("FAIL\n");
        }
        close(sock);
        mmosal_task_sleep(PING_INTERVAL_MS);
    }
}
