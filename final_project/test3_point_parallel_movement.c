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

// Helper to check if a MoveStatus was caused by hitting the WHITE boundary tape
static char hit_boundary(MoveStatus status) {
    return (status == CLIFF_BOUNDARY_L  ||
            status == CLIFF_BOUNDARY_FL ||
            status == CLIFF_BOUNDARY_FR ||
            status == CLIFF_BOUNDARY_R);
}

int main(void) {
    oi_t *sensor_data = oi_alloc();
    timer_init();
    uart_init(115200);
    lcd_init();
    oi_init(sensor_data);

    char input_buf[16];
    char out_buf[120];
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

        // 3) Drive CyBot to the target point with safeMovement = 1 so it stops on WHITE tape
        MoveStatus status = moveToPoint(sensor_data, point, 100, 1);

        sprintf(out_buf, "Move finished (status = %d)\r\n", status);
        uart_sendStr(out_buf);

        // 4) If WHITE boundary tape was hit, align and move onto the parallel trajectory
        if (hit_boundary(status)) {
            uart_sendStr("WHITE boundary hit! Running getParallelTrajectory()\r\n");

            struct RobotPose parallel_pose;

            if (!getParallelTrajectory(sensor_data, &parallel_pose)) {
                uart_sendStr("Alignment FAILED (bump, hole, abort).\r\n");
                continue;   // Back to the pose prompt.
            }

            sprintf(out_buf, "Calculated Parallel Pose x: %.1f, y: %.1f, heading: %.1f\r\n",
                    parallel_pose.point.x,
                    parallel_pose.point.y,
                    parallel_pose.heading_deg);
            uart_sendStr(out_buf);

            // Move to the returned point (safeMovement = 0 so sensors already touching tape don't immediately re-trigger)
            moveToPoint(sensor_data, parallel_pose.point, 100, 0);

            // Align to the returned parallel heading
            turnGlobalHeading(sensor_data, parallel_pose.heading_deg);

            // Show updated pose before running the parallel check
            lcd_printf("x:%.1f y:%.1f\nHdg: %.1f",
                       robotPose.point.x,
                       robotPose.point.y,
                       robotPose.heading_deg);

            sprintf(out_buf, "Aligned Pose x: %.1f, y: %.1f, heading: %.1f\r\n",
                    robotPose.point.x,
                    robotPose.point.y,
                    robotPose.heading_deg);
            uart_sendStr(out_buf);

            // 5) Prompt for a moveForward distance to verify parallel movement along the wall
            uart_sendStr("Parallel test: Provide forward distance in cm (0 to skip): ");
            read_line(input_buf, sizeof(input_buf));
            double test_dist = atof(input_buf);

            if (test_dist != 0.0) {
                short speed = (test_dist > 0) ? 100 : -100;
                MoveStatus test_status = moveForward(sensor_data, test_dist, speed, 1);

                sprintf(out_buf, "Parallel moveForward finished (status = %d)\r\n", test_status);
                uart_sendStr(out_buf);
            }
        }
    }

    oi_free(sensor_data);
    return 0;
}
