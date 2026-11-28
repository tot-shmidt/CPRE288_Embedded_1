struct Point {
    int x;
    int y;
};

struct robot_state {
    struct Point;
    int orientation;
};


// Stage 1

while (parallel orientation is not reached) {
    scan();

    if (no shelf) {
        moveCloserToAwall();

        if (cliffTriggered) {
            getParallel();
        }
        continue;
    } else if (shelf detected) {
        reachIdealPostion()
        classifyInventory();
        getParallel();
    }

}

// Stage 2;

while (wall is not finished) {
    scan();

    if (shelf_detected) {
        if (shelf_is_straight()) {
            reachIdealPostion();
            classifyInventory();
            finish_this_wall();
        } else {
            reachIdealPostion()
            classifyInventory();
        }
    // Shelf is not detected:
    } else {
        mover_forward_a_little();
    }
}
