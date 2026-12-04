#include "movement.h"
#include "my_uart.h"
#include "open_interface.h"
#include "lcd.h"
#include "Timer.h"
#include <stdlib.h>
#include <stdio.h>

// Reads characters from PuTTY until Enter ('\r') into a null-terminated string
static void read_line(char *buffer, int max_length) {
    int i = 0;
    char c;

    while ((c = uart_receive()) != '\r') {
        if (i < max_length - 1) {
            buffer[i] = c;
            i++;
        }
    }
    buffer[i] = '\0';
}

int main(void) {
    oi_t *sensor_data = oi_alloc();
    timer_init();
    uart_init(115200);
    lcd_init();
    oi_init(sensor_data);

    char input_buf[16];
    char out_buf[80];
    struct Point point;

    while (1) {
        // 0) Display current pose on LCD and PuTTY
        lcd_printf("x:%.1f y:%.1f\nHdg: %.1f",
                   robotPose.point.x,
                   robotPose.point.y,
                   robotPose.heading_deg);

        sprintf(out_buf, "\r\nCurrent Pose -> x: %.1f, y: %.1f, heading: %.1f\r\n",
                robotPose.point.x,
                robotPose.point.y,
                robotPose.heading_deg);
        uart_sendStr(out_buf);

        // 1) Request target X (supports negatives and decimals, e.g. -30 or 25.5)
        uart_sendStr("Provide X: ");
        read_line(input_buf, sizeof(input_buf));
        point.x = atof(input_buf);

        // 2) Request target Y
        uart_sendStr("Provide Y: ");
        read_line(input_buf, sizeof(input_buf));
        point.y = atof(input_buf);

        // 3) Drive CyBot to the new point (safeMovement = 0 for open-floor test)
        MoveStatus status = moveToPoint(sensor_data, point, 100, 0);

        sprintf(out_buf, "Move finished (status = %d)\r\n", status);
        uart_sendStr(out_buf);
    }

    oi_free(sensor_data);
    return 0;
}
