#include "movement.h"
#include "my_uart.h"
#include "open_interface.h"
#include "lcd.h"
#include "Timer.h"


int main(void) {
    oi_t *sensor_data = oi_alloc();
    timer_init();
    uart_init(115200);
    lcd_init();
    oi_init(sensor_data);

    char x, y;
    struct Point point;

    while (1) {
        // 0) Display pose on the LCD
        lcd_printf("x: %.1f , y: %.1f\nHeading: %.1f\n", robotPose.point.x, robotPose.point.y, robotPose.heading_deg);

        // 1) Request new X point with PuTTy.
        uart_sendStr("Provide X: ");

        // Glue together digits from PuTTy
        int x_accum = 0;
        int i = 0;

        while ((x = uart_receive()) != '\n') {
            x_accum = x_accum + (x - '0') * ((int) round(pow(10, i)));
            i++;
        }

        uart_sendChar('\n');

        // 2) Request new X point with PuTTy.
        uart_sendStr("Provide Y: ");

        int y_accum = 0;
        i = 0;

        while ((x = uart_receive()) != '\n') {
           y_accum = y_accum + (x - '0') * ((int) round(pow(10, i)));
           i++;
        }

        uart_sendChar('\n');

        // 3) Create point struct
        point.x = (double) x_accum;
        point.y = (double) y_accum;

        // 3) Send CyBot to new point.
        moveToPoint(sensor_data, point, 100, 0);
    }

    oi_free(sensor_data);
    return 0;
}




















