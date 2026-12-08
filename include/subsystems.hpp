#pragma once

#include <atomic>
#include <cmath>

#include "EZ-Template/api.hpp"
#include "api.h"

extern Drive chassis;

// Your motors, sensors, etc. should go here.  Below are examples
//ez:: = autonomous stuff pros:: = hardware stuff
// inline pros::Motor intake(1);
// inline pros::adi::DigitalIn limit_switch('A');
// lift motors (put in port 1 and 2 first as placeholders, negative reverse motor) -> red 100 rpm
inline pros::MotorGroup lift_motors({-9, 10}, pros::v5::MotorGears::red);
inline ez::PID liftPID(0.5, 0.0, 0.0, 0.0, "Lift");  // P, I, D, and Tolerance
inline pros::Mutex lift_pid_mutex;
inline bool lift_pid_enabled = false;
inline std::atomic<bool> lift_manual_mode{false};
inline std::atomic<int> lift_manual_power{0};

//not strictly needed because setlift function have its own parameters but these helps with bug finding ig?
inline const int LIFT_DOWN = 0;  // Lift down position O~O
inline const int LIFT_LOW = 200;  // Lift low position
inline const int LIFT_MID = 400;  // Lift mid position :DDD
inline const int LIFT_HIGH = 650;  // Lift high position
//lift pid here the int target thingyyy >_<
inline void set_lift(int target) {
    lift_pid_mutex.take();
    liftPID.target_set(target);
    lift_pid_enabled = true;
    lift_pid_mutex.give();
}

inline void disable_lift_pid() {
    lift_pid_mutex.take();
    lift_pid_enabled = false;
    lift_pid_mutex.give();
}

inline double current_lift_speed = 0.0;

inline void move_lift_slewed(double target_speed, double accel_step = 16.0,
                             double decel_step = 64.0) {
    if ((current_lift_speed > 0.0 && target_speed < 0.0) ||
        (current_lift_speed < 0.0 && target_speed > 0.0)) {
        if (current_lift_speed > 0.0) {
            current_lift_speed =
                current_lift_speed > decel_step ? current_lift_speed - decel_step : 0.0;
        } else {
            current_lift_speed =
                current_lift_speed < -decel_step ? current_lift_speed + decel_step : 0.0;
        }
    } else {
        const double step = std::abs(target_speed) < std::abs(current_lift_speed)
                                ? decel_step
                                : accel_step;
        if (target_speed > current_lift_speed) {
            current_lift_speed += step;
            if (current_lift_speed > target_speed) current_lift_speed = target_speed;
        } else if (target_speed < current_lift_speed) {
            current_lift_speed -= step;
            if (current_lift_speed < target_speed) current_lift_speed = target_speed;
        }
    }

    lift_motors.move(static_cast<int>(current_lift_speed));
}

inline void lift_task() {
    while (true) {
        if (lift_manual_mode.load()) {
            move_lift_slewed(lift_manual_power.load());
        } else {
            lift_pid_mutex.take();
            double output = lift_pid_enabled
                ? liftPID.compute(lift_motors.get_position())
                : 0.0;
            lift_pid_mutex.give();
            move_lift_slewed(output);
        }
        pros::delay(ez::util::DELAY_TIME);
    }
}

inline ez::Piston clawPiston('H', false);

