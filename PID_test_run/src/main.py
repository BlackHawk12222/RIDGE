# ---------------------------------------------------------------------------- #
#                                                                              #
# 	Module:       main.py                                                      #
# 	Author:       Kyle V                                                       #
# 	Created:      12/1/2026, 4:23:53 PM                                        #
# 	Description:  V5 project                                                   #
#                                                                              #
# ---------------------------------------------------------------------------- #

# Library imports
from vex import *

brain = Brain()

intakeLift = DigitalOut(brain.three_wire_port.a)

right_motor_a = Motor(Ports.PORT13, GearSetting.RATIO_6_1, False)#-SEVENTEEN
right_motor_b = Motor(Ports.PORT20, GearSetting.RATIO_6_1, False)#-EIGHTEEN
left_motor_a = Motor(Ports.PORT17, GearSetting.RATIO_6_1, True)#---NINETEEN
left_motor_b = Motor(Ports.PORT18, GearSetting.RATIO_6_1, True)#---TWENTY
Inertial_ = Inertial(Ports.PORT7)#---------------------------------SEVEN

# Creating motor grouping
left_drive_smart = MotorGroup(left_motor_a, left_motor_b)
right_drive_smart = MotorGroup(right_motor_a, right_motor_b)
drivetrain = DriveTrain(left_drive_smart, right_drive_smart, 219.44, 317.5, 254, MM, 0.75)

leftPower = 0
rightPower = 0
leftError = 0
rightError = 0





class PIDController():

    def __init__(self,kp,ki,kd,max_ki=50):
        self.kp = kp
        self.ki = ki
        self.kd = kd
        self.max_integral = max_ki
        self.integral = 0
        self.prev_error = 0

    def calculate(self,error):
        self.integral += error
        self.integral = max(-self.max_integral,min(self.integral,self.max_integral))
        derivative = error - self.prev_error
        self.prev_error = error
        return self.kp*error + self.ki*self.integral + self.kd*derivative

    def resetVars(self):
        self.integral = 0
        self.prev_error = 0

def resetMotors(*motors):
        for motor in motors:
            motor.set_position(0,DEGREES)




left_pid = PIDController(kp=0.2, ki=0, kd=0.6)
right_pid = PIDController(kp=0.2, ki=0, kd=0.6)


turn_pid = PIDController(kp=2, ki=0, kd=7)

GEAR_RATIO = 0.75          # wheel turns per motor turn (600 rpm -> 450 rpm)
WHEEL_DIAMETER_MM = 69.85


def pid_drive(target_MM, timeout_ms=3000):
    """Drive forward target_MM using PID (negative = backward)."""
    global leftPower, rightPower, leftError, rightError
    left_pid.resetVars()
    right_pid.resetVars()
    resetMotors(left_drive_smart, right_drive_smart)

    wheel_circumference = WHEEL_DIAMETER_MM * math.pi
    target_degrees = (target_MM / wheel_circumference) * 360 / GEAR_RATIO

    timer = Timer()
    while timer.time(MSEC) < timeout_ms:
        leftError = target_degrees - left_drive_smart.position(DEGREES)
        rightError = target_degrees - right_drive_smart.position(DEGREES)

        if abs((leftError + rightError) / 2) < 3:
            break

        leftPower = max(-100, min(100, left_pid.calculate(leftError)))
        rightPower = max(-100, min(100, right_pid.calculate(rightError)))

        left_drive_smart.spin(FORWARD, leftPower/8.33, VOLT)
        right_drive_smart.spin(FORWARD, rightPower/8.33, VOLT)
        wait(20, MSEC)

    left_drive_smart.stop(BRAKE)
    right_drive_smart.stop(BRAKE)


def pid_turn(target_heading, timeout_ms=2000):
    """Turn to an absolute heading (0-360) using PID."""
    turn_pid.resetVars()

    timer = Timer()
    while timer.time(MSEC) < timeout_ms:
        error = target_heading - Inertial_.heading()
        if error > 180:
            error -= 360
        elif error < -180:
            error += 360

        if abs(error) < 1.5:
            break

        power = max(-100, min(100, turn_pid.calculate(error)))
        left_drive_smart.spin(FORWARD, power/8.33, VOLT)
        right_drive_smart.spin(REVERSE, power/8.33, VOLT)
        wait(20, MSEC)

    left_drive_smart.stop(BRAKE)
    right_drive_smart.stop(BRAKE)

def create_file(filename):
    if brain.sdcard.exists(filename):
        brain.sdcard.savefile(filename,bytearray("","utf-8"))
    else:
        brain.sdcard.savefile(filename,bytearray("","utf-8"))

def record_loop():
    text = ""
    loop_count = 0
    timer = Timer()
    if brain.sdcard.is_inserted():
        create_file("record.txt")
        brain.sdcard.savefile("record.txt",bytearray("FORMAT: time_ms, left_error, left_power, left_velocity, right_error, right_power, right_velocity","utf-8"))
        while True:
            if drivetrain.velocity(PERCENT) > 0:
                loop_count += 1
                text += str(timer.time(MSEC)) + ", " + str(leftError) + ", " + str(leftPower) + ", " + str(left_drive_smart.velocity(PERCENT)) + ", " + str(rightError) + ", " + str(rightPower) + ", " + str(right_drive_smart.velocity(PERCENT)) + "\n"

                if loop_count % 20 == 0:
                    brain.sdcard.appendfile("record.txt", bytearray(text, "utf-8"))
                    brain.screen.print("Loop recorded")
                    brain.screen.next_row()
                    text = ""
            wait(20, MSEC)


Inertial_.calibrate()
while Inertial_.is_calibrating():
    wait(20, MSEC)
record = Thread(lambda: record_loop())

intakeLift.set(True)

wait(5,SECONDS)

intakeLift.set(False)
#auto "runs" here
wait(0.5,SECONDS)
pid_drive(-200)
pid_drive(-700,500)
pid_turn(270)
pid_drive(600)
