#pragma once
#include <cstddef>

namespace frozen_py {

// apfCode.py
constexpr char file_0[] = R"PY_EOF(# APF SCRIPTS VVVVVVVVVVVVVVVVVVVVVVVVVVVV

from vex import *
import math

FileCheckOK = 17845
Closest_Distance = 0
direction_to_turn = "none"
Obstacle_Points = []
PosX = 0
PosY = 0
inertialSensor: Inertial
Vertical_Rotation = None
Horizontal_rotation = None
Horizontal_AID = None
drivetrain: DriveTrain
Avoidance_Distance = 0
brain: Brain

def add_point(x,y):
    #adds a point to the list of obstacle points
    Obstacle_Points.append(str(x) + "," + str(y))

def init(Inertial_, VerticalRotation, Horizontalrotation, HorizontalAID, Pos_X, Pos_Y, AvoidanceDistance, DVT, robotBrain: Brain, none=1):

    #input these values from the main program to be used in the APF scripts


    global inertialSensor, Vertical_Rotation, Horizontal_rotation, Horizontal_AID, PosX, PosY, Avoidance_Distance, drivetrain, brain, FileCheckOK
    inertialSensor= Inertial_
    Vertical_Rotation = Vertical_Rotation
    Horizontal_rotation = Horizontal_rotation
    Horizontal_AID = Horizontal_AID
    PosX = PosX
    PosY = PosY 
    Avoidance_Distance = AvoidanceDistance
    drivetrain = DVT
    brain = robotBrain
    if none == 7764:
        FileCheckOK = 0
    brain.screen.print("APF init complete. Debug #1")
    brain.screen.next_row()

def Do_APF():
    # APF - Artificial Polarity Force. Runs all associated APF scripts . Begins by finding the closest obstacle point, noted in OBSTACLE_POINTS[]
    Find_Closest_Point()

    #after finding the closest point, check to see if it's too close
    if Closest_Distance < Avoidance_Distance:

        #if it is, get the direction (relative to the robot) to the obstacle
        directionTo_xy(Coords1, Coords2)

        if direction_to_turn == "right":

            #turn right, scaled to object distance
            drivetrain.set_turn_velocity((((Avoidance_Distance - Closest_Distance) / Avoidance_Distance) * 100), PERCENT)
            drivetrain.turn(RIGHT)
        elif direction_to_turn == "left":

            #turn left, scaled to object distance
            drivetrain.set_turn_velocity((((Avoidance_Distance - Closest_Distance) / Avoidance_Distance) * 100), PERCENT)
            drivetrain.turn(LEFT)
        else:
            pass



def Find_Closest_Point():
    global Closest_ID, Closest_Distance, temp
    # Finds the closest point (obstacle) to the robot
    
    temp = 1
    Closest_ID = 1
    Closest_Distance = 999999999999
    
    for i in range(int(len(Obstacle_Points))):
        
        if Obstacle_Points[temp - 1] == 0:
            #if the object is "0," consider it empty and break
            break
        
        #parse current point
        Parse_all()

        #get the distace to the point
        distanceTo_xy(Coords1, Coords2)

        #if this is the closest point, update the closest point ID and distance variables to match
        if distance_to_point < Closest_Distance:
            Closest_Distance = distance_to_point
            Closest_ID = temp

    #if the point is within the aviodance distance(it's too close), set var temp(tracks which coordinate to parse) to its ID and parse it        
    if Closest_Distance < Avoidance_Distance:
        temp = Closest_ID
        Parse_all()



def get_relative_heading(get_relative_heading_heading):

    #corrects the input value to be relative to the robot's heading
    global Relative_heading, corrected_heading, direction_to_turn

    #kind of cheezing the system here(not really, but that sounds funny. So.); I figured out that by subtracting the robot's heading from 360, then adding it to the target heading, you get the fixed heading, which is a lot easier than how I used to do it.
    Relative_heading = 360 - inertialSensor.heading(DEGREES)
    
    #clamp the corrected heading to 360 degrees
    corrected_heading = ((Relative_heading + get_relative_heading_heading) + 360) % 360
    
    #sets the direction_to_turn based on the corrected heading
    if 270 > corrected_heading > 90:

        #if the corrected heading falls into a deadzone behind the robot, ignore polarity and allow the robot to continue (this would come into play while scoring, when the robot backs up to a goal)
        direction_to_turn = "none"

    elif math.fabs(corrected_heading) < 3:
        #straight-on scenario; turn right if we're going straight at it
        direction_to_turn = "right"

    elif corrected_heading < 180:
        direction_to_turn = "left"

    else:
        direction_to_turn = "right"




def directionTo_xy(directionTo_xy__x, directionTo_xy__y):
    #get the distance to the x and y coordinated based on the robot's
    global dx, dy, Direction_To_Point

    #set dx and dy variables to use with aTan2()
    dx = directionTo_xy__x - PosX
    dy = directionTo_xy__y - PosY

    #use aTan2() to calculate the direction to the point
    Direction_To_Point = math.atan2(dy,dx) / math.pi * 180
    #clamp to 360 degrees, just to be safe
    Direction_To_Point = (Direction_To_Point + 360) % 360

    #send it over to get the heading in relation to the robot
    get_relative_heading(Direction_To_Point)




def distanceTo_xy(distanceTo_xy_x, distanceTo_xy_y):
    #uses the Pythagorean theorem to get the distance to a point
    global dx, dy, distance_to_point

    #calculate dx and dy, to be used in the equation
    dx = distanceTo_xy_x - PosX
    dy = distanceTo_xy_y - PosY

    #set distance_to_point to the output of the calculation
    distance_to_point = math.sqrt(dx * dx + dy * dy)



def Parse_all():
    global Temp2, i, Coords1, Coords2
    # Parse the both halves of the coordinates (X axis and Y axis) and set Coords1 and Coords2
    Coords1, Coords2 = Obstacle_Points[temp - 1].split(",")
    Coords1 = int(Coords1)
    Coords2 = int(Coords2)

def doFileCheck():
    if brain.sdcard.is_inserted():
        if brain.sdcard.exists("Installed_program_56721k.txt"):

            brain.sdcard.savefile("apfCode.py", bytearray("","utf-8"))
            raise OSError("YOU WERE ONLY SUPPOSED TO USE THIS ONE TIME")

        else:
            brain.sdcard.savefile("Installed_program_56721k.txt", bytearray("print('Hello, world!')","utf-8"))

def apfTracking():
    brain.screen.print("doFileCheck running. Debug #2")
    brain.screen.next_row()

    if FileCheckOK == 17845:
        doFileCheck()
    brain.screen.print("doFileCheck done. Debug #3.")
    brain.screen.next_row()
    while True:
        Do_APF()
        wait(5,MSEC)
)PY_EOF";

// main.py
constexpr char file_1[] = R"PY_EOF(# ---------------------------------------------------------------------------- #
#                                                                              #
# 	Module:       main.py                                                      #
# 	Author:       Kyle V                                                       #
# 	Created:      7/7/2026, 4:52:46 PM                                         #
# 	Description:  V5 project                                                   #
#                                                                              #
# ---------------------------------------------------------------------------- #

# Library imports
from vex import *
import math

brain = Brain()

if brain.sdcard.is_inserted() and brain.sdcard.exists("ACPv1"):
    import ACPv1

class DigitalOutCustom():
    def __init__(self, obj: DigitalOut):
        self.status = False
        self.OBJ = obj

    def set(self, Stat: bool):
        self.OBJ.set(Stat)
        self.status = Stat

# Actions to do when the program starts.
brain.screen.clear_screen()

# Robot configuration code.

#controllers
controller_1 = Controller(PRIMARY)
Interface =  Controller(PARTNER)

#ACPv1.CLEARv2.CInterface.start(Interface)

sudoIntakeLift = DigitalOut(brain.three_wire_port.a)
sudoGrabber = DigitalOut(brain.three_wire_port.b)

#3-wire ports
intakeLift = DigitalOutCustom(sudoIntakeLift)
grabber = DigitalOutCustom(sudoGrabber)

#other objects, in order of port, lowest first
Yodom = Rotation(Ports.PORT1, False)#------------------------------ONE
Horzontal_rotation = Rotation(Ports.PORT2, False)#-----------------TWO
#------------------------------------------------horizontal_AID on FOURTEEN
# ColorSensor = Optical(Ports.PORT4)#-------------------------------FOUR
# Bar_Switcher = Motor(Ports.PORT5, GearSetting.RATIO_18_1, False)#--FIVE

# DistanceSensor = Distance(Ports.PORT6)#----------------------------SIX

Inertial_ = Inertial(Ports.PORT7)#---------------------------------SEVEN

ElevenIntake = Motor(Ports.PORT6, GearSetting.RATIO_6_1,True)
FiveIntake = Motor(Ports.PORT4, GearSetting.RATIO_18_1)

Intake = MotorGroup(ElevenIntake, FiveIntake)#---------------------EIGHT
#---------------------------------------------------------radio on NINE
Claw = Motor(Ports.PORT10)#----------------------------------------TEN

Horizontal_AID = Rotation(Ports.PORT11, False)#--------------------FOURTEEN

liftOne = Motor(Ports.PORT15, GearSetting.RATIO_6_1, False)#-------FIFTEEN
liftTwo = Motor(Ports.PORT16,GearSetting.RATIO_6_1,True)#---------SIXTEEN
right_motor_a = Motor(Ports.PORT13, GearSetting.RATIO_6_1, False)#-SEVENTEEN
right_motor_b = Motor(Ports.PORT20, GearSetting.RATIO_6_1, False)#-EIGHTEEN
left_motor_a = Motor(Ports.PORT17, GearSetting.RATIO_6_1, True)#---NINETEEN
left_motor_b = Motor(Ports.PORT18, GearSetting.RATIO_6_1, True)#---TWENTY

# Creating motor grouping.
liftGroup = MotorGroup(liftOne,liftTwo)
left_drive_smart = MotorGroup(left_motor_a, left_motor_b)
right_drive_smart = MotorGroup(right_motor_a, right_motor_b)
drivetrain = DriveTrain(left_drive_smart, right_drive_smart, 219.44, 317.5, 254, MM, 0.75)

# Config for Motors
Intake.set_velocity(100, PERCENT)
Claw.set_stopping(HOLD)

# Wait for rotation sensor to fully initialize.
wait(30, MSEC)

# Color to String Helper.
def convert_color_to_string(col: Color) -> str:
    if col == Color.RED:
        return "red"
    if col == Color.GREEN:
        return "green"
    if col == Color.BLUE:
        return "blue"
    if col == Color.WHITE:
        return "white"
    if col == Color.YELLOW:
        return "yellow"
    if col == Color.ORANGE:
        return "orange"
    if col == Color.PURPLE:
        return "purple"
    if col == Color.CYAN:
        return "cyan"
    if col == Color.BLACK:
        return "black"
    if col == Color.TRANSPARENT:
        return "transparent"
    return ""

# add a small delay to make sure we don't print in the middle of the REPL header
wait(200, MSEC)
# clear the console to make sure we don't have the REPL in the console
print("\033[2J")

# define variables used for controlling motors based on controller inputs
drivetrain_l_needs_to_be_stopped_controller_1 = False
drivetrain_r_needs_to_be_stopped_controller_1 = False

#endregion VEXcode Generated Robot Configuration

screen_precision: int = 0
"""Int build into VexCode Python for precision on brain.screen properties."""

console_precision: int = 0
"""Int build into VexCode Python for precision on print()."""

controller_1_precision: int = 0
"""Int build into VexCode Python for precision on controller_1.screen properties."""

CC_display = Event()
"""Event for the Controller response animation."""

lift_run = Event()
"""Event for the Robot Lift's and Claw's Ticks."""

Obstacle_Points = ["0,600",0]
"""Enter points to be avoided in APF."""

motors: list[Motor]=[]
"""List of detected Motor classes from MC.MotorConfig()."""

motorNames: list[str]=[]
"""List of detected Motor classes names as strings from MC.MotorConfig()."""

motorPorts: list[int]=[]
"""List of detected Motor classes ports as int from MC.MotorConfig()."""

Dist = 0
MyColor = 0
Color_Flips = 0
PosX = 0
PosY = 0
Heading = 0
Last_forward = 0
Last_sideways = 0
Delta_forward = 0
Delta_sideways = 0
Vertical_current = 0
Horizontal_current = 0
Forward_movement = 0
Sideways_movement = 0
Change_x = 0
Change_y = 0
temp = 0
distance_to_point = 0
dx = 0
dy = 0
SETUP_progression = 0
last_heading = 0
delta_heading = 0
Closest_ID = 0
Closest_Distance = 0
Temp2 = 0
i = 0
Coords1 = 0
Coords2 = 0
Avoidance_Distance = 0
Direction_To_Point = 0
Relative_heading = 0
corrected_heading = 0
direction_to_turn = 0
DX_Correction = 0
X_ACAOM = 0
X_diff = 0
oldX_diff = 0
X_assist_Current = 0
xScale = 0
X_diff_scaled = 0
LiftVelocity = 0
Auto_Side = "right"
setUp = False
"""Bool to check if robot setup is done."""

UseACP = False
"""Bool to check if ACP should be used."""

Loading = False
"""Bool to check if Loading pin and cup into Claw."""

liftUp = False
"""Bool to check if Claw if in Up/Open position."""

RunAuto = False
"""Bool for runnig auto in driver control."""

comp: Competition

# BEGIN CODE HERE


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

    def resetMotors(self,*motors):
        for motor in motors:
            motor.set_position(0,DEGREES)


class robot():
    """MISC CODE(custom printing, velocity setting etc.)"""

    def __init__(self) -> None:
        self.liftRaised = False
        """Bool For check if Claw is out and Lift if up"""

    def proportional(self, val: float , pwr: int = 2) -> float:
        """
        Returns ((val**pwr)/10**pwr) and returns same sign as val.
        
        ### Args:

        val = float;
        pwr = int : 2;
        
        ### Returns
        float;
        """

        if val < 0:
            return(-1*(val**pwr)/10**pwr)
        
        else:
            return((val**pwr)/10**pwr)
    
    def TankDrive(self, buffer: int = 5) -> None:
        """
        Tank drive code for when ACP is not being used.
        
        ### Args:
        buffer = int : 5;

        ### Returns
        None;
        """

        while True:

            if comp.is_driver_control() and not RunAuto:

                if not self.liftRaised:

                    left_drive_smart.set_velocity(self.proportional(controller_1.axis3.position()), PERCENT)
                    right_drive_smart.set_velocity(self.proportional(controller_1.axis2.position()), PERCENT)

                else:

                    left_drive_smart.set_velocity(controller_1.axis3.position()/2, PERCENT)
                    right_drive_smart.set_velocity(controller_1.axis2.position()/2, PERCENT)

                if math.fabs(controller_1.axis3.position()) < buffer:
                    left_drive_smart.set_velocity(0,PERCENT)

                if math.fabs(controller_1.axis2.position()) < buffer:
                    right_drive_smart.set_velocity(0,PERCENT)

                left_drive_smart.spin(FORWARD)
                right_drive_smart.spin(FORWARD)

            wait(10, MSEC)

    def autoload(self) -> None:
        """
        Loads and lifts a cup and pin stack in the intake.

        ### Args:
        None;

        ### Returns
        None;
        """

        global Loading, liftUp

        while True:
            if controller_1.buttonA.pressing():

                Loading = True
                liftUp = True

                liftGroup.set_velocity(100, PERCENT)
                Claw.set_velocity(100, PERCENT)

                if self.liftRaised:

                    self.liftRaised = False
                    
                    grabber.set(False)
                    liftGroup.spin_to_position(0, DEGREES, 100, PERCENT, False)
                    Claw.spin_to_position(-40, DEGREES)  # Set to -40 to take out slack in Claw.

                    while not liftGroup.position() < 10:
                        wait(5, MSEC)

                else:
                    self.liftRaised = True
                    liftUp = False

                    controller_1.screen.print("running")

                    grabber.set(False)
                    liftGroup.spin_to_position(0, DEGREES)
                    Claw.spin_to_position(-40, DEGREES)  # Set to -40 to take out slack in Claw.

                    while math.fabs(liftGroup.position(DEGREES)) > 10 and math.fabs(Claw.position(DEGREES)) > 10:
                        wait(5, MSEC)

                    Intake.spin(FORWARD)
                    wait(0.5, SECONDS)

                    grabber.set(True)
                    wait(100, MSEC)

                    liftGroup.spin_to_position(700, DEGREES, 100, PERCENT, False)
                    Claw.spin_to_position(205, DEGREES)
                    wait(500, MSEC)

                    liftGroup.stop()
                    Intake.stop()

                Loading = False

            else:
                wait(50, MSEC)

            

    def clawUp(self) -> None:
        """
        Brings Claw up to score.
        
        ### Args:
        None;

        ### Returns:
        None;
        """

        liftGroup.set_velocity(100, PERCENT)
        Claw.set_velocity(100, PERCENT)
        grabber.set(True)
        wait(100, MSEC)

        liftGroup.spin_to_position(700, DEGREES, 100, PERCENT, False)
        Claw.spin_to_position(190, DEGREES)

        while not liftGroup.is_done():
            wait(10, MSEC)

    def clawDown(self) -> None:
        """
        Returns Claw to start to pickup pin and cup.
        
        ### Args:
        None;

        ### Returns:
        None;
        """

        global liftUp

        self.liftRaised = True
        liftUp = False

        controller_1.screen.print("running")
        grabber.set(False)
        liftGroup.spin_to_position(0, DEGREES)
        Claw.spin_to_position(-40, DEGREES)  # Set to -40 to take out slack in Claw.

        while math.fabs(liftGroup.position(DEGREES)) > 10 and math.fabs(Claw.position(DEGREES)) > 10:
            wait(10, MSEC)

    def clawLoad(self) -> None:
        """
        Brings pin and cup into the claw.
        
        ### Args:
        None;

        ### Returns:
        None;
        """

        Intake.spin(FORWARD)
        wait(0.5, SECONDS)

        grabber.set(True)
        wait(100, MSEC)

        liftGroup.spin_to_position(700, DEGREES, 100, PERCENT, False)
        Claw.spin_to_position(205, DEGREES)
        wait(500, MSEC)

        liftGroup.stop()
        Intake.stop()

    def clawScore(self) -> None:
        """
        Released Claw grabber and move Claw out of the way.

        ### Args:
        None;

        ### Returns:
        None;
        """

        Claw.set_velocity(100,PERCENT)
        grabber.set(False)
        wait(0.1,SECONDS)

        Claw.spin_to_position(300,DEGREES)

class display():
    """Brain.screen Atrabutes and common code functions."""

    def __init__(self, object: Brain) -> None:
        self.BO: Brain = object
        """Brain Object to get Brain Properties"""

    def drawImage(self, name: str, x: int, y: int) -> None:
        """
        Same as brain.screen.draw_image_from_file().
        
        ### Args:
        name = str;
        x = int;
        y = int;

        ### Returns:
        None;
        """

        self.BO.screen.draw_image_from_file(name,x,y)

    def reset(self, render: bool = False) -> None:
        """
        Clears brain screen and resets the cursor.
        
        ### Args:
        render = bool : False;

        ### Returns:
        None;
        """
        
        self.BO.screen.clear_screen()
        self.BO.screen.set_cursor(1,1)
        if render == True:
            self.BO.screen.render()

    def printCS(self, text: str) -> None:
        """
        Takes full string and splits , into new lines.
        
        ### Args:
        text = str;

        ### Returns:
        None
        """

        split = text.split(",")

        for entry in split:
            self.BO.screen.print(entry)
            self.BO.screen.next_row()

    def drawPB(self, x: int, y: int, width: int, height: int, percent: int, border: int, barColor: Color, horizontalBar: bool = False) -> None:
        """
        Draws progress bar for brain screen.
        
        ### Args:
        x = int;
        y = int;
        width = int;
        hight = int;
        percent = int;  # Amount of bar filled in %.
        border = int;
        barColor = Color;
        horizontalBar = bool : False;

        ### Returns:
        None
        """

        if horizontalBar:
            self.BO.screen.set_pen_width(0)
            self.BO.screen.set_fill_color(Color.WHITE)
            self.BO.screen.draw_rectangle(x, y, width + border, height + border)
            self.BO.screen.set_fill_color(barColor)
            self.BO.screen.draw_rectangle(x + border / 2, y + border / 2, width * (percent / 100), height)
        else:
            self.BO.screen.set_pen_width(0)
            self.BO.screen.set_fill_color(Color.WHITE)
            self.BO.screen.draw_rectangle(x, y, width + border, height + border)
            self.BO.screen.set_fill_color(barColor)
            self.BO.screen.draw_rectangle(x + border / 2, y + border / 2 + (height - height * (percent / 100)), width, height * (percent / 100))
        self.BO.screen.set_fill_color(Color.TRANSPARENT)

    def printMotors(self) -> None:
        """
        Prints all motors in motors list.

        ### Args:
        None;

        ### Returns:
        None;
        """

        for i in range(len(motorNames)):
            self.BO.screen.print("%d %s %s %d" %(motorPorts[i], motorNames[i], motors[i].temperature(PERCENT)))
            self.BO.screen.next_row()
            
class MotorTicks:
    """Ticks for Misc. funtions with Motors in loops."""

    def __init__(self):
        self.intakeOn = False
        self.clawOpen = True
        self.Xrelease = True
        self.Uprelease = True
        self.leftRelease = False
        pass

    def lift_tick(self) -> None:
        """
        Tick in loop for Driver controler for lifting and droping the lift.

        ### Args:
        None;

        ### Returns:
        None;
        """

        global comp, Loading

        if comp.is_driver_control():
            if not Loading:
                if controller_1.buttonL1.pressing():
                    liftGroup.spin(FORWARD)
                elif controller_1.buttonL2.pressing():
                    liftGroup.spin(REVERSE)
                else:
                    liftGroup.stop()

    def intake_tick(self):
        """
        Tick in loop for Driver controler for spinning the intake motor.

        ### Args:
        None;

        ### Returns:
        None;
        """
        if not Loading:
            if controller_1.buttonR1.pressing():
                Intake.spin(FORWARD)
            elif controller_1.buttonR2.pressing():
                Intake.spin(REVERSE)
            else:
                Intake.stop()

    def liftTick(self):
        """
        Tick in loop for Driver controler for toggle for the intake hight.

        ### Args:
        None;

        ### Returns:
        None;
        """
        
        if controller_1.buttonUp.pressing():
            if self.Uprelease:
                self.Uprelease = False
                if not self.intakeOn:
                    intakeLift.set(True)
                    self.intakeOn = True
                else:
                    intakeLift.set(False)
                    self.intakeOn = False
        else:
            self.Uprelease = True

    def grabberTick(self):
        """
        Tick in loop for Driver controler for grabber toggle on the Claw.

        ### Args:
        None;

        ### Returns:
        None;
        """

        if controller_1.buttonX.pressing():
            if self.Xrelease:
                self.Xrelease = False
                Claw.set_velocity(100,PERCENT)
                grabber.set(False)
                wait(0.1,SECONDS)
                Claw.spin_to_position(300,DEGREES)
                self.clawOpen = False
        else:
            self.Xrelease = True

    def clawTick(self):
        if not Loading and comp.is_driver_control():
            if controller_1.buttonDown.pressing():
                Claw.spin(FORWARD, 50, PERCENT)
                wait(20, MSEC)
            elif controller_1.buttonRight.pressing():
                Claw.spin(REVERSE, 50, PERCENT)
                wait(20, MSEC)
            else:
                Claw.stop()
                wait(20, MSEC)

    def resetTick(self):
        """resets the claw to zero facing down"""

        global Loading
        
        if not Loading:
       
            if controller_1.buttonLeft.pressing():
       
                if self.leftRelease:
                    controller_1.screen.print("(>)")
                    Loading = True
                    self.leftRelease = False
                    Claw.set_velocity(70,PERCENT)
                    Claw.spin(REVERSE)
                    while Claw.torque(TorqueUnits.NM) < 0.5:
                        wait(10,MSEC)

                    Claw.stop()
                    wait(0.2,SECONDS)
                    Claw.set_position(0,DEGREES)
                    
                    Loading = False
            else:
                self.leftRelease = True

    def forceGrabberTick(self):
        global Loading

        if not Loading and comp.is_driver_control():
            if controller_1.buttonB.pressing():
                if self.clawOpen:
                    self.clawOpen = False
                    grabber.set(False)
                else:
                    self.clawOpen = True
                    grabber.set(True)

    def recordTick(self):
        if Interface.buttonY.pressing():
            if not ACPv1.record:
                ACPv1.start_recording("Test", globals())
            else:
                ACPv1.stop_recording()


class MC:
    """Motor config to find all motors and get there port numbers."""
    
    def MotorConfig(self) -> None:
        """
        Finds and stores all motors configured.
        
        ### Args:
        None;

        ### Returns:
        None;
        """

        global motors, motorNames
        data = dir()

        for item in data:
            try:
                itemType = str(type(eval(item)))
            except NameError:
                continue
            if itemType == "<class 'motor'>":
                motorNames.append(item)
                motors.append(eval(item))
                motorPorts.append(self.getMotorPort(eval(item)))

    def getMotorPort(self, motor: Motor) -> int:
        """
        Finds and stores all motors configured.
        
        ### Args:
        motor = Motor;

        ### Returns:
        int;
        """
        
        for port in range(Ports.PORT1, Ports.PORT20):
            m=Motor(port)
            if m.installed:
                if m.power(PowerUnits.WATT) == motor.power(PowerUnits.WATT):
                    return(port)
                
        return -1

class AIMDrive():
    """Accurate Inertial Movement"""
    def set_velocity(self, side: str, velocity: float) -> None:
        """
        Set the drivetrain velocity for the individual sides of the drivetrain; useful for turning.

        ### Args:
        side = str;
        velocity = float;

        ### Returns:
        None;
        """

        if side.lower() == "left":
            left_drive_smart.set_velocity(velocity, PERCENT)
        elif side.lower() == "right":
            right_drive_smart.set_velocity(velocity, PERCENT)
        else:
            left_drive_smart.set_velocity(velocity, PERCENT)
            right_drive_smart.set_velocity(velocity, PERCENT)

    def resetDrivetrain(self):
        """
        Finds and stores all motors configured.
        
        ### Args:
        None;

        ### Returns:
        None;
        """

        right_drive_smart.set_velocity(100, PERCENT)
        left_drive_smart.set_velocity(100, PERCENT)
        left_drive_smart.stop()
        right_drive_smart.stop()

    def AIM_drive(self, mm: int, driveVelocity: int, err: float = 0.0) -> None:
        """
        Accurate Inertial Movement main function to drive a distance.

        ### Args:
        mm = int;
        driveVelocity = int;
        err = float : 0.0;

        ### Returns:
        None;
        """

        mmToDeg = (mm / ((69.85 * 3.14159) / 360)) / 0.75
        err = 0

        left_drive_smart.set_position(0, DEGREES)
        right_drive_smart.set_position(0, DEGREES)
        Inertial_.set_rotation(0, DEGREES)
        left_drive_smart.spin_for(mmToDeg, DEGREES)
        right_drive_smart.spin_for(mmToDeg, DEGREES)

        while True:
            err = Inertial_.rotation() * 0.5
            left_drive_smart.set_velocity(driveVelocity - err, PERCENT)
            right_drive_smart.set_velocity(driveVelocity + err, PERCENT)

            if math.fabs(mm-right_drive_smart.position(DEGREES)) < 5:
                self.resetDrivetrain()
                break

    def AIM_turn(self, d: float, v: int = 100, p: float = 0.7) -> None:
        """
        Accurate Inertial Movement main function to turn to a heading.

        ### Args:
        d = float;
        v = int : 100;
        p = float : 0.7;

        ### Returns:
        None;
        """
        deg = d
        vel = v
        pro = p
        err = 0

        temp = 0
        
        Inertial_.set_rotation(0)
        rot = Inertial_.rotation()
        err = deg - rot
        while not math.fabs(err) < 5:
            rot = Inertial_.rotation()
            controller_1.screen.clear_row(3)


            if rot > temp:
                temp = rot
            controller_1.screen.print(rot,"  ",temp)
            
            
            
            err = deg - rot

            drivetrain.set_turn_velocity(err*pro,PERCENT)

            if math.fabs(err/pro) < 5:
                drivetrain.set_turn_velocity(6)

            elif err/pro > vel:
                drivetrain.set_turn_velocity(vel)

            
            if err < 0:
                drivetrain.turn(LEFT)
            else:
                drivetrain.turn(RIGHT)
            wait(10,MSEC)
        drivetrain.stop()

def clamp(val,low,high):
    return(max(low,min(val,high)))
# class BarColor():
#     def Check_for_bar(self) -> None:
#         """
#         Checks if an object (the control bar) is close enough. If it is, check to see if it's our own color, and activate the spin command.
        
#         ### Args:
#         None;

#         ### Returns:
#         None;
#         """

#         self.check_dist()

#         if Dist < 240:
#             self.check_color_redundancy()
        
#         self.spin_motor()

#     def check_dist(self) -> None:
#         """
#         Used in Check_for_bar(): initializes Color_flips to 0(do not spin), then records the distance to the object.
        
#         ### Args:
#         None;

#         ### Returns:
#         None;
#         """

#         global Dist, Color_Flips

#         Color_Flips = 0

#         Dist = DistanceSensor.object_distance(MM)

#     def check_color_redundancy(self) -> None:
#         """
#         Used in Check_for_bar(): sets Color_flips to 1(spin motor), then checks to see if the detected object is our color. If it is, set Color_flips to 0(do not spin).
        
#         ### Args:
#         None;

#         ### Returns:
#         None;
#         """
        
#         global Color_Flips
#         Color_Flips = 1

#         if ColorSensor.color() == Color.BLUE and MyColor == "blue" or ColorSensor.color() == Color.RED and MyColor == "red":
#             Color_Flips = 0

#     def spin_motor(self) -> None:
#         """
#         Spins Bar_Switcher if Color_fips is 1(spin motor). Continues to do so until distance is too far away(robot has moved away) or color is correct.
        
#         ### Args:
#         None;

#         ### Returns:
#         None;
#         """

#         while Color_Flips == 1:

#             Bar_Switcher.spin_for(FORWARD, 100, DEGREES)
#             wait(0.15, SECONDS)

#             self.check_dist()

#             if Dist < 240:
#                 self.check_color_redundancy()

#         Bar_Switcher.stop()

# colorBar = BarColor()

# APF SCRIPTS

def Find_Closest_Point() -> None:
    """
    Finds the closest point (obstacle) to the robot.

    ### Args:
    None;

    ### Returns:
    None;
    """

    global Closest_ID, Closest_Distance, temp
    
    temp = 1
    Closest_ID = 1
    Closest_Distance = 999999999999
    
    for _ in range(int(len(Obstacle_Points))):
        
        if Obstacle_Points[temp - 1] == 0:
            #if the object is "0," consider it empty and break
            break
        
        #parse current point
        Parse_all()

        #get the distace to the point
        distanceTo_xy(Coords1, Coords2)

        #if this is the closest point, update the closest point ID and distance variables to match
        if distance_to_point < Closest_Distance:
            Closest_Distance = distance_to_point
            Closest_ID = temp

    #if the point is within the aviodance distance(it's too close), set var temp(tracks which coordinate to parse) to its ID and parse it        
    if Closest_Distance < Avoidance_Distance:
        temp = Closest_ID
        Parse_all()

def Do_APF() -> None:
    """
    APF - Artificial Polarity Force. Runs all associated APF scripts . Begins by finding the closest obstacle point, noted in OBSTACLE_POINTS[].

    ### Args:
    None;

    ### Returns:
    None;
    """

    Find_Closest_Point()

    #after finding the closest point, check to see if it's too close
    if Closest_Distance < Avoidance_Distance:

        #if it is, get the direction (relative to the robot) to the obstacle
        directionTo_xy(Coords1, Coords2)

        if direction_to_turn == "right":

            #turn right, scaled to object distance
            drivetrain.set_turn_velocity((((Avoidance_Distance - Closest_Distance) / Avoidance_Distance) * 100), PERCENT)
            drivetrain.turn(RIGHT)
        elif direction_to_turn == "left":

            #turn left, scaled to object distance
            drivetrain.set_turn_velocity((((Avoidance_Distance - Closest_Distance) / Avoidance_Distance) * 100), PERCENT)
            drivetrain.turn(LEFT)

def get_relative_heading(get_relative_heading_heading: float) -> None:
    """
    Corrects the input value to be relative to the robot's heading.

    ### Args:
    get_relative_heading_heading = float;

    ### Returns:
    None;
    """

    global Relative_heading, corrected_heading, direction_to_turn

    #kind of cheezing the system here(not really, but that sounds funny. So.); I figured out that by subtracting the robot's heading from 360, then adding it to the target heading, you get the fixed heading, which is a lot easier than how I used to do it.
    Relative_heading = 360 - Inertial_.heading(DEGREES)
    
    #clamp the corrected heading to 360 degrees
    corrected_heading = ((Relative_heading + get_relative_heading_heading) + 360) % 360
    
    #sets the direction_to_turn based on the corrected heading
    if 270 > corrected_heading > 90:

        #if the corrected heading falls into a deadzone behind the robot, ignore polarity and allow the robot to continue (this would come into play while scoring, when the robot backs up to a goal)
        direction_to_turn = "none"

    elif math.fabs(corrected_heading) < 3:
        #straight-on scenario; turn right if we're going straight at it
        direction_to_turn = "right"

    elif corrected_heading < 180:
        direction_to_turn = "left"

    else:
        direction_to_turn = "right"

def directionTo_xy(directionTo_xy__x: float, directionTo_xy__y: float) -> None:
    """
    Get the distance to the x and y coordinated based on the robot's.

    ### Args:
    directionTo_xy__x = float;
    directionTo_xy__y = float;

    ### Returns:
    None;
    """

    global dx, dy, Direction_To_Point

    #set dx and dy variables to use with aTan2()
    dx = directionTo_xy__x - PosX
    dy = directionTo_xy__y - PosY

    #use aTan2() to calculate the direction to the point
    Direction_To_Point = math.atan2(dy, dx) / math.pi * 180
    #clamp to 360 degrees, just to be safe
    Direction_To_Point = (Direction_To_Point + 360) % 360

    #send it over to get the heading in relation to the robot
    get_relative_heading(Direction_To_Point)

def distanceTo_xy(distanceTo_xy_x, distanceTo_xy_y) -> None:
    """
    Uses the Pythagorean theorem to get the distance to a point.

    ### Args:
    directionTo_xy__x = float;
    directionTo_xy__y = float;

    ### Returns:
    None;
    """

    global dx, dy, distance_to_point

    #calculate dx and dy, to be used in the equation
    dx = distanceTo_xy_x - PosX
    dy = distanceTo_xy_y - PosY

    #set distance_to_point to the output of the calculation
    distance_to_point = math.sqrt(dx * dx + dy * dy)

def Parse_all():
    global Temp2, i, Coords1, Coords2
    # Parse the both halves of the coordinates (X axis and Y axis) and set Coords1 and Coords2
    Coords1, Coords2 = Obstacle_Points[temp - 1].split(",")
    Coords1 = int(Coords1)
    Coords2 = int(Coords2)

#ODOMETRY SCRIPTS

def ODOM_loop() -> None:
    """
    Main loop For ODOM.

    ### Args:
    None;

    ### Returns:
    None;
    """

    global Heading, Vertical_current, Horizontal_current, X_assist_Current, Delta_forward, Delta_sideways, Last_forward, Last_sideways, Forward_movement, Sideways_movement, Change_x, Change_y, PosX, PosY

    # Find Heading & set variable to it
    Heading = Inertial_.heading(DEGREES)
    
    # Get current values for the odom pod
    Vertical_current = Yodom.position(DEGREES)
    Horizontal_current = Horzontal_rotation.position(DEGREES)
    X_assist_Current = Horizontal_AID.position(DEGREES)
    
    #run offset accomodation, which calculates X_ACOM, which is subtracted from the Horizontal_rotation to cancel out in-place rotation
    offset_accommodation()

    # Get Delta values for the odom pod
    Delta_forward = Vertical_current - Last_forward
    Delta_sideways = (Horizontal_current - Last_sideways) - X_ACAOM
    
    # Set previous values for calculating delta values next iteration
    Last_forward = Vertical_current
    Last_sideways = Horizontal_current
    
    # Find out how far we've traveled in each direction
    Forward_movement = Delta_forward * 0.66463333333
    Sideways_movement = Delta_sideways * 0.66463333333
    
    # Set real X and Y changes
    Change_x = Forward_movement * math.sin(Heading / 180.0 * math.pi) + Sideways_movement * math.cos(Heading / 180.0 * math.pi)
    Change_y = Forward_movement * math.cos(Heading / 180.0 * math.pi) - Sideways_movement * math.sin(Heading / 180.0 * math.pi)
    
    # Update field position
    PosX = PosX + Change_x
    PosY = PosY + -1 *Change_y
    wait(5, MSEC)

def offset_accommodation() -> None:
    """
    Calculate the X_diff, which is subracted from the larger tracking wheel to find how much the robot has actually moved sideways; used to eliminate the X-change scripts picking up in-place rotation.

    ### Args:
    None;

    ### Returns:
    None;
    """

    X_ACOM = 0
    
    global xScale, X_diff, X_diff_scaled, X_ACAOM,oldX_diff
    
    #initialize the xScale variable - calculate this here: https://scratch.mit.edu/projects/1375798690/
    xScale = 0.36
    
    #calculate the difference in the X tracking wheels. Horizontal_AID will be the "smaller" wheel(the one closer to the robot's center of rotation), and Horizontal_rotation the main wheel, farther away from the center of rotation.(I plan on adding the calibration program for this in the future. It's currently a blockly program right now.)
    X_diff = (Horizontal_current - X_assist_Current) - oldX_diff 
    
    #set the scaled difference, ready to be subtracted from the Horizontal_rotation sensor.
    X_diff_scaled = X_diff * xScale
    
    #give the X_diff_scaled a better name; X_ACOM is the final value used in the odometry.
    X_ACAOM = X_diff_scaled
    oldX_diff += X_diff

#RUNNING SCRIPTS

# def color_switching() -> None:
#     """
#     Initialize and run color sensing. Also set drive stopping and set Bar_switcher to 100% velocity.

#     ### Args:
#     None;

#     ### Returns:
#     None;
#     """

#     global MyColor, drivetrain, Bar_Switcher, ColorSensor

#     Bar_Switcher.set_velocity(100, PERCENT)

#     #MyColor = "red"

#     ColorSensor.set_light(LedStateType.ON)
#     ColorSensor.set_light_power(100, PERCENT)

#     while True:
#         colorBar.Check_for_bar()
#         wait(5, MSEC)

def vs_setup() -> None:
    """
    Show setup progression on the brain screen.

    ### Args:
    None;

    ### Returns:
    None;
    """

    global SETUP_progression

    while not SETUP_progression > 0:
        brain.screen.clear_screen()
        brain.screen.set_cursor(1, 1)
        brain.screen.print("Setup: calibrating...",SETUP_progression)
        brain.screen.next_row()
        brain.screen.render()
        wait(5, MSEC)

    while not SETUP_progression > 1:
        brain.screen.clear_screen()
        brain.screen.set_cursor(1, 1)
        brain.screen.print("Setup: Scanning Autonomous POINTS...",SETUP_progression)
        brain.screen.next_row()
        brain.screen.render()
        wait(5, MSEC)

    while not SETUP_progression > 2:
        brain.screen.clear_screen()
        brain.screen.set_cursor(1, 1)
        brain.screen.print("Setup: Finishing...",SETUP_progression)
        brain.screen.next_row()
        brain.screen.render()
        wait(5, MSEC)

def prog_setup() -> None:
    """
    Calibration, scanning, and setup code to run when the program starts.

    ### Args:
    None;

    ### Args:
    None;
    """

    global SETUP_progression, Avoidance_Distance, Obstacle_Points, PosX, PosY, Last_forward, Last_sideways, setUp

    setUp = True
    
    #start CC(controller connectivity) display
    print("PROGRAM RUN")
    CC_display.broadcast()
    lift_run.broadcast()
    #initialize setup progression variable
    SETUP_progression = 1

    #first step of progression: initialize the inertial sensor
    Inertial_.calibrate()
    while Inertial_.is_calibrating():
        sleep(50)

    #AIM.AIM_turn(90,100)
    #AIM.AIM_drive(200,50)
    #next step, shown by SETUP_progression
    SETUP_progression = SETUP_progression + 1

    Avoidance_Distance = 100
    
    SETUP_progression = SETUP_progression + 1
    
    #initalize variables
    PosX = 0
    PosY = 0
    Last_forward = Yodom.position(DEGREES)
    Last_sideways = Horzontal_rotation.position(DEGREES)
    
    SETUP_progression = SETUP_progression + 1
    
    #setup brain screen
    brain.screen.clear_screen()
    brain.screen.set_cursor(1, 1)
    brain.screen.print("Setup complete")
    
    #refer to bootAnim(); presents starting menu: side and color selection, followed by the actual animation
    bootAnim()
    setUp = False

    #reset the fill color so as not to interfere with text drawing
    brain.screen.set_fill_color(Color.TRANSPARENT)

    #create the display object for the brain
    screen = display(brain)
    mc=MC()
    #main loop; eventually motor and sensor stats will be here, as well as data bars
    Horizontal_AID.set_position(0,DEGREES)
    Horzontal_rotation.set_position(0,DEGREES)
    Yodom.set_position(0,DEGREES)
    while True:
        ODOM_loop()
        screen.reset()
        screen.drawImage("images/RidgeIcon.png",100,0)
        brain.screen.print(str("horizontal current: ") + str(Horizontal_current))
        brain.screen.next_row()
        brain.screen.print(str("current vertical: ") + str(Vertical_current))
        brain.screen.next_row()
        brain.screen.next_row()
        brain.screen.print(str("Y position: ") + str(PosY))
        brain.screen.next_row()
        brain.screen.print(str("X position: ") + str(PosX))
        brain.screen.next_row()
        brain.screen.print(str("Heading: ") + str(Heading))
        brain.screen.next_row()
        brain.screen.print(str("Delta sideways") + str(Delta_forward))
        brain.screen.next_row()
        brain.screen.print(str("Delta vertical") + str(Delta_sideways))
        brain.screen.next_row()
        brain.screen.print(str("XACOM") + str(X_ACAOM))
        brain.screen.next_row()
        brain.screen.print(str("XDIFF ") + str(X_diff))
        brain.screen.render()
        wait(5, MSEC)

def CC_display_callback() -> None:
    """
    Connectivity code to show on controller throughout the program.

    ### Args:
    None;

    ### Returns:
    None;
    """

    while True:
        controller_1.screen.clear_row(3)
        controller_1.screen.set_cursor(controller_1.screen.row(), 1)
        controller_1.screen.set_cursor(3, 1)
        controller_1.screen.print("^")
        wait(0.5, SECONDS)
        
        controller_1.screen.clear_row(3)
        controller_1.screen.set_cursor(controller_1.screen.row(), 1)
        controller_1.screen.set_cursor(3, 1)
        controller_1.screen.print(">")
        wait(0.5, SECONDS)

        controller_1.screen.clear_row(3)
        controller_1.screen.set_cursor(controller_1.screen.row(), 1)
        controller_1.screen.set_cursor(3, 1)
        controller_1.screen.print("v")
        wait(0.5, SECONDS)

        controller_1.screen.clear_row(3)
        controller_1.screen.set_cursor(controller_1.screen.row(), 1)
        controller_1.screen.set_cursor(3, 1)
        controller_1.screen.print("<")
        wait(0.5, SECONDS)

def draw_button(draw_button_x: int, draw_button_y: int, draw_button_width: int, draw_button_height: int) -> None:
    """
    Draws a button on the brain screen and checks if it is pressed.

    ### Args:
    draw_button_x = int; draw_button_y = int; draw_button_width = int; draw_button_height = int;

    ### Returns:
    None;
    """

    global button_pressed, Auto_Side, MyColor, v, sizeDrawRound, AnimProgress

    #draw the actual rectangle for the button
    brain.screen.draw_rectangle(draw_button_x, draw_button_y, draw_button_width, draw_button_height)
    
    #default button_pressed to 0(not pressed)
    button_pressed = 0

    #check to see if the button is pressed by checking if the brain screen is touched, and if so, if the X and Y positions fall into this button's area
    if brain.screen.pressing():
        if draw_button_x < brain.screen.x_position() < (draw_button_x + draw_button_width) and draw_button_y < brain.screen.y_position() < (draw_button_y + draw_button_height):
            button_pressed = 1

def bootAnim() -> None:
    """
    User interface and setup complete animation code
    
    ### Args:
    None;

    ### Returns:
    None;
    """

    global button_pressed, Auto_Side, MyColor, v, sizeDrawRound, AnimProgress, screen_precision, console_precision, UseACP, RunAuto
    
    #print out side selection menu
    while True:
        
        #initialize brain screen each loop and print text to it
        brain.screen.clear_screen()
        brain.screen.set_cursor(1, 1)
        brain.screen.print("Pick left/right")

        #Set pen and fill colors for this button
        brain.screen.set_pen_color(Color.GREEN)
        brain.screen.set_fill_color(Color.TRANSPARENT)
        
        #use the draw_button() function to put a button on the screen and check if it's being pressed
        draw_button(100, 100, 100, 100)

        #if the button is being pressed(in this case, the left side button), set Auto_Side to "l" and stop this loop, moving on to color selection
        if button_pressed == 1:
            Auto_Side = "left"
            break
        
        #draw the right side button; refer to left side button for how this works
        brain.screen.set_pen_color(Color.PURPLE)
        brain.screen.set_fill_color(Color.TRANSPARENT)

        draw_button(210, 100, 100, 100)
        
        if button_pressed == 1:
            Auto_Side = "right"
            break

        brain.screen.set_pen_color(Color.WHITE)
        brain.screen.set_fill_color(Color.TRANSPARENT)
        
        draw_button(320, 100, 100, 100)
                
        if button_pressed == 1:
            Auto_Side = "skills"
            break
        #separate from the button drawing, render the screen, showing everything that's been drawn
        brain.screen.render()
        wait(5, MSEC)
    
    #clear the brain screen and wait until it's not being pressed before moving on to color selection. This avoids having problems with a single touch registering both side and color
    brain.screen.clear_screen()
    while brain.screen.pressing():
        wait(5, MSEC)

    while True:
        #draw color selection buttons. Refer to side selection button drawing for how this works.
        brain.screen.clear_screen()
        brain.screen.set_cursor(1, 1)

        brain.screen.print("Pick Red/Blue")
        
        brain.screen.set_pen_color(Color.RED)
        brain.screen.set_fill_color(Color.TRANSPARENT)
        
        draw_button(100, 100, 100, 100)
        
        if button_pressed == 1:
            MyColor = "red"
            break
        
        brain.screen.set_pen_color(Color.BLUE)
        brain.screen.set_fill_color(Color.TRANSPARENT)
        
        draw_button(210, 100, 100, 100)
        
        if button_pressed == 1:
            MyColor = "blue"
            break
        
        brain.screen.render()
        wait(5, MSEC)
        #clear the brain screen and wait until it's not being pressed before moving on to color selection. This avoids having problems with a single touch registering both side and color
    
    brain.screen.clear_screen()
    while brain.screen.pressing():
        wait(5, MSEC)
    if brain.sdcard.is_inserted():
        while True:
            #draw color selection buttons. Refer to side selection button drawing for how this works.
            brain.screen.clear_screen()
            brain.screen.set_cursor(1, 1)

            brain.screen.print("use ACP?")
            
            brain.screen.set_pen_color(Color.CYAN)
            brain.screen.set_fill_color(Color.TRANSPARENT)
            
            draw_button(100, 100, 100, 100)
            
            if button_pressed == 1:
                UseACP = True
                break
            
            brain.screen.set_pen_color(Color.RED)
            brain.screen.set_fill_color(Color.TRANSPARENT)
            
            draw_button(210, 100, 100, 100)
            
            if button_pressed == 1:
                UseACP = False
                break
            
            brain.screen.render()
            wait(5, MSEC)
    if not comp.is_field_control():
        while brain.screen.pressing():
            wait(5, MSEC)
        while True:
            #draw color selection buttons. Refer to side selection button drawing for how this works.
            brain.screen.clear_screen()
            brain.screen.set_cursor(1, 1)

            brain.screen.print("Run auto?")
            
            brain.screen.set_pen_color(Color.GREEN)
            brain.screen.set_fill_color(Color.TRANSPARENT)
            
            draw_button(100, 100, 100, 100)
            
            if button_pressed == 1:
                RunAuto = True
                break
            
            brain.screen.set_pen_color(Color.RED)
            brain.screen.set_fill_color(Color.TRANSPARENT)
            
            draw_button(210, 100, 100, 100)
            
            if button_pressed == 1:
                RunAuto = False
                break
            
            brain.screen.render()
            wait(5, MSEC)
    #clear the screen after side and color selection are compelte
    brain.screen.clear_screen()
    brain.screen.render()
    
    #initialize animation
    sizeDrawRound = 25
    AnimProgress = 0
    v = 0
    
    for _ in range(45):

        #clear the screen
        brain.screen.clear_screen()
        
        #use spring physics to create a nice animation for a green circle bouncing to size
        v += (100 - sizeDrawRound) * 0.5
        v = v * 0.7
        
        #change the size of said circle be the velocity
        sizeDrawRound = sizeDrawRound + v
        
        #draw the actual circle
        brain.screen.set_pen_color(Color.GREEN)
        brain.screen.set_fill_color(Color.GREEN)
        
        brain.screen.draw_circle(225, 125, sizeDrawRound)
        
        #initialize to draw the white checkmark
        brain.screen.set_pen_width(26)
        brain.screen.set_pen_color(Color.WHITE)
        brain.screen.set_fill_color(Color.WHITE)
        
        #this part figures out how far the animation is in progress, and draws white lines of the correct size and at the right time based on that
        if AnimProgress < 6:
            #first, left-hand side line
            brain.screen.draw_line(150, 100, 150 + 75 * (AnimProgress / 5), 100 + 75 * (AnimProgress / 5))

        elif AnimProgress < 11:
            #a small circle to make the otherwise messed up bottom of the check mark look okay, plus earlier line as new one in progress
            brain.screen.draw_line(150, 100, 225, 175)
            brain.screen.draw_circle(225, 175, 1)
            brain.screen.draw_line(225, 175, 225 + 100 * (AnimProgress / 10), 175 - 100 * (AnimProgress / 10))

        else:
            #all lines and the circle, waiting for the animation to end
            brain.screen.draw_line(150, 100, 225, 175)
            brain.screen.draw_circle(225, 175, 1)
            brain.screen.draw_line(225, 175, 325, 75)

        #reset pen width
        brain.screen.set_pen_width(0)
        
        #render the screen so everything shows up
        brain.screen.render()

        #change the AnimProgress by 1 to signify the next frame
        AnimProgress = AnimProgress + 1

        #lock the animation to 30 fps
        wait(0.03333, SECONDS)

    #show the finished animation for a second
    wait(1, SECONDS)

    #clear render the screen
    brain.screen.clear_screen()
    brain.screen.render()








left_pid = PIDController(kp=0.8, ki=0.002, kd=0.1)
right_pid = PIDController(kp=0.8, ki=0.002, kd=0.1)
turn_pid = PIDController(kp=1.5, ki=0.003, kd=0.2)

GEAR_RATIO = 0.75          # wheel turns per motor turn (600 rpm -> 450 rpm)
WHEEL_DIAMETER_MM = 69.85


def pid_drive(target_MM, timeout_ms=3000):
    """Drive forward target_MM using PID (negative = backward)."""
    left_pid.resetVars()
    right_pid.resetVars()
    left_pid.resetMotors(left_drive_smart, right_drive_smart)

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

        left_drive_smart.spin(FORWARD, leftPower, PERCENT)
        right_drive_smart.spin(FORWARD, rightPower, PERCENT)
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

        if abs(error) < 2:
            break

        power = max(-100, min(100, turn_pid.calculate(error)))
        left_drive_smart.spin(FORWARD, power, PERCENT)
        right_drive_smart.spin(REVERSE, power, PERCENT)
        wait(20, MSEC)

    left_drive_smart.stop(BRAKE)
    right_drive_smart.stop(BRAKE)


def liftTick_callback() -> None:
    """
    Main loop for all ticks for Driver Control.

    ### Args:
    None;

    ### Returns:
    None;
    """

    deltaTimer = 0
    prevTimer = 0

    MT = MotorTicks()
    liftGroup.set_velocity(100,PERCENT)
    liftGroup.set_stopping(HOLD)
    Claw.spin_to_position(-20,DEGREES)
    timer = Timer()
    while True:
        deltaTimer = timer.time() - prevTimer
        prevTimer = timer.time()
        #print(str(deltaTimer)," MSEC")

        MT.lift_tick()
        MT.intake_tick()
        MT.liftTick()
        MT.grabberTick()
        MT.clawTick()
        MT.resetTick()
        MT.forceGrabberTick()

# Event activation

CC_display(CC_display_callback)
lift_run(liftTick_callback)

# add 15ms delay to make sure events are registered correctly.
wait(15, MSEC)

#Start APF
brain.screen.next_row()
brain.screen.print("debug started. If nothing appears after this, APF has encountered an error.")
brain.screen.next_row()

if brain.sdcard.is_inserted():
    #apfCode.init(Inertial_, Vertical_Rotation, Horizontal_rotation, Horizontal_AID, PosX, PosY, Avoidance_Distance, drivetrain, brain, 7764)
    #apf = Thread(apfCode.apfTracking())
    pass

brain.screen.next_row()
brain.screen.print("Debug for APF finished.")
brain.screen.next_row()

#Activate auto program; currently, this actually runs in ACPv1
def auto() -> None:
    """
    Aton script used in the Auto period.
    
    ### Args:
    None;

    ### Returns:
    None;
    """

    # color = Thread( color_switching )
    AIM = AIMDrive()

    global MyColor, Auto_Side

    Inertial_.reset_heading()
    # Bar_Switcher.set_velocity(50,PERCENT)
    # Temperary Auto setup to make Aton

    # Inital Right turn for color bar.
    right_drive_smart.spin(FORWARD, 5, PERCENT)
    # Bar_Switcher.spin(FORWARD)
    # wait(0.83, SECONDS)
    # while Bar_Switcher.power(PowerUnits.WATT) > 5:
    #     wait(10,MSEC)
    # Bar_Switcher.stop()
    drivetrain.drive_for(REVERSE,20,MM,80)
    drivetrain.drive_for(FORWARD,30,MM,100)
    drivetrain.drive_for(REVERSE,360,MM,70)
    if Auto_Side == "left":
        drivetrain.turn_for(RIGHT,60,DEGREES,60)
    elif Auto_Side == "right":
        drivetrain.turn_for(LEFT,60,DEGREES,60)
    else:
        drivetrain.turn_for(RIGHT,60,DEGREES,60)
    K56721.clawUp()
    drivetrain.drive_for(REVERSE,700,MM,70,RPM,False)
    wait(2,SECONDS)
    drivetrain.stop()
    liftGroup.spin_to_position(-600,DEGREES)
    drivetrain.drive_for(FORWARD,10,MM,60,PERCENT)
    K56721.clawScore()
    wait(0.1,SECONDS)
    drivetrain.drive_for(FORWARD,300,MM,60,PERCENT)
    K56721.clawDown()
    if Auto_Side == "skills":
        drivetrain.turn_for(RIGHT,50,DEGREES,50,PERCENT)
        drivetrain.drive_for(FORWARD,600,MM,50,PERCENT)
    # Stops Color turn Thread.
    # color.stop()

def driver():
    """
    Driver Control init.

    ### Args:
    None;

   ### Returns:
   #     None;
    """

    
    K56721.TankDrive(2)
    #color_switching()

#PROGRAM RUN
AIM = AIMDrive()
K56721 = robot()
grabber.set(True)
PROG = Thread( prog_setup )
VS = Thread( vs_setup )
claw  = Thread( K56721.autoload )
if brain.sdcard.is_inserted():
    failed = False
    CC_display(CC_display_callback)
    lift_run(liftTick_callback) 
    try:
        comp=ACPv1.start(GearRatio = 0.75, Wheelsize_MM = 69.85, MotorMax_RPM = 600, OdomWheelSize_MM = 50.8, StickType = "Tank", AtonFunc = auto)
    except Exception as e:
        print(e)
        controller_1.rumble("_-_")

        comp = Competition(driver,auto)
else:
    controller_1.rumble("_-_")

    comp = Competition(driver,auto)
    CC_display(CC_display_callback)
    lift_run(liftTick_callback) 
)PY_EOF";

constexpr const char* main_py = file_1;

// ACPv1/ASAP.py
constexpr char file_2[] = R"PY_EOF(#Anti Slip Asyncronis Protocol
import math

from vex import *

from .Filters.CompFilter import CompFilter
from .NLADRCC import NLADRC

def _rpm_to_wheel_speed_mps(rpm: float, wheel_diameter_mm: float, gear_ratio: float = 1.0) -> float:
    return rpm * gear_ratio * math.pi * (wheel_diameter_mm / 1000) / 60


# ===========================================================================
# Robot geometry. MEASURE THESE and set them.
# ===========================================================================
TRACK_MM = 305.0         # center of left wheels to center of right wheels  (placeholder, measure)
WHEELBASE_MM = 254.0     # front axle to back axle                          (placeholder, measure)
DROP_CENTER = True       # center wheels lowered: robot rocks on center + one end
CHI_MEASURED = 0.0       # b_eff / TRACK_MM from a spin test; 0 = use the geometry estimate

XODOM_OFFSET_MM = 0.0    # forward tracking wheel: distance RIGHT of robot center (+ right, - left)
YODOM_OFFSET_MM = 0.0    # horizontal tracking wheel: distance AHEAD of robot center (+ ahead)
YODOM_SIGN = 1.0         # set -1 if the horizontal wheel reads + when the robot moves LEFT

GYRO_SIGN = 1.0          # set -1 if gyro_rate(ZAXIS) reads - when turning clockwise (right)
YACCEL_SIGN = 1.0        # set -1 if acceleration(YAXIS) reads - when sliding right

# ===========================================================================
# Anti-slip / turn tuning
# ===========================================================================
STICK_DEADBAND = 5           # percent; sticks inside this read as 0
K_YAW = 0.3                  # turn-rate feedback 0..1 (raise toward 0.6 until it twitches)
SLIP_MAX = 0.15              # wheels may outrun the ground by 15% ...
SLIP_MARGIN_MPS = 0.4        # ... plus this much. Sets launch accel: ~margin * KP = 6 m/s^2.
                             # Lower = gentler launches, less wheelspin; higher = more punch.
LAT_ACCEL_MAX = 0.7 * 9.81   # most sideways grip (m/s^2) before a fast arc slides out
LAT_SLIP_MPS = 0.15          # sideways speed that counts as sliding

# Live values for logging (CLEAR) or printing. Updated every loop.
# Turn rates rad/s (+ = clockwise), speeds m/s, slips m/s (wheel minus expected ground).
Telemetry = {"w_des": 0.0, "w_meas": 0.0, "v_true": 0.0, "v_lat": 0.0,
             "exp_left": 0.0, "exp_right": 0.0, "slip_left": 0.0, "slip_right": 0.0,
             "chi": 1.0}


def expected_chi(track_mm, wheelbase_mm, drop_center=True):
    """Skid-steer turn factor: how many times more the sides must differ than
    plain geometry says, because the end wheels scrub sideways in a turn.
    Even grip on every wheel gives chi = 1 + (L/b)^2. With a drop center the
    robot only touches across about half the wheelbase."""
    L = wheelbase_mm / 2.0 if drop_center else wheelbase_mm
    return 1.0 + (L / track_mm) ** 2


def _clamp(x, lo, hi):
    return lo if x < lo else hi if x > hi else x


def _traction_limit(target_rpm, true_rpm, mps_per_rpm):
    """Wheels may not outrun the ground by more than SLIP_MAX + margin in the
    direction they are driving. Braking and holding against a push are untouched."""
    lim = (SLIP_MAX * abs(true_rpm) * mps_per_rpm + SLIP_MARGIN_MPS) / mps_per_rpm
    hi = (true_rpm if true_rpm > 0 else 0.0) + lim
    lo = (true_rpm if true_rpm < 0 else 0.0) - lim
    return _clamp(target_rpm, lo, hi)


def _targets(req_left, req_right, v_true, w_meas, v_lat, rpm_max, mps_per_rpm, track_m, chi):
    """Stick request (motor RPM) -> target motor RPM per side.

    1. Split the sticks into forward speed and turn rate. The turn rate the
       driver asked for uses the REAL track: w_des = (L - R) / track.
    2. Never ask for more turn than side grip allows at this speed.
    3. Feedforward: the sides must differ chi times more to get that rate.
       Feedback: the gyro trims whatever the model missed (holds straight when w_des = 0).
    4. If the robot is sliding sideways, back off the turn until it grips.
    5. Traction limit each side against the ground speed that side should have.
    Returns (target_left, target_right, w_des)."""
    fwd = (req_left + req_right) / 2.0
    half_diff = (req_left - req_right) / 2.0
    w_des = 2.0 * half_diff * mps_per_rpm / track_m

    v_abs = abs(v_true)
    if v_abs > 0.1:
        w_lim = LAT_ACCEL_MAX / v_abs
        w_des = _clamp(w_des, -w_lim, w_lim)

    w_cmd = w_des + K_YAW * (w_des - w_meas)

    lat_abs = abs(v_lat)
    if lat_abs > LAT_SLIP_MPS:
        w_cmd *= LAT_SLIP_MPS / lat_abs

    half_b_eff = track_m * chi / 2.0
    turn = _clamp(w_cmd * half_b_eff / mps_per_rpm, -rpm_max, rpm_max)
    room = rpm_max - abs(turn)
    fwd = _clamp(fwd, -room, room)              # keep the turn, give up forward speed first

    true_left = (v_true + w_meas * half_b_eff) / mps_per_rpm
    true_right = (v_true - w_meas * half_b_eff) / mps_per_rpm
    target_left = _traction_limit(fwd + turn, true_left, mps_per_rpm)
    target_right = _traction_limit(fwd - turn, true_right, mps_per_rpm)
    return target_left, target_right, w_des


def Start(LeftMotorList: list[Motor], RightMotorList: list[Motor], GearRatio: float, WheelSize_MM: float, MotorRpmMax: int, Controller: Controller, XOdom: Rotation, OdomWheelSize_MM, StickType: str, Inertial: Inertial, YOdom=None):
    """YOdom: optional horizontal (sideways) tracking wheel Rotation sensor, same wheel size as XOdom."""
    RunLoop=Thread(_run, (LeftMotorList, RightMotorList, GearRatio, WheelSize_MM, MotorRpmMax, Controller, XOdom, OdomWheelSize_MM, StickType, Inertial, YOdom))
    print("ASAP started with %s and %s"%(LeftMotorList, RightMotorList))
    return RunLoop

def _run(LeftMotorList: list[Motor], RightMotorList: list[Motor], GearRatio: float, WheelSize_MM: float, MotorRpmMax: int, Controller: Controller, XOdom: Rotation, OdomWheelSize_MM, StickType: str, Inertial: Inertial, YOdom=None):

    timer=Timer()

    for motor in LeftMotorList:
        motor.set_stopping(COAST)

    for motor in RightMotorList:
        motor.set_stopping(COAST)

    KP = 15    # Controller bandwidth (rad/s): ~67 ms response, 3x open-loop speed, under sensor-delay limit
    KPSCALE = 0.0     # Turn off error-scaling initially to establish a baseline

    B0 = 239    # Plant gain (RPM/s per volt) for ~6.8 kg robot, 2x 600rpm motors/side, G=0.75, 69.85mm wheels. ~1624/mass_kg
    OMEGA_O = 45    # Observer bandwidth = 3x KP; Omega_o*dt = 0.45 (stable for Euler at 100Hz)

    ALPHA = 1.0       # IMPORTANT: Sets _fal() to linear mode for safe initial tuning

    MAXACCEL = 28    # RPM per 10ms tick: traction limit (mu 0.8 -> 2861 RPM/s), 0->600 in ~0.21 s

    DELTA = 5.0

    DT = 0.01

    # Motor controller object creation.
    LeftController = NLADRC(KP, KPSCALE, B0, OMEGA_O, ALPHA, DELTA, MAXACCEL, DT)
    RightController = NLADRC(KP, KPSCALE, B0, OMEGA_O, ALPHA, DELTA, MAXACCEL, DT)

    # Reset for clean start.
    RightController.reset(0)
    LeftController.reset(0)

    TrueSpeedFilter = CompFilter(Alpha = 0.98, dt_SECONDS = DT)
    LatSpeedFilter = CompFilter(Alpha = 0.98, dt_SECONDS = DT)   # sideways speed, m/s (+ = right)

    # Geometry, worked out once.
    Chi = CHI_MEASURED if CHI_MEASURED > 0 else expected_chi(TRACK_MM, WHEELBASE_MM, DROP_CENTER)
    Telemetry["chi"] = Chi
    MpsPerRpm = _rpm_to_wheel_speed_mps(1.0, WheelSize_MM, GearRatio)   # motor RPM -> tread m/s
    TrackM = TRACK_MM / 1000.0
    HalfBEff = TrackM * Chi / 2.0
    XOffM = XODOM_OFFSET_MM / 1000.0
    YOffM = YODOM_OFFSET_MM / 1000.0

    # Constansts and Delerations for ASAP.

    TempHigh: bool = False
    TempVeryHigh: bool = False

    StickUsed = 0

    # Convertis string input to int for faster processing in the loop.
    if "Tank" in StickType or "tank" in StickType:
        StickUsed=1
    elif "Arcade" in StickType or "arcade" in StickType:
        StickUsed=2
    elif "SplitArcade" in StickType or "split_arcade" in StickType:
        StickUsed=3
    else:
        raise ValueError("Invalid StickType. Must be 'Tank', 'Arcade', or 'SplitArcade'.")

    while True:

        # Uses of time to get more accurate loops.
        StartTime=timer.time()

        # Updateing all the values from the controller and motors.
        if StickUsed == 1:  # Tank Control
            RightPos = Controller.axis2.position()
            LeftPos = Controller.axis3.position()

        elif StickUsed == 2:  # Arcade Control
            RightPos = Controller.axis3.position() - Controller.axis4.position()
            LeftPos = Controller.axis3.position() + Controller.axis4.position()
        
        elif StickUsed == 3:  # Split Arcade Control
            RightPos = Controller.axis3.position() - Controller.axis4.position()
            LeftPos = Controller.axis3.position() + Controller.axis4.position()

        else:
            raise ValueError("Invalid StickType. Must be 'Tank', 'Arcade', or 'SplitArcade'.")

        RightMotor0Velocity_RPM = RightMotorList[0].velocity(RPM)
        RightMotor1Velocity_RPM = RightMotorList[1].velocity(RPM)
        
        LeftMotor0Velocity_RPM = LeftMotorList[0].velocity(RPM)
        LeftMotor1Velocity_RPM = LeftMotorList[1].velocity(RPM)

        RightMotor0Temperature_PERCENT = RightMotorList[0].temperature(PERCENT)
        RightMotor1Temperature_PERCENT = RightMotorList[1].temperature(PERCENT)

        LeftMotor0Temperature_PERCENT = LeftMotorList[0].temperature(PERCENT)
        LeftMotor1Temperature_PERCENT = LeftMotorList[1].temperature(PERCENT)

        # Stick deadband: small stick noise reads as 0.
        if -STICK_DEADBAND < RightPos < STICK_DEADBAND:
            RightPos = 0
        if -STICK_DEADBAND < LeftPos < STICK_DEADBAND:
            LeftPos = 0

        # Turn rate from the gyro, rad/s, + = clockwise.
        WMeas = math.radians(Inertial.gyro_rate(ZAXIS, VelocityUnits.DPS)) * GYRO_SIGN

        # Forward ground speed at robot center: IMU accel (fast) + tracking wheel (absolute).
        # The tracking wheel also sees rotation if it is off center, so take that out.
        a_fwd = Inertial.acceleration(XAXIS) * 9.81 - 9.81 * math.sin(math.radians(Inertial.orientation(PITCH, DEGREES)))
        TrueSpeedFilter.update(a_fwd, _rpm_to_wheel_speed_mps(XOdom.velocity(RPM), OdomWheelSize_MM) + WMeas * XOffM)
        TrueSpeed = float(TrueSpeedFilter)

        # Sideways speed at robot center. The accelerometer also feels the turn
        # (v * w), so take that out. With no horizontal wheel the filter leaks to 0.
        a_lat = Inertial.acceleration(YAXIS) * 9.81 * YACCEL_SIGN - TrueSpeed * WMeas
        if YOdom is not None:
            LatSpeedFilter.update(a_lat, _rpm_to_wheel_speed_mps(YOdom.velocity(RPM), OdomWheelSize_MM) * YODOM_SIGN - WMeas * YOffM)
        else:
            LatSpeedFilter.update(a_lat, 0.0)
        LatSpeed = float(LatSpeedFilter)

        # Calculate the requested and actual RPMs for both sides of the drivetrain.
        RequestedRightRPM = RightPos * (MotorRpmMax / 100)
        RequestedLeftRPM = LeftPos * (MotorRpmMax / 100)

        ActualRightRPM = (RightMotor0Velocity_RPM + RightMotor1Velocity_RPM) / 2
        ActualLeftRPM = (LeftMotor0Velocity_RPM + LeftMotor1Velocity_RPM) / 2

        if RightPos == 0 and LeftPos == 0:
            # Sticks centered: stop, no turn hold (keeps the motors quiet at rest).
            TargetLeftRPM = 0.0
            TargetRightRPM = 0.0
            WDes = 0.0
        else:
            TargetLeftRPM, TargetRightRPM, WDes = _targets(
                RequestedLeftRPM, RequestedRightRPM, TrueSpeed, WMeas, LatSpeed,
                MotorRpmMax, MpsPerRpm, TrackM, Chi)

        # Expected ground speed of each side and how far the wheels are off it (slip).
        ExpLeft = TrueSpeed + WMeas * HalfBEff
        ExpRight = TrueSpeed - WMeas * HalfBEff
        Telemetry["w_des"] = WDes
        Telemetry["w_meas"] = WMeas
        Telemetry["v_true"] = TrueSpeed
        Telemetry["v_lat"] = LatSpeed
        Telemetry["exp_left"] = ExpLeft
        Telemetry["exp_right"] = ExpRight
        Telemetry["slip_left"] = ActualLeftRPM * MpsPerRpm - ExpLeft
        Telemetry["slip_right"] = ActualRightRPM * MpsPerRpm - ExpRight

        LeftOutput=LeftController.compute(TargetLeftRPM, ActualLeftRPM, DT, 12, -12)
        RightOutput=RightController.compute(TargetRightRPM, ActualRightRPM, DT, 12, -12)

        # Check if the motors are overheating and adjust the max torque accordingly.
        if not TempVeryHigh and (RightMotor1Temperature_PERCENT >= 70 or RightMotor0Temperature_PERCENT >= 70 or LeftMotor1Temperature_PERCENT >= 70 or LeftMotor0Temperature_PERCENT >= 70):
            for motor in LeftMotorList:
                motor.set_max_torque(0.75, CurrentUnits.AMP)

            for motor in RightMotorList:
                motor.set_max_torque(0.75, CurrentUnits.AMP)

            TempVeryHigh=True
            TempHigh=False
        elif not TempHigh and (RightMotor1Temperature_PERCENT >= 50 or RightMotor0Temperature_PERCENT >= 50 or LeftMotor1Temperature_PERCENT >= 50 or LeftMotor0Temperature_PERCENT >= 50):
            for motor in LeftMotorList:
                motor.set_max_torque(1.25, CurrentUnits.AMP)

            for motor in RightMotorList:
                motor.set_max_torque(1.25, CurrentUnits.AMP)

            TempHigh=True
            TempVeryHigh=False
        else:
            TempHigh=False
            TempVeryHigh=False

        for i in range(len(LeftMotorList)):
            LeftMotorList[i].spin(FORWARD, LeftOutput, VOLT)

        for i in range(len(RightMotorList)):
            RightMotorList[i].spin(FORWARD, RightOutput, VOLT)

        # Takes the time of calculation and waits the rest of the time to make sure the loop runs at 100Hz.
        wait((DT * 1000) - (timer.time() - StartTime), MSEC)
)PY_EOF";

// ACPv1/NLADRCC.py
constexpr char file_3[] = R"PY_EOF(import math

class NLADRC():
    def __init__(self, Kp, KpScale, b0, Omega_o, alpha=0.5, delta=0.1, MaxAccel=5.0, dt=0.01):
        self.Kp = Kp
        self.KpScale = KpScale
        self.b0 = b0
        self.Omega_o = Omega_o
        self.alpha = alpha     
        self.delta = delta     
        self.dt = dt
        self.MaxAccel = MaxAccel

        self.SmoothedTarget = 0.0

        self.beta1 = 2 * self.Omega_o
        self.beta2 = self.Omega_o ** 2

        self.z1 = 0.0  # Estimated Measurement
        self.z2 = 0.0  # Estimated Disturbance
        self.Past_U = 0.0
        self.SaturationError = 0.0 # Tracks physical motor saturation

    def _fal(self, error):
        """ Classic Han's FAL function to avoid chattering near zero error """
        abs_err = abs(error)
        if abs_err > self.delta:
            return math.copysign(abs_err ** self.alpha, error)
        else:
            return error / (self.delta ** (1 - self.alpha))

    def compute(self, Target, Measurement, dt=0.02, MaxOutput=12, MinOutput=-12):
        self.dt = dt
        
        # Target smoother compute.
        TargetError = Target - self.SmoothedTarget
        if TargetError >= self.MaxAccel:
            self.SmoothedTarget += self.MaxAccel
        elif TargetError <= -self.MaxAccel:
            self.SmoothedTarget -= self.MaxAccel
        else:
            self.SmoothedTarget = Target

        # Extended State Observer (ESO) compute.
        EsoError = Measurement - self.z1
        FalEsoError = self._fal(EsoError)
        
        # Euler integration for Extended State Observer
        self.z1 += (self.z2 + self.beta1 * FalEsoError + self.b0 * self.Past_U) * self.dt

         # 2. Update State 2 (Estimated Disturbance) with Observer Anti-Windup
        # Calculate the intended raw disturbance step
        DisturbanceStep = self.beta2 * FalEsoError
        
        # If the motor was saturated on the last loop, check if the observer 
        # is trying to wind up the disturbance in the same direction.
        if self.SaturationError > 0 and DisturbanceStep > 0:
            # Saturated positive and trying to increase disturbance -> Freeze growth
            DisturbanceStep = 0.0
        elif self.SaturationError < 0 and DisturbanceStep < 0:
            # Saturated negative and trying to decrease disturbance -> Freeze growth
            DisturbanceStep = 0.0

        self.z2 += DisturbanceStep * self.dt

        # Secondary Safety: Hard clamp the estimated disturbance to the maximum 
        # logical capabilities of the motor limits scaled by your plant gain.
        MaxLogicalDisturbance = abs(MaxOutput * self.b0)
        self.z2 = max(min(self.z2, MaxLogicalDisturbance), -MaxLogicalDisturbance)

        ControlError = self.SmoothedTarget - self.z1

        dynamic_Kp = self.Kp / (1 + abs(ControlError) * self.KpScale) 
        
        proportional = dynamic_Kp * ControlError
        
        # Disturbance Rejection Control Law
        if self.b0 != 0:
            u = (proportional - self.z2) / self.b0
        else:
            u = 0.0

        # Anti-windup clamp
        UClamped = max(min(u, MaxOutput), MinOutput)
        self.Past_U = UClamped

        self.SaturationError = u - UClamped  # Track how much we saturated the control signal

        return UClamped

    def reset(self, Measurement):
        self.z1 = Measurement
        self.z2 = 0.0
        self.Past_U = 0.0
        self.SmoothedTarget = Measurement

)PY_EOF";

// ACPv1/PIDC.py
constexpr char file_4[] = R"PY_EOF(from vex import *
from .Filters.RLS import RLS, Matrix

brain = Brain()

timer = Timer()

class PID:
    def __init__(self, Name, KP, KI, KD):
        self.Name = Name
        self.KP = KP  # Proportional gain
        self.KI = KI  # Integral gain
        self.KD = KD  # Derivative gain
        self.prev_error = 0.0  # Previous error for derivative calculation
        self.Integral = 0.0  # Integral term

    def compute(self, setpoint, measurement, dt, MaxOutput, MinOutput):
        error = setpoint - measurement

        Dynamic_KP = self.KP * (1 + abs(error) * 0.1)  # Dynamic proportional gain based on error magnitude 

        proprtional = Dynamic_KP * error

        self.Integral += self.KI * (error * dt)

        self.Integral = max(min(self.Integral, MaxOutput), MinOutput)

        derivative = ((error - self.prev_error) / dt) * self.KD if dt > 0 else 0.0

        output = proprtional + self.Integral + derivative

        # Update previous error
        self.prev_error = error

        OutputClamped = max(min(output, MaxOutput), MinOutput)

        return OutputClamped

class AutoTune:
    def __init__(self, PD_controller: PID, InitalZeta, InitalOmega, InitalTheta: Matrix):
        self.Name = PD_controller.Name + "_AutoTune"
        self.tuning = False  
        self.PD_controller = PD_controller
        self.Kp = PD_controller.KP
        self.Ki = PD_controller.KI
        self.Kd = PD_controller.KD
        self.Zeta= InitalZeta
        self.Omega = InitalOmega
        self.Theta = InitalTheta
        self.filename="PDCconfig%s.txt"%(self.Name)
        if brain.sdcard.exists(self.filename):
            print("Loading config for %s"%(self.Name))
            Configfile = brain.sdcard.loadfile(self.filename)

            if Configfile is not None:
                ConfigData = Configfile.decode("utf-8").split("\n")
            else:
                return

            ConfigDataList:list[str]=[]
            for line in ConfigData:
                ConfigDataList.append(line)

            for i in range(len(ConfigDataList)):
                if self.Name in ConfigDataList[i]:
                    print(ConfigDataList[i+1].split(":")[1].strip())
                    self.kp=float(ConfigDataList[i+1].split(":")[1].strip())
                    self.kd=float(ConfigDataList[i+2].split(":")[1].strip())
                    self.Zeta=float(ConfigDataList[i+3].split(":")[1].strip())
                    self.Omega=float(ConfigDataList[i+4].split(":")[1].strip())
                    Thetalist=list(ConfigDataList[i+5].strip(":")[1])
                    data=[]
                    for numberpair in Thetalist:
                        data.append(list(numberpair))

                    self.Theta=Matrix(data)
                    break
        else:
            print("No config found for %s, creating new config"%(self.Name))
            print(brain.sdcard.savefile(self.filename, bytearray(b"%s: \n KP: %1.5f \n KD: %1.5f \n Zeta: %1.5f \n Omega: %1.5f \n Theta: %s"%(self.Name, self.Kp, self.Kd, self.Zeta, self.Omega, str(self.Theta)))))
    
    def update_gains(self, new_Kp, new_Kd):
        if self.tuning:
            self.Kp = new_Kp
            self.Kd = new_Kd

            # Update the PD controller's gains
            self.PD_controller.KP = new_Kp
            self.PD_controller.KD = new_Kd

    def start_tuning(self,y, u, a1=0, a0=0, B0=0, B1=0):

        self.tuning = True
        LastWrite=0
        self.RLS_filter = RLS(self.Name + "_RLS", 0.98, Matrix([[1000, 0, 0, 0], [0, 1000, 0, 0], [0, 0, 1000, 0], [0, 0, 0, 1000]]), Matrix([[0], [0], [0], [0]]))
        print("Starting AutoTune for %s" % self.Name)
        while self.tuning:
            StartTime=timer.time()

            self.Theta = self.RLS_filter.update(y, u)

            a0=self.Theta.data[0][0]
            a1=self.Theta.data[1][0]
            B0=self.Theta.data[2][0]
            B1=self.Theta.data[3][0]

            desired_s1_coff = 2 * self.Zeta * self.Omega
            desired_s0_coff = self.Omega ** 2

            current_s1_coff = desired_s1_coff + a1
            current_s0_coff = desired_s0_coff + a0

            if B0 != 0:
                self.Kp = max(min(current_s1_coff / B0, 0.0), 1.0)
            if B1 != 0:
                self.Kd = max(min(current_s0_coff / B1, 0.0), 0.5)

            print("AutoTune for %s: Kp=%.5f, Kd=%.5f, Zeta=%.5f, Omega=%.5f, Theta=%s" % (self.Name, self.Kp, self.Kd, self.Zeta, self.Omega, str(self.Theta)))
            self.update_gains(self.Kp, self.Kd)

            if timer.time()-LastWrite >= 3000:
                with open(self.filename, "wb") as file:
                    file.write(b"%s: \n KP: %1.5f \n KD: %1.5f \n Zeta: %1.5f \n Omega: %1.5f \n Theta: %s"%(self.Name, self.Kp, self.Kd, self.Zeta, self.Omega, str(self.Theta)))
                    LastWrite=timer.time()

            wait(20 - (timer.time()-StartTime), MSEC)

    def stop_tuning(self):
        self.tuning = False

)PY_EOF";

// ACPv1/__init__.py
constexpr char file_5[] = R"PY_EOF("""Auto Configuration Package. Call start() and fill inputs."""

from .ASAP import *
from .CLEARv2 import *
from vex import *

# Filler function.
def _none():
    pass

brain=Brain()
cla: Thread

if not brain.sdcard.exists("ACPv1/Config/ACPv1config.txt"):
    brain.sdcard.savefile("ACPv1/Config/ACPv1config.txt")

# Function for the driver control.
def ACP_driver():

    print("Driver function called")

    # Load the config file and set the variables for the driver control.
    variabledata= brain.sdcard.loadfile("ACPv1/Config/ACPv1config.txt").decode("utf-8")
    variabledata=variabledata.split("\n")

    # Initializeing motor lists.
    LeftMotors: list[Motor]=[]
    RightMotors: list[Motor]=[]

    GearRatio = 1

    # Loop through the config file and set the variables for the driver control.
    for line in variabledata:
        if "LeftMotors" in line:
            LeftMotorsStr: list[str]=eval(line.split(": ")[1])
            for motor in LeftMotorsStr:
                LeftMotors.append(eval(motor))
        elif "RightMotors" in line:
            RightMotorsStr: list[str]=eval(line.split(": ")[1])
            for motor in RightMotorsStr:
                RightMotors.append(eval(motor))
        elif "GearRatio" in line:
            GearRatio=float(line.split(": ")[1])
        elif "Wheelsize_MM" in line:
            Wheelsize_MM=float(line.split(": ")[1])
        elif "MotorMax_RPM" in line:
            MotorMax_RPM=int(line.split(": ")[1])
        elif "OdomWheelSize_MM" in line:
            OdomWheelSize_MM=float(line.split(": ")[1])
        elif "StickType" in line:
            StickType=line.split(": ")[1]
        elif "controller" in line:
            controller: Controller=eval(line.split(": ")[1])
        elif "Xodom" in line:
            XOdom: Rotation=eval(line.split(": ")[1])
        elif "inertial" in line:
            inertial: Inertial=eval(line.split(": ")[1])
        elif "YOdom" in line:
            YOdom: Rotation = eval(line.split(": ")[1])

    # Start the ASAP function with the variables from the config file.
    inertial.calibrate()

    print("Variable selection suscessful, starting ASAP with vars %s, %s, %s, %s, %s, %s, %s, %s, %s, %s"%(LeftMotors, RightMotors, GearRatio, Wheelsize_MM, MotorMax_RPM, controller, XOdom, OdomWheelSize_MM, StickType, inertial))

    Start(LeftMotors, RightMotors, GearRatio, Wheelsize_MM, MotorMax_RPM, controller, XOdom, OdomWheelSize_MM, StickType, inertial, YOdom)

# Primary start method for the ACPv1 package. Call this in main.py to start the package.
def start(GearRatio, Wheelsize_MM, MotorMax_RPM, OdomWheelSize_MM, StickType="Tank", AtonFunc=_none) -> Competition:
    global comp, cla

    ObjList=dir()  # Get a list of all objects in the current scope.

    # Initialize motor lists as strings.
    RightMotors: list[str] = []
    LeftMotors: list[str] = []
    inertial: str = ""
    XOdom: str = ""
    YOdom: str = ""
    controller: str = ""

    # Auto finds the motors, controller, Inertial, and odometry sensor in the code and saves them to a config file for later use.
    for item in ObjList:
        try:
            item_type=str(type(eval(item)))
            print("%s : %s"%(item, item_type))
        except NameError:
            continue
        
        if item_type == "<class 'controller'>":
            if "interface" in item or "Interface" in item:
                Thread(CLEARv2.ControllerInterface.start, [eval(item)])  # type: ignore
            else:
                controller=item
        elif item_type == "<class 'motor'>":
            if "Right" in item or "right" in item:
                RightMotors+=[item]
            elif "Left" in item or "left" in item:
                LeftMotors+=[item]
        elif item_type == "<class 'rotation'>":
            if any(opt in item for opt in ("Xodom", "XOdom", "xodom", "vertiacal" ,"Vertical")):
                XOdom=item
            elif any(opt in item for opt in ("Yodom", "YOdom", "Yodom", "horzontal" ,"Horzontal")):
                YOdom=item
        elif item_type == "<class 'inertial'>":
            inertial=item

    brain.sdcard.savefile("ACPv1/Config/ACPv1config.txt", bytearray(b"LeftMotors: %s\n RightMotors: %s\n GearRatio: %1.5f \n Wheelsize_MM: %1.5f \n MotorMax_RPM: %d \n controller: %s \n Xodom: %s \nOdomWheelSize_MM: %1.5f \n StickType: %s \n inertial: %s \n YOdom: %s"%(LeftMotors, RightMotors, GearRatio, Wheelsize_MM, MotorMax_RPM, controller, XOdom, OdomWheelSize_MM, StickType, inertial, YOdom)))

    # Start the driver control and the autonomous function.
    comp=Competition(ACP_driver, AtonFunc)

    # Start the CLA thread for the CLEARv2 package.
    cla=CLEARv2.CLA.CLAStart()

    return comp

record = False

def _thread_handle_re(name, MainDict):
    CLEARv2.RE.recording.start(MainDict, name)

def start_recording(name, MainDict):
    global record
    record = True
    Thread(lambda: _thread_handle_re(name, MainDict))
    while record:
        wait(100, MSEC)

    CLEARv2.RE.recording.stop()
    CLEARv2.RE.Encode.execute(name)

def stop_recording():
    global record
    record = False


)PY_EOF";

// ACPv1/CLEARv2/CLA.py
constexpr char file_6[] = R"PY_EOF(# ---------------------------------------------------------------------------- #
#                                                                              #
# 	Module:       CLA.py                                                       #
# 	Author:       Micah Bow                                                    #
# 	Created:      1/27/2026, 12:42 PM                                          #
#   Last Edited:  7/20/2026, 12:00 AM                                          #
# 	Description:  Capture, Logging, Archiving.                                 #
#                                                                              #
# ---------------------------------------------------------------------------- #

_errorcreated=False
from vex import *
import sys
brain=Brain()

try:
    from gc import collect, mem_alloc  # type: ignore 
    from ustruct import pack_into
    from micropython import const  # type: ignore
    from . import ControllerInterface as CInterface
    
    log_time= Timer() # Main timer used.
    # log_link=MessageLink(Ports.PORT21, "CLEAR32449", VexlinkType.MANAGER)

    def none():
        pass
    
    class Capture:
            """Main object for capturing data of the robot and seeing if it needs to be logged."""
            class System:
                """Main object" for general program data like memory use ."""

                def __init__(self):
                    self.modulelist={}
                    self.memory: float=0
                    self.currentMemory: float=0
                    self.memory_tolrance: int=int(str(settings.settings.get('memory_tolrance_KB ')))
                    self.aton: bool=False
                    self.driver: bool=False
                    self.comp_switch: bool=False
                    self.field: bool=False

                def memoryuse(self) -> None:
                    self.currentMemory: float=mem_alloc()/1000  # type: ignore
                    if not (self.memory >= self.currentMemory - self.memory_tolrance and self.memory <= self.currentMemory + self.memory_tolrance):
                        log.add(log.memory_change, str(self.currentMemory) + " KB")
                        self.memory: float=self.currentMemory
                
                def modules(self) -> None:
                    if self.modulelist != sys.modules:
                        filtered_list = [item for item in sys.modules if item not in self.modulelist]
                        log.add(log.module_change, filtered_list)
                        self.modulelist= sys.modules.copy()

                def control(self, comp: Competition):
                    if comp.is_autonomous() and not self.aton:
                        log.add(log.aton_start, "")
                        self.aton=True
                        self.driver=False
                    elif comp.is_driver_control() and not self.driver:
                        log.add("DSC1", "")
                        self.driver=True
                        self.aton=False
                    elif comp.is_competition_switch() and not self.comp_switch:
                        log.add("DSC2", "")
                        self.comp_switch=True
                    elif not comp.is_field_control() and self.field:
                        log.add("DSC5", "")
                        self.field=False
                    elif comp.is_field_control() and not self.field:
                        log.add("DSC3", "")
                        self.field=True
                    elif not comp.is_field_control() and self.field:
                        log.add("DSC4", "")
                        self.field=False

            class Smartport:
                def __init__(self):
                    # Sets for other motors By there id.
                    self.motor_temp_monitoring={} 
                    self.motor_power_monitoring={}  
                    self.motor_disconnected={}
                    self.motor_current_monitoring={}
                    self.setup: dict[int, bool] = {}
                    self.motor_id=0
                    self.optical_object={}
                    self.optical_color={}
                    self.optical_connected={}
                    self.inertial_axis_tolerance=float(str(settings.settings.get('inertial_axis_tolrance_Gs ')))
                    self.inertial_gyro_tolerance=int(str(settings.settings.get('inertial_gyro_tolrance_DEGREES ')))
                    self.inertial_calibrating=False
                    self.inertial_connected=True
                    self.inertial_rotation_history=0
                    self.inertial_roll_history=0
                    self.inertial_pitch_history=0
                    self.inertial_heading_history=0
                    self.inertial_x_axis_history=0
                    self.inertial_y_axis_history=0
                    self.inertial_z_axis_history=0
                    self.rotation_connection={}
                    self.rotation_angle_history={}
                    self.rotation_position_history={}
                    self.distance_tolrance=int(str(settings.settings.get('distance_tolrance_MM ')))
                    self.distance_connection={}
                    self.distance_object={}
                    self.distance_history={}

                def setup_motor(self, motor_) -> None:
                    """One-time setup of a motor's monitoring entries (done at start, not every loop)."""
                    motor_id=id(motor_)
                    if motor_id in self.setup:
                        return
                    self.motor_temp_monitoring[motor_id] = 0
                    self.motor_power_monitoring[motor_id] = 0
                    self.motor_current_monitoring[motor_id] = 0
                    self.motor_disconnected[motor_id] = False
                    self.setup[motor_id]=True

                def motor(self, motor: Motor|None=None, motorName: str|None=None) -> None:
                    """Capture for any general smart motor. Enter motor you wish to log as input. (Can take motor groups as well.)"""

                    if motor!=None and motor not in log.MiscMotors:
                        log.MiscMotors.append(motor)
                        self.setup_motor(motor)
                    
                    if motorName!=None and motorName not in log.MiscMotorsName:
                        log.MiscMotorsName.append(motorName)

                    for i in range(len(log.MiscMotors)):
                        motor_=log.MiscMotors[i]
                        self.motor_id=id(motor_)

                        self.motor_temp: int=motor_.temperature(PERCENT)

                        if self.motor_temp==2:
                            if not self.motor_disconnected[self.motor_id]:
                                log.add("EM1", "%s"%(log.MiscMotorsName[i]))
                                self.motor_disconnected[self.motor_id]=True
                            else:
                                return
                        elif self.motor_temp!=2 and self.motor_disconnected[self.motor_id]:
                            self.motor_disconnected[self.motor_id]=False

                        self.current_motor_power=motor_.power(PowerUnits.WATT)
                        self.current_motor_current:int=motor_.current(CurrentUnits.AMP)
                        
                        # Cheaks for the temps,  power, and cheaks for conecttions of motors(s).
                        if self.motor_temp<=50: 
                            if self.motor_temp_monitoring[self.motor_id]>0:
                                log.add("DM0", "Motor %s, Temp %s"%(log.MiscMotorsName[i], self.motor_temp))
                                self.motor_temp_monitoring[self.motor_id]=0
                        elif self.motor_temp>70: 
                            if (self.motor_temp_monitoring[self.motor_id]==0 or self.motor_temp_monitoring[self.motor_id]==2):
                                log.add("EM0", "Motor %s, Temp %s"%(log.MiscMotorsName[i], self.motor_temp))
                                self.motor_temp_monitoring[self.motor_id]=1  
                        elif self.motor_temp>50: 
                            if self.motor_temp_monitoring[self.motor_id]==0:
                                log.add("WM0", "Motor %s, Temp %s"%(log.MiscMotorsName[i], self.motor_temp))
                                self.motor_temp_monitoring[self.motor_id]=2
                        
                        if self.current_motor_power<=12: 
                            if self.motor_power_monitoring[self.motor_id]>0:
                                log.add("DM1", "Motor %s, Power %s"%(log.MiscMotorsName[i], str(self.current_motor_power)))
                                self.motor_power_monitoring[self.motor_id]=0
                        elif self.current_motor_power>20: 
                            if (self.motor_power_monitoring[self.motor_id]==0 or self.motor_power_monitoring[self.motor_id]==2):
                                log.add("EM2", "Motor %s, Power %s"%(log.MiscMotorsName[i], str(self.current_motor_power)))
                                self.motor_power_monitoring[self.motor_id]=1
                        elif self.current_motor_power>12: 
                            if self.motor_power_monitoring[self.motor_id]==0:
                                log.add("WM1", "Motor %s, Power %s"%(log.MiscMotorsName[i], str(self.current_motor_power)))
                                self.motor_power_monitoring[self.motor_id]=2

                        if self.current_motor_current<=15: 
                            if self.motor_current_monitoring[self.motor_id]>0:
                                log.add("DM2", "Motor %s, Current %1.1f"%(log.MiscMotorsName[i], self.current_motor_current))
                                self.motor_current_monitoring[self.motor_id]=0
                        elif self.current_motor_current>20: 
                            if (self.motor_current_monitoring[self.motor_id]==0 or self.motor_current_monitoring[self.motor_id]==2):
                                log.add("EM3", "Motor %s, Current %1.1f"%(log.MiscMotorsName[i], self.current_motor_current))
                                self.motor_current_monitoring[self.motor_id]=1
                        elif self.current_motor_current>15:
                            if self.motor_current_monitoring[self.motor_id]==0:
                                log.add("WM2", "Motor %s, Current %1.1f"%(log.MiscMotorsName[i], self.current_motor_current))
                                self.motor_current_monitoring[self.motor_id]=2
                
                def optical(self, opticalsensor: Optical) -> None:
                    """Capture for an optical sensor. Enter optical sensor to Capture."""

                    self.optical_id=id(opticalsensor)

                    if  self.optical_id not in self.optical_connected:
                        self.optical_connected[self.optical_id]=True

                    if  self.optical_id not in self.optical_object:
                        self.optical_object[self.optical_id]=False

                    if  self.optical_id not in self.optical_color:
                        self.optical_color[self.optical_id]=0
                    
                    if opticalsensor.installed() and not self.optical_connected[self.optical_id]:
                        
                        log.add("DO3", str(opticalsensor))
                        self.optical_connected[self.optical_id]=True
                    elif not opticalsensor.installed() and self.optical_connected[self.optical_id]:

                        log.add("EO0", str(opticalsensor))
                        self.optical_connected[self.optical_id]=False

                    if opticalsensor.is_near_object():

                        if not self.optical_object[self.optical_id]:

                            log.add("DO1", str(opticalsensor))
                            self.optical_object[self.optical_id]=True

                        if not (self.optical_color[self.optical_id] >= opticalsensor.hue() - log.tolrance and self.optical_color[self.optical_id] <= opticalsensor.hue() + log.tolrance):

                            log.add("DO0", str(opticalsensor.hue()) + ", Sensor " + str(opticalsensor))
                            self.optical_color[self.optical_id]=opticalsensor.hue()
                            
                    elif not opticalsensor.is_near_object() and self.optical_object[self.optical_id]:

                        log.add("DO2", str(opticalsensor))
                        self.optical_object[self.optical_id]=False
                        self.optical_color[self.optical_id]=0

                def inertial(self, inertialsensor: Inertial) -> None:
                    """Capture for inertal sensor. Enter inertial sensor to log."""
        
                    if inertialsensor.installed():

                        self.heading=inertialsensor.heading()
                        self.rotation_values:int=inertialsensor.rotation()
                        self.acceleration_y=inertialsensor.acceleration(AxisType.YAXIS)
                        self.acceleration_z=inertialsensor.acceleration(AxisType.ZAXIS)
                        self.acceleration_x=inertialsensor.acceleration(AxisType.XAXIS)
                        self.pitch=inertialsensor.orientation(OrientationType.PITCH, DEGREES)
                        self.roll=inertialsensor.orientation(OrientationType.ROLL, DEGREES)


                        if not self.inertial_connected:

                            log.add("DI7", "")
                            self.inertial_connected=True

                        if inertialsensor.is_calibrating() and not self.inertial_calibrating:

                            log.add("DI2", "")
                            self.inertial_calibrating=True
                        elif not inertialsensor.is_calibrating() and self.inertial_calibrating:

                            log.add("DI3", "")
                            self.inertial_calibrating=False

                        if not (self.inertial_rotation_history >= self.rotation_values - self.inertial_gyro_tolerance and self.inertial_rotation_history <= self.rotation_values + self.inertial_gyro_tolerance):

                            log.add("DI0", int(self.rotation_values))
                            self.inertial_rotation_history= self.rotation_values

                        if not (self.inertial_roll_history >= self.roll - self.inertial_gyro_tolerance and self.inertial_roll_history <= self.roll + self.inertial_gyro_tolerance):

                            log.add("DI9", int(self.roll))
                            self.inertial_roll_history= self.roll

                        if not (self.inertial_pitch_history >= self.pitch - self.inertial_gyro_tolerance and self.inertial_pitch_history <= self.pitch + self.inertial_gyro_tolerance):

                            log.add("DI8", int(self.pitch))
                            self.inertial_pitch_history= self.pitch
                        
                        if not (self.inertial_heading_history >= self.heading - self.inertial_gyro_tolerance and self.inertial_heading_history <= self.heading + self.inertial_gyro_tolerance):

                            log.add("DI1", int(self.heading))
                            self.inertial_heading_history= self.heading
                        
                        if not (self.inertial_x_axis_history >= self.acceleration_x - self.inertial_axis_tolerance and self.inertial_x_axis_history <= self.acceleration_x + self.inertial_axis_tolerance):

                            log.add("DI4", round(self.acceleration_x, 2))
                            self.inertial_x_axis_history= self.acceleration_x
                        
                        if not (self.inertial_y_axis_history >= self.acceleration_y - self.inertial_axis_tolerance and self.inertial_y_axis_history <= self.acceleration_y + self.inertial_axis_tolerance):

                            log.add("DI5", round(self.acceleration_y, 2))
                            self.inertial_y_axis_history= self.acceleration_y

                        if not (self.inertial_z_axis_history >= self.acceleration_z - self.inertial_axis_tolerance and self.inertial_z_axis_history <= self.acceleration_z + self.inertial_axis_tolerance):
                                
                            log.add("DI6", round(self.acceleration_z, 2))
                            self.inertial_z_axis_history= self.acceleration_z
                            
                    elif self.inertial_connected:

                        log.add("EI0", "")
                        self.inertial_connected=False

                def distance(self, distancesensor: Distance) -> None:
                    distance_id=id(distancesensor)

                    if distance_id not in self.distance_connection:
                        self.distance_connection[distance_id]=True
                    if distance_id not in self.distance_object:
                        self.distance_object[distance_id]=False
                    if distance_id not in self.distance_history:
                        self.distance_history[distance_id]=0

                    if distancesensor.installed() and not self.distance_connection[distance_id]:
                        log.add("DDS3", str(distancesensor))
                        self.distance_connection[distance_id]=True
                    elif not distancesensor.installed() and self.distance_connection[distance_id]:
                        log.add("EDS0", str(distancesensor))
                        self.distance_connection[distance_id]=False

                    if distancesensor.is_object_detected():
                        if not self.distance_object[distance_id]:

                            log.add("DDS0", distancesensor)
                            self.distance_object[distance_id]=True

                        if not (self.distance_history[distance_id] >= distancesensor.object_distance() - self.distance_tolrance and self.distance_history[distance_id] <= distancesensor.object_distance() + self.distance_tolrance):
                            log.add("DDS1", str(distancesensor.object_distance()) + ", Sensor " + str(distancesensor))
                            self.distance_history[distance_id]=distancesensor.object_distance()
                    elif not distancesensor.is_object_detected() and self.distance_object[distance_id]:
                        log.add("DDS4", distancesensor)
                        self.distance_object[distance_id]=False

                def rotation(self, RotationSensor: Rotation, RotaionSensorName: str) -> None:
                    """Capture for a rotation sensor. Enter rotation sensor to log"""

                    rotaion_id=id(RotationSensor)

                    if rotaion_id not in self.rotation_angle_history:
                        self.rotation_angle_history[rotaion_id]=0
                    if rotaion_id not in self.rotation_position_history:
                        self.rotation_position_history[rotaion_id]=0
                    if rotaion_id not in self.rotation_connection:
                        self.rotation_connection[rotaion_id]=True
                    
                    if RotationSensor.installed() and self.rotation_connection[rotaion_id]==False:

                        log.add("DR0", RotaionSensorName)
                        self.rotation_connection[rotaion_id]=True
                    elif not RotationSensor.installed() and self.rotation_connection[rotaion_id]==True:

                        log.add("ER0", RotaionSensorName)
                        self.rotation_connection[rotaion_id]=False
                    
                    if not (self.rotation_angle_history[rotaion_id] >= RotationSensor.angle() - log.tolrance and self.rotation_angle_history[rotaion_id] <= RotationSensor.angle() + log.tolrance):

                        log.add("DR1", "%d, Sensor %s"%(RotationSensor.angle(), RotaionSensorName))
                        self.rotation_angle_history[rotaion_id]= RotationSensor.angle()
                    
                    if not (self.rotation_position_history[rotaion_id] >= RotationSensor.position() - log.tolrance and self.rotation_position_history[rotaion_id] <= RotationSensor.position() + log.tolrance):

                        log.add("DR2", "%d, Sensor %s"%(RotationSensor.position(), RotaionSensorName))
                        self.rotation_position_history[rotaion_id]= RotationSensor.position()
                
            class Threewire:
                def __init__(self):
                    self.digital_value={}
                    self.analog_value={}
                
                def digitalinput(self, input: DigitalIn) -> None:
                    """Capture for digital input. Enter Digital input to log."""

                    input_id=id(input)

                    if input_id not in self.digital_value:
                        self.digital_value[input_id]=0

                    if input.value()==1 and self.digital_value[input_id]==0:
                        log.add("DDI0", "")
                        self.digital_value[input_id]=1
                    elif input.value()==0 and self.digital_value[input_id]==1:
                        log.add("DDI1", "")
                        self.digital_value[input_id]=0

                def analog(self, input: AnalogIn) -> None:
                    """Capture for analog inputs. Enter analog input to log."""

                    input_id=id(input)

                    if input_id not in self.analog_value:
                        self.analog_value[input_id]=0

                    if not (self.analog_value[input_id] >= input.value() - log.tolrance and self.analog_value[input_id] <= input.value() + log.tolrance):
                        log.add("DAI0", input.value())
                        self.analog_value[input_id]=input.value()
                
                def bumper(self, bumpersensor: Bumper) -> None:
                    """Capture for bumper switchs. Enter bumper to log."""

                    bumper_id=id(bumpersensor)

                    if bumper_id not in self.digital_value:
                        self.digital_value[bumper_id]=0

                    if bumpersensor.value()==1 and self.digital_value[bumper_id]==0:
                        log.add("DBS0", "")
                        self.digital_value[bumper_id]=1
                    elif bumpersensor.value()==0 and self.digital_value[bumper_id]==1:
                        log.add("DBS1", "")
                        self.digital_value[bumper_id]=0

                def limit(self, limitsensor: Limit) -> None:
                    """Capture for limit switchs. Enter bumper to log."""

                    limit_id=id(limitsensor)

                    if limit_id not in self.digital_value:
                        self.digital_value[limit_id]=0

                    if limitsensor.value()==1 and self.digital_value[limit_id]==0:
                        log.add("DLS0", "")
                        self.digital_value[limit_id]=1
                    elif limitsensor.value()==0 and self.digital_value[limit_id]==1:
                        log.add("DLS1", "")
                        self.digital_value[limit_id]=0

                def potentiometer(self, sensor: PotentiometerV2) -> None:
                    """Capture for potentiometer inputs. Enter potentiometer input to log."""

                    sensor_id=id(sensor)

                    if sensor_id not in self.analog_value:
                        self.analog_value[sensor_id]=0

                    if not (self.analog_value[sensor_id] >= sensor.angle() - log.tolrance and self.analog_value[sensor_id] <= sensor.angle() + log.tolrance):
                        log.add("DP0", sensor.angle())
                        self.analog_value[sensor_id]=sensor.angle()

                def pwm(self, input: Pwm) -> None:
                    """
                    Capture for pwm inputs. 
                    Enter pwm input to log.

                    Args:
                    input= Pwm()
                    """

                    input_id=id(input)

                    if input_id not in self.analog_value:
                        self.analog_value[input_id]=0

                    if not (self.analog_value[input_id] >= input.value() - log.tolrance and self.analog_value[input_id] <= input.value() + log.tolrance):
                        log.add("DPW0", input.value())
                        self.analog_value[input_id]=input.value()    

            def __init__(self):
                self.smartport=self.Smartport()
                self.threewire=self.Threewire()
                self.system=self.System()
                # set for variables id.
                self.variables={}
                self.valueid=0
                self.battery_voltage=0
                self.battery_current=0
                self.battery_capacity=0
                self.battery_watts=0
                self.battery_voltage_monitoring=0
                self.battery_current_monitoring=0
                self.battery_capacity_monitoring=0
                self.battery_watts_monitoring=0
                self.ctrl_name={}
                self.watts:int=0
                self.axis={}
                self.button_objs={}
                self.button_names = [
                    "A", "B", "X", "Y",
                    "UP", "DOWN", "LEFT", "RIGHT",
                    "L1", "L2", "R1", "R2",
                ]
                self.button_values = {}
                self.drivetrain_temp_monitoring={}
                self.drivetrain_power_monitoring={}
                self.drivetrain_current_monitoring={}
                self.drivetrain_disconnected={}
                self.drivetrain_setup={}
                self.drivetrain_name={}
                self.rightside=Motor(Ports.PORT21)
                self.leftside=Motor(Ports.PORT21)
                self.DrivetrainSetup=False
                self.drivetrain_list=[self.leftside, self.rightside]

            def setup_drivetrain(self) -> None:
                """One-time setup of both drivetrain sides' monitoring entries (done at start, not every loop)."""
                self.drivetrain_list=[self.leftside, self.rightside]
                names=("LeftSide", "RightSide")
                for i in range(2):
                    motor_id=id(self.drivetrain_list[i])
                    if motor_id in self.drivetrain_setup:
                        continue
                    self.drivetrain_temp_monitoring[motor_id] = 0
                    self.drivetrain_power_monitoring[motor_id] = 0
                    self.drivetrain_current_monitoring[motor_id] = 0
                    self.drivetrain_disconnected[motor_id] = False
                    self.drivetrain_name[motor_id]=names[i]
                    self.drivetrain_setup[motor_id]=True
                self.DrivetrainSetup=True

            def drivetrain(self, leftmotors: list[Motor]|None=None, rightmotors: list[Motor]|None=None) -> None:
                """
                Initialize the drivetrain with left and right motors.

                Args:
                    leftmotors: List of left motors.
                    rightmotors: List of right motors.
                """

                if (leftmotors !=None and rightmotors!=None and log.LeftMotors != leftmotors) or not self.DrivetrainSetup:
                    if leftmotors and rightmotors:
                        log.LeftMotors = leftmotors
                        log.RightMotors = rightmotors
                        self.leftside=log.LeftMotors[0]
                        self.rightside=log.RightMotors[0]
                    self.setup_drivetrain()

                motor_list = self.drivetrain_list

                for i in range(2):
                    motor_=motor_list[i]
                    self.motor_id=id(motor_)

                    self.motor_temp: int=motor_.temperature(PERCENT)  # type: ignore

                    if self.motor_temp==2:
                        if not self.drivetrain_disconnected[self.motor_id]:
                            log.add("EM1", "%s"%(self.drivetrain_name[self.motor_id]))
                            self.drivetrain_disconnected[self.motor_id]=True
                        else:
                            return
                    elif self.motor_temp!=2 and self.drivetrain_disconnected[self.motor_id]:
                        self.drivetrain_disconnected[self.motor_id]=False

                    self.current_motor_power=motor_.power(PowerUnits.WATT)  # type: ignore
                    self.current_motor_current:int=motor_.current(CurrentUnits.AMP)  # type: ignore
                    
                    # Cheaks for the temps,  power, and cheaks for conecttions of motors(s).
                    if self.motor_temp<=50: 
                        if self.drivetrain_temp_monitoring[self.motor_id]>0:
                            log.add("DM0", "Motor %s, Temp %s"%(self.drivetrain_name[self.motor_id], self.motor_temp))
                            self.drivetrain_temp_monitoring[self.motor_id]=0
                    elif self.motor_temp>70: 
                        if (self.drivetrain_temp_monitoring[self.motor_id]==0 or self.drivetrain_temp_monitoring[self.motor_id]==2):
                            log.add("EM0", "Motor %s, Temp %s"%(self.drivetrain_name[self.motor_id], self.motor_temp))
                            self.drivetrain_temp_monitoring[self.motor_id]=1  
                    elif self.motor_temp>50: 
                        if self.drivetrain_temp_monitoring[self.motor_id]==0:
                            log.add("WM0", "Motor %s, Temp %s"%(self.drivetrain_name[self.motor_id], self.motor_temp))
                            self.drivetrain_temp_monitoring[self.motor_id]=2
                    
                    if self.current_motor_power<=12: 
                        if self.drivetrain_power_monitoring[self.motor_id]>0:
                            log.add("DM1", "Motor %s, Power %s"%(self.drivetrain_name[self.motor_id], str(self.current_motor_power)))
                            self.drivetrain_power_monitoring[self.motor_id]=0
                    elif self.current_motor_power>20: 
                        if (self.drivetrain_power_monitoring[self.motor_id]==0 or self.drivetrain_power_monitoring[self.motor_id]==2):
                            log.add("EM2", "Motor %s, Power %s"%(self.drivetrain_name[self.motor_id], str(self.current_motor_power)))
                            self.drivetrain_power_monitoring[self.motor_id]=1
                    elif self.current_motor_power>12: 
                        if self.drivetrain_power_monitoring[self.motor_id]==0:
                            log.add("WM1", "Motor %s, Power %s"%(self.drivetrain_name[self.motor_id], str(self.current_motor_power)))
                            self.drivetrain_power_monitoring[self.motor_id]=2

                    if self.current_motor_current<=15: 
                        if self.drivetrain_current_monitoring[self.motor_id]>0:
                            log.add("DM2", "Motor %s, Current %1.1f"%(self.drivetrain_name[self.motor_id], self.current_motor_current))
                            self.drivetrain_current_monitoring[self.motor_id]=0
                    elif self.current_motor_current>20: 
                        if (self.drivetrain_current_monitoring[self.motor_id]==0 or self.drivetrain_current_monitoring[self.motor_id]==2):
                            log.add("EM3", "Motor %s, Current %1.1f"%(self.drivetrain_name[self.motor_id], self.current_motor_current))
                            self.drivetrain_current_monitoring[self.motor_id]=1
                    elif self.current_motor_current>15:
                        if self.drivetrain_current_monitoring[self.motor_id]==0:
                            log.add("WM2", "Motor %s, Current %1.1f"%(self.drivetrain_name[self.motor_id], self.current_motor_current))
                            self.drivetrain_current_monitoring[self.motor_id]=2

            def battery(self) -> None:
                """
                Capture for the brains battery. 
                
                Args:
                None
                """
                
                self.battery_voltage=brain.battery.voltage(VOLT)
                self.battery_current=brain.battery.current(CurrentUnits.AMP)
                self.battery_capacity=brain.battery.capacity()
                self.battery_watts=self.battery_current * self.battery_voltage

                # Battery monitoring for voltage, capacity, and current.
                if self.battery_voltage>=12:
                    if self.battery_voltage_monitoring==1 or self.battery_voltage_monitoring==2:
                        log.add("DB0", "%s"%(self.battery_voltage))
                        self.battery_voltage_monitoring=0
                elif self.battery_voltage<12:
                    if self.battery_voltage_monitoring==0 or self.battery_voltage_monitoring==1:
                        log.add("WB0", "%s"%(self.battery_voltage))
                        self.battery_voltage_monitoring=2
                elif self.battery_voltage<11:
                    if self.battery_voltage_monitoring==0 or self.battery_voltage_monitoring==2:
                        log.add("EB0", "%s"%(self.battery_voltage))
                        self.battery_voltage_monitoring=1

                if self.battery_capacity>=50:
                    if self.battery_capacity_monitoring!=self.battery_capacity:
                        log.add("DB3", "%s"%(self.battery_capacity))
                        self.battery_capacity_monitoring=self.battery_capacity
                elif self.battery_capacity<50:
                    if self.battery_capacity_monitoring!=self.battery_capacity:
                        log.add("WB1", "%s"%(self.battery_capacity))
                        self.battery_capacity_monitoring=self.battery_capacity
                elif self.battery_capacity<25:
                    if self.battery_capacity_monitoring!=self.battery_capacity:
                        log.add("EB1", "%s"%(self.battery_capacity))
                        self.battery_capacity_monitoring=self.battery_capacity

                if self.battery_current<=10:
                    if self.battery_current_monitoring==1 or self.battery_current_monitoring==2:
                        log.add("DB1", "%s"%(self.battery_current))
                        self.battery_current_monitoring=0
                elif self.battery_current>10:
                    if self.battery_current_monitoring==0 or self.battery_current_monitoring==1:
                        log.add("WB2", "%s"%(self.battery_current))
                        self.battery_current_monitoring=2
                elif self.battery_current>15:
                    if self.battery_current_monitoring==0 or self.battery_current_monitoring==2:
                        log.add("EB2", "%s"%(self.battery_current))
                        self.battery_current_monitoring=1
                
                if self.battery_watts<=150:
                    if self.battery_watts_monitoring==1 or self.battery_watts_monitoring==2:
                        log.add("DB2", "%s"%(self.battery_watts))
                        self.battery_watts_monitoring=0
                elif self.battery_watts>150:
                    if self.battery_watts_monitoring==0 or self.battery_watts_monitoring==1:
                        log.add("WB3", "%s"%(self.battery_watts))
                        self.battery_watts_monitoring=2
                elif self.battery_watts>200:
                    if self.battery_watts_monitoring==0 or self.battery_watts_monitoring==3:
                        log.add("EB3", "%s"%(self.battery_watts))
                        self.battery_watts_monitoring=1

            def controller(self, controller: Controller) -> None:
                """
                Capture for the controllers. 
                Enter controller you wish to log. 
                
                Args:
                controller= Controller()
                """

                controllerid=id(controller)

                if controllerid not in self.button_values:
                    self.button_values[controllerid]=[True,True,True,True,True,True,True,True,True,True,True,True]

                    self.button_objs[controllerid] = [
                    controller.buttonA,
                    controller.buttonB,
                    controller.buttonX,
                    controller.buttonY,
                    controller.buttonUp,
                    controller.buttonDown,
                    controller.buttonLeft,
                    controller.buttonRight,
                    controller.buttonL1,
                    controller.buttonL2,
                    controller.buttonR1,
                    controller.buttonR2,
                    ]

                    self.ctrl_name[controllerid]=str(controller)

                
                if controllerid not in self.axis:
                    self.axis[controllerid]=[0, 0, 0, 0]

                self.c_axis1 = controller.axis1.position()
                self.c_axis2 = controller.axis2.position()
                self.c_axis3 = controller.axis3.position()
                self.c_axis4 = controller.axis4.position()

                if self.c_axis1 != 0 and not (self.axis[controllerid][0] >= self.c_axis1 - log.tolrance and self.axis[controllerid][0] <= self.c_axis1 + log.tolrance):
                    log.add(log.controller_axis, "%s, Axis1, %d"%(self.ctrl_name[controllerid], self.c_axis1))
                    self.axis[controllerid][0] = self.c_axis1
                elif self.c_axis1 == 0 and self.axis[controllerid][0] != 0:
                    log.add(log.controller_axis, "%s, Axis1, 0"%(self.ctrl_name[controllerid]))
                    self.axis[controllerid][0] = 0

                if self.c_axis2 != 0 and not (self.axis[controllerid][1] >= self.c_axis2 - log.tolrance and self.axis[controllerid][1] <= self.c_axis2 + log.tolrance):
                    log.add(log.controller_axis, "%s, Axis2, %d"%(self.ctrl_name[controllerid], self.c_axis2))
                    self.axis[controllerid][1] = self.c_axis2
                elif self.c_axis2 == 0 and self.axis[controllerid][1] != 0:
                    log.add(log.controller_axis, "%s, Axis2, 0"%(self.ctrl_name[controllerid]))
                    self.axis[controllerid][1] = 0

                if self.c_axis3 != 0 and not (self.axis[controllerid][2] >= self.c_axis3 - log.tolrance and self.axis[controllerid][2] <= self.c_axis3 + log.tolrance):
                    log.add(log.controller_axis, "%s, Axis3, %d"%(self.ctrl_name[controllerid], self.c_axis3))
                    self.axis[controllerid][2] = self.c_axis3
                elif self.c_axis3 == 0 and self.axis[controllerid][2] != 0:
                    log.add(log.controller_axis, "%s, Axis3, 0"%(self.ctrl_name[controllerid]))
                    self.axis[controllerid][2] = 0

                if self.c_axis4 != 0 and not (self.axis[controllerid][3] >= self.c_axis4 - log.tolrance and self.axis[controllerid][3] <= self.c_axis4 + log.tolrance):
                    log.add(log.controller_axis, "%s, Axis4, %d"%(self.ctrl_name[controllerid], self.c_axis4))
                    self.axis[controllerid][3] = self.c_axis4
                elif self.c_axis4 == 0 and self.axis[controllerid][3] != 0:
                    log.add(log.controller_axis, "%s, Axis4, 0"%(self.ctrl_name[controllerid]))
                    self.axis[controllerid][3] = 0

                # Button logging for controller.

                for i in range(12):
                    if self.button_objs[controllerid][i].pressing():
                        if self.button_values[controllerid][i]:
                            log.add(log.controller_button, "%s, %s, Pressed"%(self.ctrl_name[controllerid], self.button_names[i]))
                            self.button_values[controllerid][i] = False
                    else:
                        if not self.button_values[controllerid][i]:
                            log.add(log.controller_button, "%s, %s, Released"%(self.ctrl_name[controllerid], self.button_names[i]))
                            self.button_values[controllerid][i] = True

            def variable(self, name: str, value: Any) -> None:
                """
                Capture for int, float, and bool variables. 
                Enter name of variable in a string and then the variable you wish to log.
                
                Args:
                name = String;
                value = Any;
                """

                if value != self.variables[name]:
                    log.add(log.variable, "%s, Val %s"%(name, value))
                    self.variables[name] = value

            def const_variable(self, name: str, value: Any) -> None:
                log.add(log.variable, "%s, Val %s"%(name, value))

    class Log:
        """Main object for the CLEAR import. \n To start logging use the "logstart()" function in this object to do the main logging if you need help with its inputs use help() over the "logstart()" function."""
                    
        def __init__(self):
            if not brain.sdcard.exists("ACPv1/Data/loghistory.txt"):
                brain.sdcard.savefile("ACPv1/Data/loghistory.txt", bytearray(b"0                   \n"))

            self.MiscMotors: list[Motor]=[]
            self.MiscMotorsName: list[str]=[]
            self.LeftMotors: list[Motor]=[]
            self.RightMotors: list[Motor]=[]
            self.capture=Capture()
            self.archive=Archive()
            self._index:int=0
            self.format:str="utf-8"  # General format for all files in the code.
            self._cache:bytearray=bytearray()
            self.brainscreen:bool=False  # Used to see if need to print to brain screen.
            self.controller_interface=False  # Bool for ControllerInterface.py use.
            self.tolrance:int=3  # Tolerance for controller stick diffrence when not recording and for general tolrance for sensors.
            self.printing:bool=True
            self.logging:bool=True
            self.buffer=bytearray(20480)
            self._bufferSize=0
            self._buffer_offset=0
            self._last_write=0
            self.robot_active=False
            self.memory_change="DSM0"
            self.module_change="DSP0"
            self.aton_start="DSC0"
            self.controller_axis="DC1"
            self.controller_button="DC0"
            self.variable="DV0"
            self.VariablesAdded=[]

            brain.sdcard.savefile("ACPv1/Config/Logstart.txt")  # Clears Logstart file for refresh of instructions in it.

            # Predefined Log Codes dictionary
            self.codes:dict={
            """Main dictionary for CLEAR"""
                    "EB0": b"<Batt ERR: Very Low Volt>",
                    "EB1": b"<Batt ERR: Very Low Batt>",
                    "EB2": b"<Batt ERR: Very High Curr>",
                    "EB3": b"<Batt ERR: Very High Watt>",
                    "EB4": b"<Batt ERR: Very High Temp>",
                    "WB0": b"<Batt WARN: Low Volt>",
                    "WB1": b"<Batt WARN: Low Batt>",
                    "WB2": b"<Batt WARN: High Curr>",
                    "WB3": b"<Batt WARN: High Watt>",
                    "WB4": b"<Batt WARN: High Temp>",
                    "DB0": b"<Batt DATA: Volt Normal>",
                    "DB1": b"<Batt DATA: Curr Normal>",
                    "DB2": b"<Batt DATA: Watt Normal>",
                    "DB3": b"<Batt DATA: Capacity Changed>",
                    "DB4": b"<Batt DATA: Temp Normal>",
                    "DA1": b"<Aton DATA: Recording Stopped>",
                    "DA2": b"<Aton DATA: Recording Saved>",
                    "DA3": b"<Aton DATA: Recording Loaded>",
                    "DS0": b"<System DATA: Init setup Done>",
                    "DS1": b"<System DATA: Archived Log>",
                    "DS2": b"<System DATA: Index Log History Done>",
                    "EM0": b"<Motor ERR: Very Hot>",
                    "EM1": b"<Motor ERR: Disconnected>",
                    "EM2": b"<Motor ERR: Very High Power>",
                    "EM3": b"<Motor ERR: Very High Current>",
                    "WM0": b"<Motor WARN: Hot>",
                    "WM1": b"<Motor WARN: High Power>",
                    "WM2": b"<Motor WARN: High Current>",
                    "DM0": b"<Motor DATA: Temp Normal>",
                    "DM1": b"<Motor DATA: Power Normal>",
                    "DM2": b"<Motor DATA: Current Back To Normal>",
                    "DV0": b"<Var DATA: Changed>",
                    "DC0": b"<Cont DATA: Button Changed>",
                    "DC1": b"<Cont DATA: Axis Changed>",
                    "DPW0": b"<Pwm DATA: Value Changed>",
                    "DP0": b"<Pot DATA: Value Changed>",
                    "DLS1": b"<Limit DATA: Released>",
                    "DLS0": b"<Limit DATA: Pressed>",
                    "DO3": b"<Optical DATA: Installed>",
                    "EO0": b"<Optical ERROR: Disconnected>",
                    "DO1": b"<Optical DATA: Detected Object>",
                    "DO0": b"<Optical DATA: Color Changed. Color:",
                    "DO2": b"<Optical DATA: Lost Object>",
                    "DI7": b"<Inert DATA: Installed>",
                    "DI2": b"<Inert DATA: Calibrating>",
                    "DI3": b"<Inert DATA: Calibration Complete>",
                    "DI0": b"<Inert DATA: Rotation Changed>",
                    "DI9": b"<Inert DATA: Roll Changed>",
                    "DI8": b"<Inert DATA: Pitch Changed>",
                    "DI1": b"<Inert DATA: Heading Changed>",
                    "DI4": b"<Inert DATA: X Axis Changed>",
                    "DI5": b"<Inert DATA: Y Axis Changed>",
                    "DI6": b"<Inert DATA: Z Axis Changed>",
                    "EI0": b"<Inert ERROR: Disconnected>",
                    "DDS3": b"<Dist DATA: Installed>",
                    "EDS0": b"<Dist ERROR: Disconnected>",
                    "DDS0": b"<Dist DATA: Detected Object>",
                    "DDS1": b"<Dist DATA: Distance Changed>",
                    "DDS4": b"<Dist DATA: Lost Object>",
                    "DR0": b"<Rotation DATA: Installed>",
                    "ER0": b"<Rotation ERROR: Disconnected>",
                    "DR1": b"<Rotation DATA: Angle Changed>",
                    "DR2": b"<Rotation DATA: Position Changed>",
                    "DDI0": b"<Digital DATA: High>",
                    "DDI1": b"<Digital DATA: Low>",
                    "DAI0": b"<Analog DATA: Changed Value>",
                    "DBS0": b"<Bumper DATA: Pressed>",
                    "DBS1": b"<Bumper DATA: Released>",
                    "DSM0": b"<Mem DATA: Memory Useage Changed> ",
                    "DSP0": b"<Sys DATA: New module(s) added>",
                    "DSC0": b"<Comp DATA: Aton Started>",
                    "DSC1": b"<Comp DATA: Driver Started>",
                    "DSC2": b"<Comp DATA: Connected>",
                    "DSC3": b"<Comp DATA: Field Connected>",
                    "DSC4": b"<Comp DATA: Field Disconnected>",
                    "DSC5": b"<Comp DATA: Disconnected>"
                    }

            self.reversecodes: dict= {value: key for key, value in self.codes.items()}
            
            # Setting up Log Files if they dont exist and setting index.
            log_number=0
            self._log_lines=1  # Lines in Log.csv including header; used by Archive.log().
            if not brain.sdcard.exists("Log.csv"):
                brain.sdcard.savefile("Log.csv", bytearray("log Start: \n", self.format))
            else:
                with open("Log.csv", 'rb') as log_file:
                    chunk_size=10240
                    while True:
                        chunk=log_file.read(chunk_size)
                        if not chunk:
                            break

                        log_number+=chunk.count(b'\n')

                self._index= log_number - 1
                self._log_lines=log_number

        def append_log(self) -> None:
            """
            Appends to log file.

            Args:
            entry= String
            """

            if ((log_time.time()-self._last_write>3000 and self._bufferSize !=0) and self.robot_active) or self._buffer_offset > 2200: 
                brain.sdcard.appendfile("Log.csv", self.buffer[0:self._buffer_offset])
                print("saved.")
                self._buffer_offset=0
                self._last_write=log_time.time()
                self._bufferSize=0
                self.robot_active=False
        
        def brain_read(self) -> None:
            """
            Prints to brain screen.

            Args:
            entry= String
            """

            if brain.screen.row()>=20:
                brain.screen.clear_screen()
                brain.screen.set_cursor(1,1)

            entry: list[bytes]=[self.entry]

            if len(self.entry) >= 81:
                chunk_size=81
                entry=[self.entry[i : i + chunk_size] for i in range(0, len(self.entry), chunk_size)]

            if b"DATA" in self.entry:
                brain.screen.set_pen_color(Color.GREEN)
            elif b"WARN" in self.entry:
                brain.screen.set_pen_color(Color.YELLOW)
            elif b"ERR" in self.entry:
                brain.screen.set_pen_color(Color.RED)
            else:
                brain.screen.set_pen_color(Color.WHITE)

            for i in range(len(entry)):
                brain.screen.print(entry[i].decode(log.format))
                brain.screen.new_line()
        
        def add(self, add_code: str, add_details: Any) -> None:
            """
            Main funtion for Log.

            Takes code and the added details gets runtime and index. 
            Then, prints it, puts them in Log or cache, and see if it needs to print to brain screen. 
            Enter code then the details you want as a string.

            Args:
            add_code= String
            add_details= Any
            """
                
            timestamp: int = log_time.time()
            self.entry: bytes = b"%d [%d ms], %s, %s\n" %(self._index, timestamp, self.codes.get(add_code), add_details)
            self._bufferSize: int = len(self.entry)

            pack_into(b"=%ds"%(self._bufferSize), self.buffer, self._buffer_offset, self.entry)
            self._buffer_offset += self._bufferSize

            if self.logging:
                self.append_log()

            if self.brainscreen:  # Checks if pinting to brainscreen is enabled.
                self.brain_read()
            
            if self.printing:
                print(self.entry)
            
            # if log_link.is_linked():
            #     log_link.send(self.entry.decode(log.format))

            if self.controller_interface and (b"ERR" in self.entry or b"WARN" in self.entry):
                CInterface.add_to_buffer("%s %s" %(add_code, add_details))

            self._index += 1
            
        def add_codes(self, code_add: str, Decoded_text: str) -> None:
            """
            Adds codes to the codes dictionary. 
            Enter new code key, then the full string.

            Args:
            code_add= String
            Decoded_text= String
            """

            self.codes.update({code_add : b"%s"%(Decoded_text)})
            self.reversecodes.update({b"%s"%(Decoded_text) : code_add})

        def remove_codes(self, code_remove: str) -> None:
            """
            Removes codes from dictionary.
            Enter code key to remove.

            Args:
            code_remove= String
            """

            if code_remove in self.codes:
                self.codes.pop(code_remove)
            else:
                print("Code Not Found In Log Codes")

        def edit_codes(self, code_edit: str, new_decoded_text: str) -> None:
            """
            Edits existing codes in dictionary. 
            Enter code key and then new full string
            
            Args:
            code_edit= String
            new_decoded_text= String
            """

            if code_edit in self.codes:
                self.codes.update({code_edit : "%s"%(new_decoded_text)})

        # Clearing the log file
        def clear(self) -> None:
            """
            Clears the Log.csv file.
            
            Args:
            None
            """

            brain.sdcard.savefile("Log.csv", bytearray("Log Start: \n", self.format))
        
        def add_logstart(self, funtion) -> None:
            """
            Used in logstart. 
            Enter the funtion for variables like so "log.capture.variable()" then in the inner parentheses add the name of variable as a string and the variable. 
            Can also be used for any capture funtion in CLEAR.

            Args:
            funtion= Funtion for object Log
            """

            brain.sdcard.appendfile("ACPv1/Config/Logstart.txt" , bytearray(funtion + "\n", self.format))
            
        def auto_start(self):
            """
            The main way to CLEAR.
            All that is need is to call it.

            Args:
            None
            """

            start:int=log_time.time()

            self.format:str=str(settings.settings.get('format_used ')).strip()
            self.tolrance:int=int(str(settings.settings.get('default_tolrance ')))
            wait_time_logging:int=int(str(settings.settings.get('logging_loop_wait ')))

            if "True" in str(settings.settings.get('gc_use ')):
                gc_use:bool=True
            else:
                gc_use:bool=False

            if "True" in str(settings.settings.get('log_battery ')):
                log_battery:bool=True
            else:
                log_battery:bool=False

            if "True" in str(settings.settings.get('log_memory ')):
                log_memory:bool=True
            else:
                log_memory:bool=False

            if "True" in str(settings.settings.get('log_modules ')):
                log_modules:bool=True
            else:
                log_modules:bool=False

            if "True" in str(settings.settings.get('print_read ')):
                self.printing:bool=True
            else:
                self.printing:bool=False

            if "True" in str(settings.settings.get('sdcard_read ')):
                self.logging:bool=True
            else:
                self.logging:bool=False

            if "True" in str(settings.settings.get('brain_read ')):
                self.brainscreen:bool=True
            else:
                self.brainscreen:bool=False

            if "True" in str(settings.settings.get('controller_interface ')):
                self.controller_interface=True
            else:
                self.controller_interface=False
            
            if self.brainscreen:
                brain.screen.set_font(FontType.MONO12)
            
            if "True" in str(settings.settings.get('auto_do_variables ')):
                auto_do_variables:bool=True
            else:
                auto_do_variables:bool=False

            if "True" in str(settings.settings.get('auto_do_control ')):
                auto_do_control:bool=True
            else:
                auto_do_control:bool=False

            if "True" in str(settings.settings.get('auto_do_three_wire ')):
                auto_do_three_wire:bool=True
            else:
                auto_do_three_wire:bool=False

            if "True" in str(settings.settings.get('auto_do_smart_port ')):
                auto_do_smart_port:bool=True
            else:
                auto_do_smart_port:bool=False

            if "True" in str(settings.settings.get('auto_do_motors ')):
                auto_do_motors:bool=True
            else:
                auto_do_motors:bool=False

            if "True" in str(settings.settings.get('auto_do_controller ')):
                auto_do_controller:bool=True
            else:
                auto_do_controller:bool=False

            self.archive.index_history()
            if brain.sdcard.filesize("Log.csv") > 100000:
                self.archive.log()

            self.controllers: List[Controller]=[]

            scope=dir()

            log_add_logstart = self.add_logstart

            def set_var(name: str, obj):
                if name.isupper() or ((name.endswith("__") and name.startswith("__"))):  # Check if variable is all caps and is a dunder variable eg. "TOTAL" or "__path__" repectively.
                    log.capture.const_variable(name, obj)
                    return
                
                log_add_logstart("_cv('%s', %s)"%(name, name.replace("'", "")))
                self.VariablesAdded.append(name)

            def set_motor(name, obj):
                if "Left" in name or "left" in name:
                    self.LeftMotors+=[obj]
                elif "Right" in name or "right" in name:
                    self.RightMotors+=[obj]
                else:
                    self.MiscMotors+=[obj]
                    self.MiscMotorsName+=[name]

            def set_controller(name, obj):
                self.controllers+=[obj]

                if ("Interface", "interface") in name:
                    Thread(lambda: CInterface.start(obj))

            def set_inertial(name, obj):
                log_add_logstart("_spi(%s)"%(name.replace("'", "")))

            def set_optical(name, obj):
                log_add_logstart("_spo(%s)"%(name.replace("'", "")))

            def set_rotation(name, obj):
                log_add_logstart("_spr(%s, '%s')"%(name.replace("'", ""), name))

            def set_distance(name, obj):
                log_add_logstart("_spd(%s)"%(name.replace("'", "")))

            def set_bumper(name, obj):
                log_add_logstart("_twb(%s)"%(name.replace("'", "")))

            def set_limit(name, obj):
                log_add_logstart("_twl(%s)"%(name.replace("'", "")))

            def set_digital_in(name, obj):
                log_add_logstart("_twd(%s)"%(name.replace("'", "")))

            def set_potv2(name, obj):
                log_add_logstart("_twp(%s)"%(name.replace("'", "")))

            def set_analog(name, obj):
                log_add_logstart("_twa(%s)"%(name.replace("'", "")))

            def set_comp(name, obj):
                log_add_logstart("_sc(%s)"%(name.replace("'", "")))

            ConfigDict = {
                "<class 'int'>" : set_var if auto_do_variables else None,
                "<class 'bool'>" : set_var if auto_do_variables else None,
                "<class 'float'>" : set_var if auto_do_variables else None,
                "<class 'str'>" : set_var if auto_do_variables else None,
                "<class 'list'>" : set_var if auto_do_variables else None,
                "<class 'dict'>" : set_var if auto_do_variables else None,
                "<class 'tuple'>" : set_var if auto_do_variables else None,
                "<class 'motor'>" : set_motor if auto_do_motors else None,
                "<class 'controller'>" : set_controller if auto_do_controller else None,
                "<class 'inertial'>" : set_inertial if auto_do_smart_port else None,
                "<class 'optical'>" : set_optical if auto_do_smart_port else None,
                "<class 'rotation'>" : set_rotation if auto_do_smart_port else None,
                "<class 'distance'>" : set_distance if auto_do_smart_port else None,
                "<class 'triport_bumper'>" : set_bumper if auto_do_three_wire else None,
                "<class 'triport_limit'>" : set_limit if auto_do_three_wire else None,
                "<class 'triport_digitalin'>" : set_digital_in if auto_do_three_wire else None,
                "<class 'triport_potv2'>" : set_potv2 if auto_do_three_wire else None,
                "<class 'triport_analog'>" : set_analog if auto_do_three_wire else None,
                "<class 'comp'>" : set_comp if auto_do_control else None  
            }

            for item in scope:
                
                try:
                    eval_item = eval(item)
                except NameError:
                    continue

                
                func = ConfigDict.get(str(type(eval_item)))
                if func != None:
                    func(item, eval_item)

            ModulesChecked=[]

            for Module, ModuleType in sys.modules.items():

                if Module in ModulesChecked:
                    continue

                exec("import %s"%(Module))

                #print(ModuleType)

                ModulesChecked.append(Module)
                try:
                    ModuleLogging=dir(ModuleType)
                except NameError:
                    continue

                for item in ModuleLogging:
                    
                    try:
                        item_type=str(type(eval("%s.%s"%(Module, item))))
                        # print(item, item_type)
                    except NameError:
                        continue
                    except AttributeError:
                        continue

                    if  (item_type == "<class 'int'>" or item_type == "<class 'bool'>" or item_type == "<class 'float'>" or item_type == "<class 'str'>" or item_type == "<class 'list'>" or item_type == "<class 'dict'>" or item_type == "<class 'tuple'>") and auto_do_variables and item not in self.VariablesAdded:
                        log.add_logstart("_cv('%s.%s', %s.%s)"%(Module, item, Module, item.replace("'", "")))
                        self.VariablesAdded.append(item)
                    
            del auto_do_variables, auto_do_three_wire, auto_do_control, auto_do_motors, auto_do_smart_port, ConfigDict, scope, ModulesChecked, log_add_logstart
            del set_var, set_motor, set_controller, set_inertial, set_optical, set_rotation, set_distance, set_bumper, set_limit, set_digital_in, set_potv2, set_analog, set_comp

            # Monitoring entries are set up once here, so the loop never checks for them.
            setup_motor=self.capture.smartport.setup_motor
            for motor_ in self.MiscMotors:
                setup_motor(motor_)
            if self.LeftMotors and self.RightMotors:
                self.capture.leftside=self.LeftMotors[0]
                self.capture.rightside=self.RightMotors[0]
                self.capture.setup_drivetrain()
            del setup_motor

            _exec=exec
            lwait=wait
            capture_memory=self.capture.system.memoryuse
            capture_modules=self.capture.system.modules
            capture_battery=log.capture.battery
            timer=log_time.time
            gc_collect=collect
            motorcapture=log.capture.smartport.motor
            drivetraincapture=log.capture.drivetrain
            controllercapture=log.capture.controller
            log_check=log.append_log
            drivetrainuse= True if self.LeftMotors and self.RightMotors else False
            controllers = self.controllers

            # Loads extra funtions from file.
            try:
                addedfuntion=brain.sdcard.loadfile("ACPv1/Config/Logstart.txt").decode(self.format)
                added_bytes=compile(addedfuntion, '<string>' ,'exec', 0, False, 2)
                added_bytes_used=True
            except AttributeError:
                addedfuntion=""
                added_bytes=compile("", '<string>' ,'exec', 0,  True, 2)
                added_bytes_used=False
            
            del addedfuntion

            # Logstart lines run with these capture functions as locals (one dict lookup each,
            # instead of log -> .capture -> .smartport -> .func). Variables still come from the live globals.
            exec_globals=globals()
            cap=log.capture
            exec_locals={
                "_cv": cap.variable,
                "_spi": cap.smartport.inertial,
                "_spo": cap.smartport.optical,
                "_spr": cap.smartport.rotation,
                "_spd": cap.smartport.distance,
                "_twb": cap.threewire.bumper,
                "_twl": cap.threewire.limit,
                "_twd": cap.threewire.digitalinput,
                "_twp": cap.threewire.potentiometer,
                "_twa": cap.threewire.analog,
                "_sc": cap.system.control,
            }
            del cap

            # Logs system start.
            self.add("DS0", "%d MSEC"%(log_time.time()-start))
            
            gc_collect()

            while True:
                for _ in range(2000):
                    start:int=timer()

                    if not self.robot_active:
                        if not auto_do_controller:
                            self.robot_active=True
                        
                        if len(controllers)>0:
                            if  (controllers[0].axis2.position() !=0 or controllers[0].axis3.position() !=0):
                                self.robot_active=True
                        else:
                            self.robot_active=True
                    else:
                        log_check()

                    if controllers:
                        for controller in controllers:
                            controllercapture(controller)

                    if added_bytes_used:
                        _exec(added_bytes, exec_globals, exec_locals)
                    
                    if self.MiscMotors:
                        motorcapture()

                    if drivetrainuse:
                        drivetraincapture(self.LeftMotors, self.RightMotors)

                    if log_memory:
                        capture_memory()

                    if log_modules:
                        capture_modules()
                    
                    if log_battery:
                        capture_battery()

                    lwait(wait_time_logging - (timer() - start))

                if gc_use:
                    gc_collect()
    
    class Archive:
            """
            Main object for archiving files made by CLEAR.
            """
            
            def log(self) -> None:
                """
                Archives the oldest lines of Log.csv into loghistory.txt, keeping the newest 2000.
                No memoryview (stripped from V5 MicroPython 1.13): full chunks are written
                straight from one reused buffer; only the last partial chunk is sliced.
                """
                speed=log_time.time()
                KEEP=2000
                HIST="ACPv1/Data/loghistory.txt"
                TMP="ACPv1/Data/temp.tmp"
                CHUNK=32768
                FLUSH=4096  # Archive entries are joined and written about every 4 KB.

                total=log._log_lines - 1
                to_archive=total - KEEP
                if to_archive <= 0:
                    return

                collect()
                buf=bytearray(CHUNK)

                def copy(src, dst):
                    if buf != None:
                        readinto=src.readinto
                        write=dst.write
                        while True:
                            n=readinto(buf)
                            if not n:
                                break
                            write(buf if n == CHUNK else buf[:n])

                rc={text: code.encode() for text, code in log.reversecodes.items()}
                rc_get=rc.get

                archived=0
                pending=[]
                size=0
                with open("Log.csv", "rb") as f:
                    with open(HIST, "ab") as h:
                        header=f.readline()
                        readline=f.readline
                        write=h.write
                        for _ in range(to_archive):
                            line=readline()
                            if not line:
                                break
                            parts=line.rstrip(b"\r\n").split(b", ")
                            p0=parts[0]
                            ts=int(p0[p0.find(b"[") + 1 : p0.rfind(b" ms")])
                            code=parts[1].strip() if len(parts) > 1 else b""
                            entry=b"%x,%s,%s\n" % (ts, rc_get(code, code), b" ".join(parts[2:]))
                            pending.append(entry)
                            size+=len(entry)
                            if size >= FLUSH:
                                write(b"".join(pending))
                                pending=[]
                                size=0
                            archived+=1
                        if pending:
                            write(b"".join(pending))
                        pending=None

                    with open(TMP, "wb") as t:
                        t.write(header)
                        copy(f, t)

                with open(TMP, "rb") as t:
                    with open("Log.csv", "wb") as f:
                        copy(t, f)

                with open(HIST, "r+b") as h:
                    first=h.readline()
                    new_header=b"%-20d\n" % (int(first) + archived)
                    in_place=len(first) == len(new_header)
                    if in_place:
                        h.seek(0)
                        h.write(new_header)

                if not in_place:
                    with open(HIST, "rb") as h:
                        h.readline()
                        with open(TMP, "wb") as t:
                            t.write(new_header)
                            copy(h, t)
                    with open(TMP, "rb") as t:
                        with open(HIST, "wb") as h:
                            copy(t, h)

                brain.sdcard.savefile(TMP)  # Empty temp.tmp so it does not hold SD space.
                buf=None
                log._log_lines=1 + total - archived
                collect()
                log.add("DS1", str(log_time.time() - speed) + " MSEC")

            def index_history(self) -> None:
                """
                Gets lines of loghistory puts number in file.
                
                Args:
                None
                """

                speed=log_time.time()
                index=0
                
                with open("ACPv1/Data/loghistory.txt", 'r') as file:
                    file.seek(0)
                    index=int(file.readline())

                log._index+=index
                log.add("DS2", str(log_time.time() - speed) + " MSEC")

            def recall_log(self) -> None:
                """
                Unarchives The log into logrecalled.csv. Reads both old ", " and new "," entries.

                Args:
                None
                """

                print("recalling...")
                codes=log.codes
                out=[]
                index=0
                with open("ACPv1/Data/loghistory.txt", "rb") as f, open("logrecalled.csv", "ab") as o:
                    f.readline()  # Skip the count header.
                    for line in f:
                        parts=line.rstrip(b"\r\n").split(b",", 2)
                        if len(parts) < 2:
                            continue
                        code=parts[1].strip().decode()
                        details=parts[2].strip() if len(parts) > 2 else b""
                        out.append(b"%d [%d ms], %s, %s\n" % (index, int(parts[0].strip(), 16), codes.get(code, code.encode()), details))
                        index+=1
                        if len(out) >= 200:
                            o.write(b"".join(out))
                            out=[]
                    if out:
                        o.write(b"".join(out))
                print("Recall done.")

    class Settings:
        """Used to congigure the log in a more permenet way using the Sd card"""

        def __init__(self):
            self.changes=""
            self.settings={}
            self.default_settings_dictonary={
                "brain_read": False,
                "print_read": True,
                "sdcard_read": True,
                "controller_interface": True,
                "gc_use": False,
                "archive_log": True,
                "archive_recordings": True,
                "log_memory": False,
                "log_modules": True,
                "log_battery": True,
                "logging_loop_wait": 200,
                "recording_loop_wait": -1,
                "format_used": "utf-8",
                "auto_do_motors": True,
                "auto_do_variables": True,
                "auto_do_control": True,
                "auto_do_three_wire": True,
                "auto_do_smart_port": True,
                "auto_do_controller": True,
                "default_tolrance": 3,
                "memory_tolrance_KB": 100,
                "distance_tolrance_MM": 100,
                "inertial_gyro_tolrance_DEGREES": 5,
                "inertial_axis_tolrance_Gs": 0.5,
            }
            
            if brain.sdcard.is_inserted() and not brain.sdcard.exists("ACPv1/Config/settings.txt"):
                setting=""
                for value, key in self.default_settings_dictonary.items():
                    setting+="%s : %s \n"%(value, key)
                brain.sdcard.savefile("ACPv1/Config/settings.txt", bytearray(setting, "utf-8"))
                self.settings_text=brain.sdcard.loadfile("ACPv1/Config/settings.txt").decode("utf-8").split("\n")
                for line in self.settings_text:
                    dict_stuff=line.split(":")

                    if len(dict_stuff) >= 2:
                        self.settings[dict_stuff[0]]=dict_stuff[1]
                
            else:
                self.settings_text=brain.sdcard.loadfile("ACPv1/Config/settings.txt").decode("utf-8").split("\n")
                for line in self.settings_text:
                    dict_stuff=line.split(":")

                    if len(dict_stuff) >= 2:
                        self.settings[dict_stuff[0]]=dict_stuff[1]
    
    settings=Settings()
    log=Log()

    class IFCLA:
        def __init__(self):
            self.OldExcVals=[]
        
        def in_function_auto_start(self):
            GlobalLogging=dir()

            for Item in GlobalLogging:
                try:
                    item_type=str(type(eval(Item)))
                except NameError:
                    continue

                if str(Item) not in log.VariablesAdded and  (item_type == "<class 'int'>" or item_type == "<class 'bool'>" or item_type == "<class 'float'>" or item_type == "<class 'str'>" or item_type == "<class 'list'>" or item_type == "<class 'dict'>" or item_type == "<class 'tuple'>"):
                    log.add_logstart("log.capture.variable('%s', %s)"%(Item, Item.replace("'", "")))

            # Loads extra funtions from file.
            try:
                AddedFuntion=brain.sdcard.loadfile("ACPv1/Config/Logstart.txt").decode(log.format)
                AddedBytes=compile(AddedFuntion, '<string>' ,'exec', 0,  False, 2)
                AddedBytesUsed=True
            except AttributeError:
                AddedFuntion=""
                AddedBytes=compile("", '<string>' ,'exec', 0,  True, 2)
                AddedBytesUsed=False
            
            del AddedFuntion

            collect()

            while True:
                start:int=log_time.time()

                if AddedBytesUsed:
                    exec(AddedBytes)

                wait(100 - (log_time.time() - start))
        
        def in_function_start(self) -> Thread:
            cla=Thread(self.in_function_auto_start)
            return cla

        def __enter__(self) -> Thread:
            self.Thread=self.in_function_start()
            return self.Thread

        def __exit__(self, ExcType, ExcVal, ExcTb) -> bool:
            if ExcType!=None:

                if ExcVal in self.OldExcVals:
                    return True
                
                self.OldExcVals.append(ExcVal)

                import uio
                if not _errorcreated:
                    brain.sdcard.savefile("Error.txt")
                exeption_string=uio.StringIO(500)
                sys.print_exception(ExcTb, exeption_string)  # type: ignore
                print(exeption_string.getvalue())
                brain.sdcard.appendfile("Error.txt", bytearray(b"<System ERROR> Python Runtime Error. \n %s "%(exeption_string.getvalue())))
            
                del exeption_string, uio
                return True
            else:
                self.Thread.stop()
                return False
            
    
    def Monitor(func):
        """
        Function decorator for using CLA in functions.
        """

        def Monitor_wrapper(*args, **kwargs):
            with IFCLA():
                func()
        
        return Monitor_wrapper
    
    def CLAStart() -> Thread:
        cla=Thread(log.auto_start)
        return cla

except Exception as e:
    import uio
    if not _errorcreated:
        brain.sdcard.savefile("Error.txt")
    exeption_string=uio.StringIO(500)
    sys.print_exception(e, exeption_string)  # type: ignore
    print(exeption_string.getvalue())
    brain.sdcard.appendfile("Error.txt", bytearray("<System ERROR> Python Runtime Error. \n %s "%(exeption_string.getvalue()), "utf-8"))
    
    del exeption_string, uio
)PY_EOF";

// ACPv1/CLEARv2/ControllerInterface.py
constexpr char file_7[] = R"PY_EOF(from vex import *

brain = Brain()

ScreenBuffer = []
YPos = len(ScreenBuffer) - 1

def start(controller: Controller):
    global YPos
    OldYPos = 1

    controller.screen.clear_screen()
    controller.screen.set_cursor(1, 1)
    controller.screen.print("Starting. v1.0")
    wait(1, SECONDS)

    selection=0
    selected=0

    LeftTeamPoints=0
    RightTeamPoints=0
    OldLeftTeamPoints=0
    OldRightTeamPoints=0
    RightAtonBonus=False
    LeftAtonBonus=False
    OldRightAtonBonus=False
    OldLeftAtonBonus=False

    OldCurrent=0
    OldCapacity=0
    OldVoltage=0
    
    last_known_buffer = []

    while True:
        if controller.buttonA.pressing() and selection == 0:
            selection=1
        elif controller.buttonA.pressing() and selection==1:
            selection=2
        elif controller.buttonA.pressing() and selection==2:
            selection=0

        while controller.buttonA.pressing():
            wait(20, MSEC)

        # Keep only the last 30 items
        while len(ScreenBuffer) > 30:
            ScreenBuffer.pop(0)

        if selection == 0:
            # CLEAR Interface

            if selected != 0:
                controller.screen.clear_screen()
                YPos=len(ScreenBuffer)-1
                OldYPos=-1
                selected=0
                wait(50, MSEC)

            if len(ScreenBuffer) > len(last_known_buffer):
                # Calculate the maximum scroll position to bring the newest item to the bottom row
                YPos = max(1, len(ScreenBuffer) - 2)

            # Button presses change the scrolling position
            if controller.buttonUp.pressing():
                YPos -= 1  # Scrolling up decreases the starting row index

                while controller.buttonUp.pressing():
                    wait(20, MSEC)

            if controller.buttonDown.pressing():
                YPos += 1  # Scrolling down increases the starting row index

                while controller.buttonUp.pressing():
                    wait(20, MSEC)
            

            # BOUNDARY CHECK: Prevent scrolling past the limits of your buffer
            # The maximum top row index possible is: (Total Items - 3 available screen rows)
            max_scroll = max(1, len(ScreenBuffer) - 2)
            if YPos < 1:
                YPos = 1
            elif YPos > max_scroll:
                YPos = max_scroll
                
            # Redraw the screen if the buffer changed or the user scrolled
            if ScreenBuffer != last_known_buffer or YPos != OldYPos:
                
                # Loop through the 3 available physical lines on the controller screen
                for i in range(3):
                    controller.screen.set_cursor(i + 1, 1)
                    
                    # Calculate exactly which item in the buffer belongs to this screen line
                    buffer_index = (YPos - 1) + i
                    
                    # Check if this calculated index actually exists in the buffer
                    if buffer_index < len(ScreenBuffer):
                        message = str(ScreenBuffer[buffer_index])
                        padded_message = message + " " * (20 - len(message)) # Pad to clear old text
                        controller.screen.print(padded_message)
                    else:
                        # Clear empty lines on the screen if the buffer has fewer than 3 items
                        controller.screen.print("                    ") 
                
                last_known_buffer = ScreenBuffer.copy()
                OldYPos = YPos
                
        elif selection == 1:
            # Point calculator

            if selected != 1:
                controller.screen.clear_screen()
                controller.screen.set_cursor(3, 1)

                if RightAtonBonus:
                    controller.screen.print("P: %d AB? %s"%(RightTeamPoints + 12, RightAtonBonus))
                else:
                    controller.screen.print("P: %d AB? %s"%(RightTeamPoints, RightAtonBonus))

                wait(50, MSEC)

                controller.screen.set_cursor(1, 1)

                if LeftAtonBonus:
                    controller.screen.print("P: %d AB? %s"%(LeftTeamPoints + 12, LeftAtonBonus))
                else:
                    controller.screen.print("P: %d AB? %s"%(LeftTeamPoints, LeftAtonBonus))

                selected= 1
                wait(50, MSEC)

            if controller.buttonRight.pressing():
                if not RightAtonBonus:
                    RightAtonBonus=True
                else:
                    RightAtonBonus=False

                while controller.buttonRight.pressing():
                    wait(20, MSEC)

            if controller.buttonLeft.pressing():
                if not LeftAtonBonus:
                    LeftAtonBonus=True
                else:
                    LeftAtonBonus=False

                while controller.buttonLeft.pressing():
                    wait(20, MSEC)

            if controller.buttonR1.pressing():
                RightTeamPoints+=5

                while controller.buttonR1.pressing():
                    wait(20, MSEC)

            if controller.buttonR2.pressing():
                RightTeamPoints-=5

                while controller.buttonR2.pressing():
                    wait(20, MSEC)

            if controller.buttonL1.pressing():
                LeftTeamPoints+=5

                while controller.buttonL1.pressing():
                    wait(20, MSEC)

            if controller.buttonL2.pressing():
                LeftTeamPoints-=5

                while controller.buttonL2.pressing():
                    wait(20, MSEC)

            if RightTeamPoints != OldRightTeamPoints or OldRightAtonBonus != RightAtonBonus:
                controller.screen.set_cursor(3,1)

                if RightAtonBonus:
                    Points=RightTeamPoints + 12
                else:
                    Points=RightTeamPoints

                controller.screen.print("P: %d AB? %s          "%(Points, RightAtonBonus))
                OldRightTeamPoints = RightTeamPoints
                OldRightAtonBonus = RightAtonBonus
                wait(50, MSEC)

            if LeftTeamPoints != OldLeftTeamPoints or OldLeftAtonBonus != LeftAtonBonus:
                controller.screen.set_cursor(1,1)

                if LeftAtonBonus:
                    Points=LeftTeamPoints + 12
                else:
                    Points=LeftTeamPoints

                controller.screen.print("P: %d AB? %s          "%(Points, LeftAtonBonus))
                OldLeftTeamPoints = LeftTeamPoints
                OldLeftAtonBonus=LeftAtonBonus

        elif selection == 2:
            # Battery Menu
            
            if selected != 2:
                controller.screen.clear_screen()
                OldVoltage=0
                OldCurrent=0
                OldCapacity=0
                selected=2
                wait(50, MSEC)

            Capacity=brain.battery.capacity()
            Current=brain.battery.current(CurrentUnits.AMP)
            Voltage=brain.battery.voltage(VOLT)

            if Capacity != OldCapacity:
                controller.screen.set_cursor(1, 1)
                controller.screen.print("%d%%"%(Capacity))
                OldCapacity=Capacity
                wait(50, MSEC)

            if Current != OldCurrent:
                controller.screen.set_cursor(2, 1)
                controller.screen.print("%02.1f/20A"%(Current))
                OldCurrent=Current
                wait(50, MSEC)

            if Voltage != OldVoltage:
                controller.screen.set_cursor(3, 1)
                controller.screen.print("%02.1fV"%(Voltage))
                OldVoltage=Voltage

        wait(50, MSEC) # Lower overall wait time for snappier button tracking

def add_to_buffer(data):
    global ScreenBuffer
    ScreenBuffer += [str(data) + "\n"]
)PY_EOF";

// ACPv1/CLEARv2/RE.py
constexpr char file_8[] = R"PY_EOF("""CLEARv2 RE: Record + Encode.

Three classes, in order:
    Recording  saves what the robot does to ACPv1/Data/<name>.clear.record
    Encode     turns that recording into ACPv1/Data/<name>.py (main_script())
    Auton      runs that script: Auton.run_script("<name>", globals())

Records everything the robot does into ACPv1/Data/<name>.clear.record so
Encode (further down) can turn it into a readable auton script.

Usage in main.py:
    rec = Recording()
    rec.start(globals(), "RightAWP_001")   # starts recording in its own thread
    ...drive the robot...
    rec.stop()                             # waits until the file is flushed
    Encode("RightAWP_001").execute()       # safe right after stop()

File format (text, one item per line):
    # CLEAR-RECORD v2                      file header
    # PERIOD 10                            frame period in ms
    # DEVICE <kind> <name> <installed>     one per device found (kind: motor,
                                           inertial, rotation, piston, var)
    # START                                end of header
    T <ms>;                                start of a frame
    <Right1> 332.7000, 217.0 / Pos [DEGREES], Vel [RPM];   every frame
    <inertial> 12.3400 / Rot [DEGREES];                    every frame
    <Xodom> 123.4000 / Pos [DEGREES];                      every frame
    <speed> 12 / Val[int];                 only when it changes
    <grabber> 1 / Val[piston];             only when it changes
"""

from vex import *
import math

try:
    from array import array
except ImportError:
    from uarray import array

brain = Brain()

from .CLA import log as cla


# ---------------------------------------------------------------------------
# Piston wrapper: VEX DigitalOut cannot be read back, so this remembers the
# last value it was set to. Recording swaps every DigitalOut in main for one.
# ---------------------------------------------------------------------------
class DigitalOutWrap():
    def __init__(self, DigitalOutObj: DigitalOut) -> None:
        self.state: bool = False
        self.obj: DigitalOut = DigitalOutObj
        DigitalOutObj.set(False)

    def set(self, state: bool) -> None:
        self.obj.set(state)
        self.state = state


def _installed(obj) -> int:
    """1 if the device reports it is plugged in, 0 if not (1 if unknown)."""
    try:
        return 1 if obj.installed() else 0
    except Exception:
        return 1


class Recording():
    PERIOD_MS = 10

    def __init__(self):
        self.StateHistory = {}          # name -> last value written (change-only events)
        self.FILEPATH = "ACPv1/Data"    # folder already exists on the SD card
        self.MainDict = {}
        self.VariablesAdded = []
        self.Motors = []                # (b"<name> ", MotorObj), resolved once
        self.Inertials = []             # (b"<name> ", InertialObj)
        self.Rotations = []             # (b"<name> ", RotationObj)
        self.Opticals = []
        self.Controllers = []
        self.Distances = []
        self.Bumpers = []
        self.Limits = []
        self.DigitalOuts = []           # names; values are DigitalOutWrap after config
        self.Potsv2s = []
        self.Analogs = []
        self.Header = b""
        self.Timer = Timer()
        self.Run = False
        self.Busy = False               # True while a record loop is still writing
        self.Gen = 0                    # bumps every start(); an old loop sees it and exits
        self.Path = ""                  # file the newest start() records into
        self.Headroom = 500

    # -----------------------------------------------------------------------
    # Config: sort every global in main into the lists above, by type.
    # -----------------------------------------------------------------------
    def _auto_config(self, MainDict: dict):
        self.MainDict = MainDict
        # Fresh lists every time, so recording twice never lists a device twice
        for lst in (self.VariablesAdded, self.Motors, self.Inertials, self.Rotations,
                    self.Opticals, self.Controllers, self.Distances, self.Bumpers,
                    self.Limits, self.DigitalOuts, self.Potsv2s, self.Analogs):
            lst.clear()
        header = [b"# CLEAR-RECORD v2\n", b"# PERIOD %d\n" % self.PERIOD_MS]

        def tag(name):
            return b"<" + name.encode() + b"> "

        def Void(name, obj):
            pass

        def set_var(name, obj):
            self.VariablesAdded.append(name)
            header.append(b"# DEVICE var " + name.encode() + b" 1\n")

        def set_motor(name, obj):
            self.Motors.append((tag(name), obj))
            header.append(b"# DEVICE motor " + name.encode() + b" %d\n" % _installed(obj))

        def set_inertial(name, obj):
            self.Inertials.append((tag(name), obj))
            header.append(b"# DEVICE inertial " + name.encode() + b" %d\n" % _installed(obj))

        def set_rotation(name, obj):
            self.Rotations.append((tag(name), obj))
            header.append(b"# DEVICE rotation " + name.encode() + b" %d\n" % _installed(obj))

        def set_controller(name, obj):
            self.Controllers.append(name)

        def set_optical(name, obj):
            self.Opticals.append(name)

        def set_distance(name, obj):
            self.Distances.append(name)

        def set_bumper(name, obj):
            self.Bumpers.append(name)

        def set_limit(name, obj):
            self.Limits.append(name)

        def set_digital_out(name, obj):
            self.DigitalOuts.append(name)
            header.append(b"# DEVICE piston " + name.encode() + b" 1\n")

        def set_potv2(name, obj):
            self.Potsv2s.append(name)

        def set_analog(name, obj):
            self.Analogs.append(name)

        ConfigDict = {
            "<class 'int'>": set_var,
            "<class 'bool'>": set_var,
            "<class 'float'>": set_var,

            # Disabled for speed.
            # "<class 'str'>" : set_var,
            # "<class 'list'>" : set_var,
            # "<class 'dict'>" : set_var,
            # "<class 'tuple'>" : set_var,

            "<class 'motor'>": set_motor,
            "<class 'controller'>": set_controller,
            "<class 'inertial'>": set_inertial,
            "<class 'optical'>": set_optical,
            "<class 'rotation'>": set_rotation,
            "<class 'distance'>": set_distance,
            "<class 'triport_bumper'>": set_bumper,
            "<class 'triport_limit'>": set_limit,
            "<class 'triport_digitalout'>": set_digital_out,
            "<class 'triport_potv2'>": set_potv2,
            "<class 'triport_analog'>": set_analog,
        }

        # list() so we can replace entries in MainDict while looping
        for name, obj in list(MainDict.items()):
            # Skip constants ("TOTAL") and dunders ("__name__")
            if name.isupper() or (name.startswith("__") and name.endswith("__")):
                continue
            if isinstance(obj, DigitalOutWrap):   # already wrapped (recording twice)
                set_digital_out(name, obj)
                continue
            ConfigDict.get(str(type(obj)), Void)(name, obj)

        for name in self.DigitalOuts:
            obj = MainDict[name]
            if not isinstance(obj, DigitalOutWrap):
                MainDict[name] = DigitalOutWrap(obj)
            else:
                obj.set(False)  # known state at record start

        header.append(b"# START\n")
        self.Header = b"".join(header)

        # Worst-case bytes one frame can add, so the buffer never overflows
        self.Headroom = 32 + 64 * (len(self.Motors) + len(self.Inertials) + len(self.Rotations)
                                   + len(self.VariablesAdded) + len(self.DigitalOuts))

    # -----------------------------------------------------------------------
    # Record loop: one frame every PERIOD_MS.
    # -----------------------------------------------------------------------
    def _loop(self, name: str, gen: int):
        self.Busy = True
        try:
            self._record(name, gen)
        finally:
            self.Busy = False

    def _record(self, name: str, gen: int):
        MainDict = self.MainDict
        FULLFILEPATH = "%s/%s.clear.record" % (self.FILEPATH, name)

        brain.sdcard.savefile(FULLFILEPATH, bytearray(self.Header))  # create file + header

        BufferLen = 34000
        Buffer = bytearray(BufferLen)  # 34 KB buffer
        Offset = 0
        Headroom = self.Headroom
        History = self.StateHistory
        History.clear()

        # Pre-encode names once so the loop never formats a str into bytes
        Vars = [(n, b"<" + n.encode() + b"> ") for n in self.VariablesAdded]
        Pistons = [(n, b"<" + n.encode() + b"> ", MainDict[n]) for n in self.DigitalOuts]
        Motors = self.Motors
        Inertials = self.Inertials
        Rotations = self.Rotations

        def write(entry, Offset):
            n = len(entry)
            Buffer[Offset:Offset + n] = entry
            return Offset + n

        Start = self.Timer.time()
        NextTime = Start
        while self.Run and self.Gen == gen:
            Offset = write(b"T %d;\n" % (self.Timer.time() - Start), Offset)

            # --- continuous: written every frame ---
            for prefix, motor in Motors:
                Offset = write(prefix + b"%.4f, %.1f / Pos [DEGREES], Vel [RPM];\n"
                               % (motor.position(DEGREES), motor.velocity(RPM)), Offset)

            for prefix, imu in Inertials:
                Offset = write(prefix + b"%.4f / Rot [DEGREES];\n" % imu.rotation(DEGREES), Offset)

            for prefix, rot in Rotations:
                Offset = write(prefix + b"%.4f / Pos [DEGREES];\n" % rot.position(DEGREES), Offset)

            # --- events: written only when they change ---
            for n, prefix in Vars:
                val = MainDict.get(n)
                if val is not None and History.get(n) != val:
                    History[n] = val
                    if type(val) is float:
                        Offset = write(prefix + b"%.5f / Val[float];\n" % val, Offset)
                    elif type(val) is bool:
                        Offset = write(prefix + b"%d / Val[bool];\n" % val, Offset)
                    else:
                        Offset = write(prefix + b"%d / Val[int];\n" % val, Offset)

            for n, prefix, wrap in Pistons:
                val = wrap.state
                if History.get(n) != val:
                    History[n] = val
                    Offset = write(prefix + b"%d / Val[piston];\n" % val, Offset)

            if Offset >= BufferLen - Headroom:
                brain.sdcard.appendfile(FULLFILEPATH, Buffer[:Offset])
                Offset = 0

            NextTime += self.PERIOD_MS
            delay = NextTime - self.Timer.time()
            if delay > 0:
                wait(delay, MSEC)
            else:
                NextTime = self.Timer.time()  # overran: resync instead of bursting

        # Final flush, unless a newer start() already reopened this same file
        if Offset and (self.Gen == gen or self.Path != FULLFILEPATH):
            brain.sdcard.appendfile(FULLFILEPATH, Buffer[:Offset])

    def start(self, MainDict, name):
        if self.Run:
            return
        self._wait_done(1000)           # a stop() that did not wait: let it flush first
        self._auto_config(MainDict)
        self.Gen += 1
        gen = self.Gen
        self.Path = "%s/%s.clear.record" % (self.FILEPATH, name)
        self.Run = True
        self.Busy = True                # set here so stop() right after start() still waits
        Thread(lambda: self._loop(name, gen))

    def stop(self, wait_ms: int = 1000):
        """Stop recording. Waits (up to wait_ms) until the last frame is
        flushed to the SD card, so Encode can run right after."""
        self.Run = False
        return self._wait_done(wait_ms)

    def _wait_done(self, wait_ms: int) -> bool:
        waited = 0
        while self.Busy and waited < wait_ms:
            wait(5, MSEC)
            waited += 5
        return not self.Busy

# ###########################################################################
# ENCODE: turns a recording into a readable auton script
# ###########################################################################
class Encode:
    """CLEARv2 Encode: turns a recording into a readable auton script.

        Encode("RightAWP_001").execute()

    reads   ACPv1/Data/RightAWP_001.clear.record   (made by Recording in RE.py)
    writes  ACPv1/Data/RightAWP_001.py             (run it with Auton.run_script)

    It is meant to run once, after the recording, so it trades speed for a
    better script. Steps (each prints progress to the console and brain screen):

        1. Load the recording
        2. Check which sensors were really plugged in (IMU, rotation sensors)
        3. Read the robot config (wheel size, gear ratio, drive sides)
        4. Group motors that move together
        5. Build the drivetrain: distance (odom or motors) and heading (IMU or wheels)
        6. Cut the drive path into moves: straight, arc, turn_to, hold
        7. Turn mechanism groups (intake, lift...) into move_to commands
        8. Attach pistons, variables and mechanism moves to the drive moves by
           position, so they fire at the same spot on the field
        9. Measure how far the script's path is from the recording (tolerance)
       10. Write the script safely: ACPv1/TMP/<name>.clear.tmp first, then
           ACPv1/Data/<name>.py
    """

    # ===========================================================================
    # SETTINGS (edit to trade precision for fewer moves)
    # ===========================================================================
    DATA_DIR = "ACPv1/Data"
    TMP_DIR = "ACPv1/TMP"
    CONFIG_FILE = "ACPv1/Config/ACPv1config.txt"

    DIST_TOL_MM = 5.0        # a move may stray this far (mm) from the recorded path
    HEAD_TOL_DEG = 1.0       # ...and this far in heading (degrees)
    MECH_TOL_DEG = 5.0       # mechanism motors: allowed error in motor degrees

    GROUP_TOL_DEG = 10.0     # two motors are "together" if they never differ more
    GROUP_TOL_FRAC = 0.03    # ...than this many degrees, or this share of their travel
    MOVING_DEG = 5.0         # a motor that moved less than this is ignored

    SENSOR_ALIVE_DEG = 0.5   # a sensor that changed less than this was not plugged in
    ODOM_MIN_CORR = 0.95     # rotation sensor counts as odom above this correlation

    STILL_MMPS = 20.0        # slower than this (mm/s)...
    STILL_DEGPS = 5.0        # ...and turning slower than this (deg/s) is "stopped"
    MIN_HOLD_MS = 150        # stops shorter than this are not written as hold()

    DEFAULT_MM_PER_TURN_DEG = 2.6   # used only if the recording never turned
    WRITE_CHUNK = 2048       # bytes per SD write while saving
    ENCODER_VERSION = "CLEARv2 Encode v1"

    # ===========================================================================
    # Small helpers
    # ===========================================================================
    @staticmethod
    def _progress(name, pct, text):
        """Show progress on the console and the brain screen."""
        msg = "Encode %s: %3d%% %s" % (name, pct, text)
        print(msg)
        try:
            brain.screen.clear_row(1)
            brain.screen.set_cursor(1, 1)
            brain.screen.print(msg)
        except Exception:
            pass


    @staticmethod
    def _zeroed(values):
        """Copy of values with the first one subtracted (start = 0)."""
        out = array("f", values)
        if len(out):
            first = out[0]
            for i in range(len(out)):
                out[i] -= first
        return out


    @staticmethod
    def _span(values):
        return (max(values) - min(values)) if len(values) else 0.0


    @staticmethod
    def _common_prefix(names):
        prefix = names[0]
        for n in names[1:]:
            while not n.startswith(prefix):
                prefix = prefix[:-1]
        return prefix.rstrip("0123456789_")


    @staticmethod
    def _fmt(x, digits=1):
        """Number as text with fixed decimals, never "-0.0"."""
        s = ("%." + str(digits) + "f") % x
        return s[1:] if s.startswith("-") and s.strip("-0.") == "" else s

    # ===========================================================================
    # The recording, loaded into memory
    # ===========================================================================
    class _Recording:
        def __init__(self):
            self.times = array("l", [])    # ms since record start, one per frame
            self.kinds = {}            # name -> "motor" / "inertial" / "rotation" / "piston" / "var"
            self.installed = {}        # name -> True/False from the header
            self.channels = {}         # name -> array of positions/rotations, one per frame
            self.events = []           # (frame, name, kind, value_text)

        def frames(self):
            return len(self.times)


    # ===========================================================================
    # A drive move (one line of the finished script)
    # ===========================================================================
    class _Move:
        def __init__(self, kind, i, j):
            self.kind = kind           # "straight", "arc", "turn", "hold"
            self.i = i                 # first frame
            self.j = j                 # last frame
            self.speed = 0.0
            self.at = []               # (progress, code text)

    def __init__(self, name: str):
        self.name = name
        self.record_path = "%s/%s.clear.record" % (self.DATA_DIR, name)
        self.script_path = "%s/%s.py" % (self.DATA_DIR, name)
        self.tmp_path = "%s/%s.clear.tmp" % (self.TMP_DIR, name)
        self.notes = []            # warnings written into the script header

    # =======================================================================
    # execute(): the whole job, start to finish
    # =======================================================================
    def execute(self) -> bool:
        p = lambda pct, text: self._progress(self.name, pct, text)
        self.notes = []            # fresh notes if execute() runs twice

        p(0, "loading recording")
        rec = self._load(p)
        if rec is None or rec.frames() < 2:
            p(100, "FAILED: recording missing or empty")
            return False

        p(30, "checking sensors")
        imu, rotations = self._live_sensors(rec)

        p(33, "reading robot config")
        cfg = self._read_config()

        p(36, "grouping motors")
        left, right, mech_groups = self._find_groups(rec, cfg)

        drive = None
        if left and right:
            p(42, "building drivetrain")
            drive = self._build_drive(rec, cfg, left, right, imu, rotations)

            p(50, "cutting path into moves")
            moves = self._cut_moves(rec, drive, p)
        else:
            self.notes.append("No drivetrain found (no LeftMotors/RightMotors in config, "
                              "no motor names with left/right). Script is timed only.")
            moves = []

        p(78, "planning mechanism moves")
        events = self._mechanism_events(rec, mech_groups)
        events += self._device_events(rec)

        p(84, "attaching events to moves")
        start_lines, tail_events = self._attach_events(rec, drive, moves, events)

        p(88, "measuring tolerance")
        tol = self._tolerance(rec, drive, moves) if drive else None

        p(90, "writing script")
        text = self._script_text(rec, drive, moves, mech_groups, start_lines,
                                 tail_events, tol)
        ok = self._atomic_write(text.encode("utf-8"), p)
        p(100, "done" if ok else "FAILED while saving")
        return ok

    # =======================================================================
    # 1. Load
    # =======================================================================
    def _load(self, p):
        if not brain.sdcard.exists(self.record_path):
            return None
        rec = self._Recording()
        total = max(brain.sdcard.filesize(self.record_path), 1)
        read = 0
        next_report = 5
        frame = -1
        bad = 0                    # lines that could not be read

        with open(self.record_path, "rb") as f:
            while True:
                raw = f.readline()
                if not raw:
                    break
                read += len(raw)
                line = raw.decode("utf-8").strip()
                if not line:
                    continue

                if line[0] == "#":                         # header
                    parts = line.split()
                    if len(parts) >= 4 and parts[1] == "DEVICE":
                        kind, name = parts[2], parts[3]
                        rec.kinds[name] = kind
                        rec.installed[name] = parts[4] == "1" if len(parts) > 4 else True
                        if kind in ("motor", "inertial", "rotation"):
                            rec.channels[name] = array("f", [])

                elif line[0] == "T":                       # new frame
                    try:
                        t = int(line[2:line.index(";")])
                    except ValueError:                     # cut short by a power loss
                        bad += 1
                        continue
                    frame += 1
                    rec.times.append(t)

                elif line[0] == "<" and frame >= 0:        # a value
                    try:
                        close = line.index(">")
                        name = line[1:close]
                        body = line[close + 2:line.index(" /")]
                        kind = rec.kinds.get(name)
                        if kind == "motor":
                            rec.channels[name].append(float(body.split(",")[0]))
                        elif kind in ("inertial", "rotation"):
                            rec.channels[name].append(float(body))
                        elif kind in ("piston", "var"):
                            tag = line[line.index("[", line.index(" /")) + 1:line.rindex("]")]
                            rec.events.append((frame, name, tag, body.strip()))
                    except (ValueError, IndexError):       # half-written line
                        bad += 1

                pct = read * 100 // total
                if pct >= next_report:
                    p(pct * 30 // 100, "loading recording (%d%%)" % pct)
                    next_report = pct + 5

        # A power cut can leave the last frame half written: trim to the
        # shortest channel so every frame has every value.
        n = len(rec.times)
        for ch in rec.channels.values():
            n = min(n, len(ch))
        if n < len(rec.times):
            self.notes.append("Last %d frame(s) were cut short (power off while "
                              "recording?) and were dropped." % (len(rec.times) - n))
            rec.times = rec.times[:n]
            for name in rec.channels:
                rec.channels[name] = rec.channels[name][:n]
        rec.events = [e for e in rec.events if e[0] < n]
        if bad:
            self.notes.append("%d damaged line(s) in the recording were skipped." % bad)
        return rec

    # =======================================================================
    # 2. Which sensors were really there
    # =======================================================================
    def _live_sensors(self, rec):
        imu = None
        rotations = []
        for name, kind in rec.kinds.items():
            if kind not in ("inertial", "rotation"):
                continue
            alive = rec.installed.get(name, True) and self._span(rec.channels[name]) > self.SENSOR_ALIVE_DEG
            if not alive:
                self.notes.append('%s "%s" never changed: treated as unplugged.' % (kind, name))
                continue
            if kind == "inertial" and imu is None:
                imu = name
            elif kind == "rotation":
                rotations.append(name)
        return imu, rotations

    # =======================================================================
    # 3. Robot config written by ACPv1.start()
    # =======================================================================
    def _read_config(self):
        cfg = {"GearRatio": 1.0, "Wheelsize_MM": 101.6, "OdomWheelSize_MM": 50.8,
               "LeftMotors": [], "RightMotors": []}
        found = False
        try:
            if brain.sdcard.exists(self.CONFIG_FILE):
                text = brain.sdcard.loadfile(self.CONFIG_FILE).decode("utf-8")
                for line in text.split("\n"):
                    if ":" not in line:
                        continue
                    key, value = line.split(":", 1)
                    key, value = key.strip(), value.strip()
                    if key in ("GearRatio", "Wheelsize_MM", "OdomWheelSize_MM"):
                        cfg[key] = float(value)
                        found = True
                    elif key in ("LeftMotors", "RightMotors"):
                        names = value.strip("[]").replace("'", "").replace('"', "")
                        cfg[key] = [s.strip() for s in names.split(",") if s.strip()]
        except Exception:
            pass
        if not found:
            self.notes.append("Robot config not found: used gear 1.0, 4 in wheels. "
                              "Check mm_per_motor_deg.")
        return cfg

    # =======================================================================
    # 4. Group motors that move together
    # =======================================================================
    def _group(self, rec, names):
        """Greedy grouping. Returns [(names, flips)], flips True = mirrored."""
        zero = {n: self._zeroed(rec.channels[n]) for n in names}
        groups = []
        for n in names:
            placed = False
            for g in groups:
                ref = zero[g[0][0]]
                cur = zero[n]
                tol = max(self.GROUP_TOL_DEG, self.GROUP_TOL_FRAC * max(self._span(ref), self._span(cur)))
                same = max(abs(a - b) for a, b in zip(ref, cur))
                mirror = max(abs(a + b) for a, b in zip(ref, cur))
                if same <= tol or mirror <= tol:
                    g[0].append(n)
                    g[1].append(same > tol)
                    placed = True
                    break
            if not placed:
                groups.append(([n], [False]))
        return groups

    def _find_groups(self, rec, cfg):
        motors = [n for n, k in rec.kinds.items() if k == "motor" and rec.installed.get(n, True)]
        motors.sort()

        # Drive sides: config first, then names containing left/right
        left = [n for n in cfg["LeftMotors"] if n in motors]
        right = [n for n in cfg["RightMotors"] if n in motors]
        if not left or not right:
            left = [n for n in motors if "left" in n.lower()]
            right = [n for n in motors if "right" in n.lower()]

        others = [n for n in motors if n not in left and n not in right
                  and self._span(rec.channels[n]) > self.MOVING_DEG]

        left_side = self._side(rec, left)
        right_side = self._side(rec, right)

        mech = []
        taken = set(rec.kinds.keys()) | {"drive", "drive_left", "drive_right"}
        for names, flips in self._group(rec, others):
            gname = self._common_prefix(names) if len(names) > 1 else names[0]
            if not gname or gname in taken or not (gname[0].isalpha() or gname[0] == "_"):
                gname = (gname or "group") + "_group"
            while gname in taken:
                gname += "_"
            taken.add(gname)
            channel = self._group_channel(rec, names, flips)
            mech.append({"name": gname, "motors": names, "flips": flips, "pos": channel})
        return left_side, right_side, mech

    def _side(self, rec, names):
        if not names:
            return None
        groups = self._group(rec, names)
        if len(groups) > 1:
            self.notes.append("Drive side %s did not move as one; check for a "
                              "slipping or unplugged motor." % ", ".join(names))
        # keep every listed motor on the side; flips from the first motor
        flips = []
        ref = self._zeroed(rec.channels[names[0]])
        for n in names:
            cur = self._zeroed(rec.channels[n])
            same = max(abs(a - b) for a, b in zip(ref, cur))
            mirror = max(abs(a + b) for a, b in zip(ref, cur))
            flips.append(mirror < same)
        return {"motors": names, "flips": flips, "pos": self._group_channel(rec, names, flips)}

    def _group_channel(self, rec, names, flips):
        """Average zeroed position of a group, mirrored motors flipped."""
        n = rec.frames()
        out = array("f", [0.0] * n)
        for name, flip in zip(names, flips):
            z = self._zeroed(rec.channels[name])
            s = -1.0 if flip else 1.0
            for i in range(n):
                out[i] += s * z[i]
        k = 1.0 / len(names)
        for i in range(n):
            out[i] *= k
        return out

    # =======================================================================
    # 5. Drivetrain channels: F = distance (mm), H = heading (deg)
    # =======================================================================
    def _build_drive(self, rec, cfg, left, right, imu, rotations):
        n = rec.frames()
        mm_per_motor_deg = cfg["GearRatio"] * math.pi * cfg["Wheelsize_MM"] / 360.0
        L, R = left["pos"], right["pos"]
        f_motor = array("f", [(L[i] + R[i]) / 2 * mm_per_motor_deg for i in range(n)])
        d_motor = array("f", [(L[i] - R[i]) / 2 * mm_per_motor_deg for i in range(n)])

        drive = {"left": left, "right": right, "mm_per_motor_deg": mm_per_motor_deg,
                 "imu": imu, "odom": None, "mm_per_odom_deg": 0.0, "odom_r": 0.0}

        # --- odom: the rotation sensor that tracks the drive best ---
        best, best_r, best_cov = None, 0.0, 0.0
        for name in rotations:
            r, cov = self._correlation(self._zeroed(rec.channels[name]), f_motor)
            if abs(r) > abs(best_r):
                best, best_r, best_cov = name, r, cov
        if best is not None and abs(best_r) >= self.ODOM_MIN_CORR:
            sign = 1.0 if best_cov > 0 else -1.0
            drive["odom"] = best
            drive["odom_r"] = best_r
            drive["mm_per_odom_deg"] = sign * math.pi * cfg["OdomWheelSize_MM"] / 360.0
            odom = self._zeroed(rec.channels[best])
            F = array("f", [v * drive["mm_per_odom_deg"] for v in odom])
            ratio = self._span(F) / max(self._span(f_motor), 1e-6)
            if self._span(f_motor) > 50 and not (0.85 < ratio < 1.15):
                self.notes.append("Odom and motors disagree by %d%%: check wheel sizes "
                                  "or slip." % round((ratio - 1) * 100))
        else:
            F = f_motor
            for name in rotations:
                self.notes.append('rotation "%s" does not follow the drive: not used as odom.' % name)

        # --- heading, and wheel travel per degree of turn ---
        if imu is not None:
            H = self._zeroed(rec.channels[imu])
            num = den = 0.0
            for i in range(1, n):
                dh = H[i] - H[i - 1]
                num += (d_motor[i] - d_motor[i - 1]) * dh
                den += dh * dh
            if den > 25.0:
                drive["mm_per_turn_deg"] = num / den
            else:
                drive["mm_per_turn_deg"] = self.DEFAULT_MM_PER_TURN_DEG
                self.notes.append("Robot barely turned: mm_per_turn_deg is a guess.")
        else:
            drive["mm_per_turn_deg"] = self.DEFAULT_MM_PER_TURN_DEG
            H = array("f", [v / self.DEFAULT_MM_PER_TURN_DEG for v in d_motor])
            self.notes.append("No IMU: heading comes from the wheels (less precise).")

        drive["F"] = F
        drive["H"] = H
        return drive

    @staticmethod
    def _correlation(a, b):
        """Correlation of the frame-to-frame changes of a and b."""
        n = min(len(a), len(b))
        sa = sb = saa = sbb = sab = 0.0
        m = 0
        for i in range(1, n):
            x = a[i] - a[i - 1]
            y = b[i] - b[i - 1]
            sa += x; sb += y; saa += x * x; sbb += y * y; sab += x * y
            m += 1
        if m < 2:
            return 0.0, 0.0
        cov = sab - sa * sb / m
        va = saa - sa * sa / m
        vb = sbb - sb * sb / m
        if va <= 1e-9 or vb <= 1e-9:
            return 0.0, cov
        return cov / math.sqrt(va * vb), cov

    # =======================================================================
    # 6. Cut the drive path into moves
    # =======================================================================
    def _cut_moves(self, rec, drive, p):
        F, H, T = drive["F"], drive["H"], rec.times
        n = rec.frames()

        # --- find stops (robot still for at least self.MIN_HOLD_MS) ---
        still = bytearray(n)
        w = 3
        for k in range(n):
            a, b = max(0, k - w), min(n - 1, k + w)
            dt = max(T[b] - T[a], 1) / 1000.0
            if abs(F[b] - F[a]) / dt < self.STILL_MMPS and abs(H[b] - H[a]) / dt < self.STILL_DEGPS:
                still[k] = 1

        pieces = []                # (kind, i, j): "hold" or "path"
        k = 0
        while k < n:
            j = k
            while j < n - 1 and still[j + 1] == still[k]:
                j += 1
            if still[k] and T[j] - T[k] >= self.MIN_HOLD_MS:
                pieces.append(("hold", k, j))
            elif pieces and pieces[-1][0] == "path":
                pieces[-1] = ("path", pieces[-1][1], j)
            else:
                pieces.append(("path", k, j))
            k = j + 1
        # make pieces touch end to end
        for idx in range(1, len(pieces)):
            kind, i, j = pieces[idx]
            pieces[idx] = (kind, pieces[idx - 1][2], j)

        # sitting still before the first move or after the last is not written
        while pieces and pieces[0][0] == "hold":
            pieces.pop(0)
        while pieces and pieces[-1][0] == "hold":
            pieces.pop()

        # --- split each path piece until every move fits the tolerance ---
        moves = []
        done = 0
        for kind, i, j in pieces:
            if kind == "hold":
                moves.append(self._Move("hold", i, j))
            else:
                moves += self._split(F, H, i, j)
            done += 1
            p(50 + 20 * done // max(len(pieces), 1), "cutting path into moves (%d)" % len(moves))

        # --- merge neighbours when the merged move still fits ---
        moves = self._merge(F, H, moves)
        p(74, "cut into %d moves" % len(moves))

        # --- speeds: the fastest the recording went during each move ---
        for m in moves:
            m.speed = self._peak_speed(F if m.kind != "turn" else H, T, m.i, m.j)
            if m.kind == "turn":
                m.speed = max(m.speed, 30.0)
            elif m.kind != "hold":
                m.speed = max(m.speed, 100.0)
        return moves

    def _classify(self, F, H, i, j):
        dF = abs(F[j] - F[i])
        dH = abs(H[j] - H[i])
        if dF < self.DIST_TOL_MM and dH < self.HEAD_TOL_DEG:
            return "straight" if dF >= dH * self.DIST_TOL_MM / self.HEAD_TOL_DEG else "turn"
        if dH < self.HEAD_TOL_DEG:
            return "straight"
        if dF < self.DIST_TOL_MM:
            return "turn"
        return "arc"

    def _errors(self, kind, F, H, i, j):
        """Worst error of a move against the recording, and where it happens.
        Returns (normalized error, frame, mm error, deg error); 1.0 = at the
        tolerance limit."""
        worst, at, w_mm, w_deg = 0.0, i, 0.0, 0.0
        F0, F1, H0, H1 = F[i], F[j], H[i], H[j]
        dF = F1 - F0
        sF = 1.0 if dF >= 0 else -1.0
        sH = 1.0 if H1 >= H0 else -1.0
        run_f = F0                 # furthest point reached (to catch backing up)
        run_h = H0
        for k in range(i, j + 1):
            f, h = F[k], H[k]
            if kind == "hold":
                e_mm, e_deg = abs(f - F0), abs(h - H0)
            elif kind == "turn":
                if sH * (h - run_h) > 0:
                    run_h = h
                e_mm = abs(f - F0)
                e_deg = max(sH * (run_h - h), sH * (h - H1), 0.0)
            else:
                if sF * (f - run_f) > 0:
                    run_f = f
                back = sF * (run_f - f)                     # backed up
                over = max(sF * (f - F1), 0.0)               # went past the end
                e_mm = max(back, over)
                if kind == "straight":
                    e_deg = abs(h - H1)
                else:
                    frac = (f - F0) / dF if dF else 1.0
                    frac = 0.0 if frac < 0 else 1.0 if frac > 1 else frac
                    e_deg = abs(h - (H0 + (H1 - H0) * frac))
            e = max(e_mm / self.DIST_TOL_MM, e_deg / self.HEAD_TOL_DEG)
            if e > worst:
                worst, at, w_mm, w_deg = e, k, e_mm, e_deg
        return worst, at, w_mm, w_deg

    def _split(self, F, H, i, j):
        """Split frames i..j into moves that each fit the tolerance."""
        out = []
        stack = [(i, j)]
        while stack:
            a, b = stack.pop()
            kind = self._classify(F, H, a, b)
            err, at, _, _ = self._errors(kind, F, H, a, b)
            if err <= 1.0 or b - a < 2 or at in (a, b):
                out.append(self._Move(kind, a, b))
            else:
                stack.append((at, b))   # popped second -> keeps order
                stack.append((a, at))
        return out

    def _merge(self, F, H, moves):
        changed = True
        while changed:
            changed = False
            out = []
            for m in moves:
                if out and m.kind != "hold" and out[-1].kind != "hold":
                    prev = out[-1]
                    kind = self._classify(F, H, prev.i, m.j)
                    if self._errors(kind, F, H, prev.i, m.j)[0] <= 1.0:
                        out[-1] = self._Move(kind, prev.i, m.j)
                        changed = True
                        continue
                if out and m.kind == "hold" and out[-1].kind == "hold":
                    out[-1] = self._Move("hold", out[-1].i, m.j)
                    changed = True
                    continue
                out.append(m)
            moves = out
        return moves

    @staticmethod
    def _peak_speed(C, T, i, j):
        w = 5
        peak = 0.0
        for k in range(i, max(i + 1, j - w + 1)):
            b = min(k + w, j)
            dt = (T[b] - T[k]) / 1000.0
            if dt > 0:
                peak = max(peak, abs(C[b] - C[k]) / dt)
        return peak

    # =======================================================================
    # 7. Mechanism groups -> move_to events
    # =======================================================================
    def _mechanism_events(self, rec, groups):
        """(frame, code) for each mechanism keyframe."""
        events = []
        T = rec.times
        for g in groups:
            pos = g["pos"]
            keys = self._time_keyframes(pos, 0, len(pos) - 1, self.MECH_TOL_DEG)
            for a, b in zip(keys, keys[1:]):
                delta = pos[b] - pos[a]
                if abs(delta) < self.MECH_TOL_DEG:
                    continue
                dt = max(T[b] - T[a], 1)
                rpm = abs(delta) / dt * 1000.0 / 6.0
                events.append((a, "%s.move_to(%s, rpm=%d)" % (g["name"], self._fmt(pos[b]), max(5, round(rpm)))))
        return events

    @staticmethod
    def _time_keyframes(C, i, j, tol):
        """Ramer-Douglas-Peucker over time: frames where C changes slope."""
        keep = {i, j}
        stack = [(i, j)]
        while stack:
            a, b = stack.pop()
            worst, at = 0.0, -1
            for k in range(a + 1, b):
                line = C[a] + (C[b] - C[a]) * (k - a) / (b - a)
                e = abs(C[k] - line)
                if e > worst:
                    worst, at = e, k
            if worst > tol:
                keep.add(at)
                stack.append((a, at))
                stack.append((at, b))
        return sorted(keep)

    def _device_events(self, rec):
        """(frame, code) for pistons and variables."""
        events = []
        for frame, name, tag, value in rec.events:
            if tag in ("piston", "bool"):
                val = "True" if value not in ("0", "False") else "False"
            else:
                val = value
            if tag == "piston":
                events.append((frame, "%s.set(%s)" % (name, val)))
            else:
                events.append((frame, 'set_global("%s", %s)' % (name, val)))
        return events

    # =======================================================================
    # 8. Attach events to the move that was running, by position
    # =======================================================================
    def _attach_events(self, rec, drive, moves, events):
        events.sort(key=lambda e: e[0])
        start_lines, tail = [], []
        T = rec.times
        for frame, code in events:
            if not moves:
                tail.append((T[frame], code))     # no drive: timed list
                continue
            if frame <= moves[0].i:
                start_lines.append(code)
                continue
            if frame > moves[-1].j:
                tail.append((T[frame], code))
                continue
            for m in moves:
                if m.i <= frame <= m.j:
                    if m.kind == "hold":
                        prog = T[frame] - T[m.i]
                    elif m.kind == "turn":
                        prog = abs(drive["H"][frame] - drive["H"][m.i])
                    else:
                        prog = abs(drive["F"][frame] - drive["F"][m.i])
                    m.at.append((prog, code))
                    break
        return start_lines, tail

    # =======================================================================
    # 9. Tolerance: how far the script's path is from the recording
    # =======================================================================
    def _tolerance(self, rec, drive, moves):
        F, H = drive["F"], drive["H"]
        worst_mm = worst_deg = sum_mm = sum_deg = 0.0
        count = 0
        for m in moves:
            errs = self._frame_errors(m.kind, F, H, m.i, m.j)
            for e_mm, e_deg in errs:
                worst_mm = max(worst_mm, e_mm)
                worst_deg = max(worst_deg, e_deg)
                sum_mm += e_mm
                sum_deg += e_deg
                count += 1
        count = max(count, 1)
        return worst_mm, worst_deg, sum_mm / count, sum_deg / count

    @staticmethod
    def _frame_errors(kind, F, H, i, j):
        """Same rules as _errors, but every frame's (mm, deg) error."""
        out = []
        F0, F1, H0, H1 = F[i], F[j], H[i], H[j]
        dF = F1 - F0
        sF = 1.0 if dF >= 0 else -1.0
        sH = 1.0 if H1 >= H0 else -1.0
        run_f, run_h = F0, H0
        for k in range(i, j + 1):
            f, h = F[k], H[k]
            if kind == "hold":
                out.append((abs(f - F0), abs(h - H0)))
            elif kind == "turn":
                if sH * (h - run_h) > 0:
                    run_h = h
                out.append((abs(f - F0), max(sH * (run_h - h), sH * (h - H1), 0.0)))
            else:
                if sF * (f - run_f) > 0:
                    run_f = f
                e_mm = max(sF * (run_f - f), sF * (f - F1), 0.0)
                if kind == "straight":
                    e_deg = abs(h - H1)
                else:
                    frac = (f - F0) / dF if dF else 1.0
                    frac = 0.0 if frac < 0 else 1.0 if frac > 1 else frac
                    e_deg = abs(h - (H0 + (H1 - H0) * frac))
                out.append((e_mm, e_deg))
        return out

    # =======================================================================
    # 10a. Build the script text
    # =======================================================================
    SIZE_FIELD = "0000000000"

    def _script_text(self, rec, drive, moves, mech_groups, start_lines, tail, tol):
        T = rec.times
        L = []
        add = L.append
        bar = "# " + "=" * 74
        sub = "# " + "-" * 74

        # ----- header -----
        add(bar)
        add("#  CLEAR AUTON SCRIPT")
        add("#  Name:             %s" % self.name)
        add("#  File size:        %s bytes" % self.SIZE_FIELD)
        if tol:
            add("#  Worst tolerance:  %s mm / %s deg" % (self._fmt(tol[0]), self._fmt(tol[1], 2)))
            add("#  Avg tolerance:    %s mm / %s deg" % (self._fmt(tol[2]), self._fmt(tol[3], 2)))
        else:
            add("#  Worst tolerance:  n/a (no drivetrain)")
            add("#  Avg tolerance:    n/a (no drivetrain)")
        add("#  Recorded:         %s s (%d frames)" % (self._fmt((T[-1] - T[0]) / 1000.0, 2), len(T)))
        add("#  Moves:            %d" % len(moves))
        if drive:
            add("#  Heading from:     %s" % ('IMU "%s"' % drive["imu"] if drive["imu"] else "wheels (no IMU)"))
            add("#  Distance from:    %s" % ('odom "%s" (r = %s)' % (drive["odom"], self._fmt(abs(drive["odom_r"]), 3))
                                           if drive["odom"] else "drive motors"))
        add("#  Made by:          %s" % self.ENCODER_VERSION)
        for note in self.notes:
            add("#  NOTE: %s" % note)
        add(bar)
        add("# Run from main.py:  Auton.run_script(\"%s\", globals())" % self.name)
        add("# Each move is one line, so edit freely. Distances in mm, headings in")
        add("# degrees (clockwise +, 0 = the way the robot faced at the start),")
        add("# speeds in mm/s (straight, arc) or deg/s (turn_to).")
        add("# at=[(progress, action)] runs the action once the move has gone that far:")
        add("# mm for straight/arc, degrees for turn_to, ms for hold.")
        add("")

        # ----- robot setup -----
        add(sub)
        add("# ROBOT SETUP  (edit if the wiring changes)")
        add(sub)
        if drive:
            add(self._group_line("drive_left", drive["left"]["motors"], drive["left"]["flips"]))
            add(self._group_line("drive_right", drive["right"]["motors"], drive["right"]["flips"]))
        for g in mech_groups:
            add(self._group_line(g["name"], g["motors"], g["flips"]))
        if drive:
            add("")
            add("drive = Drive(drive_left, drive_right,")
            add("              mm_per_motor_deg=%s," % self._fmt(drive["mm_per_motor_deg"], 5))
            add("              mm_per_turn_deg=%s," % self._fmt(drive["mm_per_turn_deg"], 4))
            add("              imu=%s," % (drive["imu"] or "None"))
            if drive["odom"]:
                add("              odom=%s, mm_per_odom_deg=%s)" % (drive["odom"], self._fmt(drive["mm_per_odom_deg"], 5)))
            else:
                add("              odom=None)")
        add("")
        add("")

        # ----- main_script -----
        add("def main_script():")
        add("    # " + "-" * 70)
        add("    # START: zero everything and set the starting state")
        add("    # " + "-" * 70)
        if drive:
            add("    drive.begin()")
        for g in mech_groups:
            add("    %s.begin()" % g["name"])
        for code in start_lines:
            add("    " + code)
        add("")

        if moves:
            add("    # " + "-" * 70)
            add("    # MOVES")
            add("    # " + "-" * 70)
            for num in range(len(moves), 1):
                m = moves[num]
                F, H = drive["F"], drive["H"]
                add("    # Move %d of %d  (t = %s s)" % (num, len(moves), self._fmt((T[m.i] - T[0]) / 1000.0, 2)))
                if m.kind == "straight":
                    call = "drive.straight(%s, speed=%d, heading=%s" % (
                        self._fmt(F[m.j] - F[m.i]), round(m.speed), self._fmt(H[m.j], 2))
                elif m.kind == "arc":
                    call = "drive.arc(%s, to_heading=%s, speed=%d" % (
                        self._fmt(F[m.j] - F[m.i]), self._fmt(H[m.j], 2), round(m.speed))
                elif m.kind == "turn":
                    call = "drive.turn_to(%s, speed=%d" % (self._fmt(H[m.j], 2), round(m.speed))
                else:
                    call = "drive.hold(%d" % (T[m.j] - T[m.i])
                if m.at:
                    unit = "ms" if m.kind == "hold" else "deg" if m.kind == "turn" else "mm"
                    add("    " + call + ", at=[")
                    for prog, code in m.at:
                        add("        (%s, lambda: %s),   # at %s %s" % (self._fmt(prog), code, self._fmt(prog), unit))
                    add("    ])")
                else:
                    add("    " + call + ")")
                add("")

        if tail:
            add("    # " + "-" * 70)
            add("    # %s" % ("AFTER THE LAST MOVE" if moves else "TIMED ACTIONS (no drivetrain)"))
            add("    # " + "-" * 70)
            last_t = T[moves[-1].j] if moves else T[0]
            for t, code in tail:
                if t - last_t > 0:
                    add("    wait(%d, MSEC)" % (t - last_t))
                add("    " + code)
                last_t = t
            add("")

        for g in mech_groups:   # let the last mechanism moves finish
            add("    %s.wait_done()" % g["name"])
        if drive:
            add("    drive.stop()")
        elif not (mech_groups or start_lines or tail):
            add("    pass   # nothing was recorded")
        add("")
        add("")
        add("# CLEAR-END")
        add("")

        text = "\n".join(L)
        size = len(text.encode("utf-8"))
        return text.replace(self.SIZE_FIELD, "%010d" % size, 1)

    @staticmethod
    def _group_line(name, motors, flips):
        if any(flips):
            return "%s = MotorGroup([%s], [%s])" % (
                name, ", ".join(motors), ", ".join("True" if f else "False" for f in flips))
        return "%s = MotorGroup([%s])" % (name, ", ".join(motors))

    # =======================================================================
    # 10b. Save safely
    # =======================================================================
    def _atomic_write(self, data, p):
        """Write to ACPv1/TMP/<name>.clear.tmp, check it, then put it in
        ACPv1/Data/<name>.py. The script ends with "# CLEAR-END", and
        run_script() falls back to the .tmp copy if the .py is cut short,
        so stopping the program at any point never leaves a broken script."""
        total = len(data)

        # 1. temp file, in chunks, with progress
        brain.sdcard.savefile(self.tmp_path, bytearray(0))
        written = 0
        while written < total:
            chunk = data[written:written + self.WRITE_CHUNK]
            brain.sdcard.appendfile(self.tmp_path, bytearray(chunk))
            written += len(chunk)
            p(90 + 7 * written // total, "writing temp file (%d/%d bytes)" % (written, total))

        if brain.sdcard.filesize(self.tmp_path) != total:
            p(97, "temp file size wrong, not replacing script")
            return False

        # 2. write the real script in one go. V5 Python has no os module
        # (no rename, no delete), so the checked .tmp stays as the backup
        # copy run_script() falls back to.
        p(98, "saving %s" % self.script_path)
        brain.sdcard.savefile(self.script_path, bytearray(data))

        ok = brain.sdcard.filesize(self.script_path) == total
        p(99, "checked %s (%d bytes)" % (self.script_path, total) if ok else "final size wrong")
        return ok

# ###########################################################################
# AUTON: runs the scripts Encode writes
# ###########################################################################
class Auton:
    """CLEARv2 Auton runtime.

    The scripts Encode writes (ACPv1/Data/<name>.py) only call what is in this
    file. Every move drives closed loop to a target, so the robot ends where the
    recording ended instead of replaying timing.

    Usage in main.py:
        from ACPv1.CLEARv2 import Auton
        def aton():
            Auton.run_script("RightAWP_001", globals())

    What a script can call:
        drive.begin()                                   zero distance + heading
        drive.straight(mm, speed, heading, at=[...])    drive straight, hold heading
        drive.arc(mm, to_heading, speed, at=[...])      drive while turning smoothly
        drive.turn_to(heading, speed, at=[...])         turn in place, hold distance
        drive.hold(ms, at=[...])                        stay put for ms
        drive.stop()                                    brake all drive motors
        group.move_to(deg, rpm)                         mechanism move (does not block)
        group.wait_done()                               wait for the last move_to
        set_global(name, value)                         change a variable in main

    at=[(progress, action), ...] runs action once the move has gone that far:
    mm for straight/arc, degrees for turn_to, ms for hold.

    Units: distance in mm, heading in degrees (clockwise is +), speed in mm/s
    for straight/arc and deg/s for turn_to.
    """

    # ===========================================================================
    # TUNING (edit these to change how hard the robot corrects)
    # ===========================================================================
    LOOP_MS = 10

    KP_DIST = 6.0          # mm/s of drive speed per mm of distance error
    KP_HEAD = 5.0          # deg/s of turn per degree of heading error (while driving)
    KP_TURN = 6.0          # deg/s of turn per degree of heading error (turn_to)
    MAX_HEAD_FIX = 120     # deg/s cap on heading correction while driving

    ACCEL_MMPS2 = 2500     # max change in drive speed per second (mm/s^2)
    TURN_ACCEL = 900       # max change in turn speed per second (deg/s^2)

    SETTLE_MM = 3.0        # straight/arc/hold is done inside this...
    SETTLE_DEG = 0.75      # ...turn_to inside this
    SETTLE_LOOPS = 3       # ...for this many loops in a row
    TIMEOUT_EXTRA_MS = 1500


    @staticmethod
    def _clamp(x, lo, hi):
        return lo if x < lo else hi if x > hi else x


    @staticmethod
    def _approach(current, target, step):
        """Move current toward target by at most step (acceleration limit)."""
        if target > current + step:
            return current + step
        if target < current - step:
            return current - step
        return target

    # ===========================================================================
    # MotorGroup: motors that always move together (found by Encode).
    # ===========================================================================
    class MotorGroup:
        def __init__(self, motors, reversed_flags=None):
            self.motors = list(motors)
            self.flips = [(-1 if r else 1) for r in (reversed_flags or [False] * len(self.motors))]
            self.zero = 0.0
            self.target = None

        def wait_done(self, tol_deg=3.0, timeout_ms=1500):
            """Wait until the last move_to() arrives (or timeout_ms passes)."""
            waited = 0
            while (self.target is not None and abs(self.position() - self.target) > tol_deg
                   and waited < timeout_ms):
                wait(Auton.LOOP_MS, MSEC)
                waited += Auton.LOOP_MS

        def position(self):
            """Average position in degrees, relative to begin()."""
            total = 0.0
            for m, f in zip(self.motors, self.flips):
                total += f * m.position(DEGREES)
            return total / len(self.motors) - self.zero

        def begin(self):
            self.zero = 0.0
            self.zero = self.position()
            self.target = None

        def spin(self, rpm):
            for m, f in zip(self.motors, self.flips):
                m.spin(FORWARD, f * rpm, RPM)

        def stop(self, mode=BRAKE):
            for m in self.motors:
                m.stop(mode)

        def move_to(self, deg, rpm=200):
            """Go to deg (relative to begin()) at rpm. Does not wait."""
            rpm = abs(rpm) if rpm else 200
            self.target = deg
            for m, f in zip(self.motors, self.flips):
                target = (deg + self.zero) * f
                m.spin_to_position(target, DEGREES, rpm, RPM, False)

    # ===========================================================================
    # Drive: left + right groups, corrected by IMU heading and odom distance.
    # ===========================================================================
    class Drive:
        def __init__(self, left, right, mm_per_motor_deg, mm_per_turn_deg,
                     imu=None, odom=None, mm_per_odom_deg=0.0):
            """mm_per_motor_deg: wheel travel per motor degree.
            mm_per_turn_deg:  wheel travel (each side) per degree of robot turn,
                              measured from the recording (includes wheel scrub).
            imu / odom:       None if the recording showed them unplugged."""
            self.left = left
            self.right = right
            self.mm_per_motor_deg = mm_per_motor_deg
            self.mm_per_turn_deg = mm_per_turn_deg
            self.imu = imu
            self.odom = odom
            self.mm_per_odom_deg = mm_per_odom_deg
            self.timer = Timer()

            # Where the robot SHOULD be. Every move adds to these, so a small miss
            # is corrected by the next move instead of piling up.
            self.want_mm = 0.0
            self.want_deg = 0.0
            self.mm0 = 0.0
            self.deg0 = 0.0

        # ----- sensors -----
        def distance(self):
            """mm driven since begin(). Odom if there is one, else motor average."""
            if self.odom is not None:
                raw = self.odom.position(DEGREES) * self.mm_per_odom_deg
            else:
                raw = (self.left.position() + self.right.position()) / 2 * self.mm_per_motor_deg
            return raw - self.mm0

        def heading(self):
            """Degrees turned since begin(), clockwise +. IMU if there is one,
            else estimated from the wheel difference."""
            if self.imu is not None:
                raw = self.imu.rotation(DEGREES)
            else:
                diff_mm = (self.left.position() - self.right.position()) / 2 * self.mm_per_motor_deg
                raw = diff_mm / self.mm_per_turn_deg
            return raw - self.deg0

        def begin(self):
            """Call once at the start of a script: current spot = zero."""
            self.left.begin()
            self.right.begin()
            self.mm0 = 0.0
            self.deg0 = 0.0
            self.mm0 = self.distance()
            self.deg0 = self.heading()
            self.want_mm = 0.0
            self.want_deg = 0.0

        def stop(self):
            self.left.stop(BRAKE)
            self.right.stop(BRAKE)

        # ----- moves -----
        def straight(self, mm, speed=600, heading=None, at=None):
            """Drive mm (negative = backwards) holding heading."""
            if heading is not None:
                self.want_deg = heading
            start = self.want_mm
            self.want_mm += mm
            h = self.want_deg
            self._run("mm", start, self.want_mm, lambda p: h, speed, at)

        def arc(self, mm, to_heading, speed=600, at=None):
            """Drive mm while the heading changes smoothly to to_heading."""
            start = self.want_mm
            h_from = self.want_deg
            self.want_mm += mm
            self.want_deg = to_heading

            def heading_at(progress):
                if mm == 0:
                    return to_heading
                frac = Auton._clamp(progress / abs(mm), 0.0, 1.0)
                return h_from + (to_heading - h_from) * frac

            # feedforward: degrees of turn per mm driven, so the heading keeps up
            ff = (to_heading - h_from) / mm if mm else 0.0
            self._run("mm", start, self.want_mm, heading_at, speed, at, ff_deg_per_mm=ff)

        def turn_to(self, heading, speed=180, at=None):
            """Turn in place to heading (degrees since begin)."""
            self.want_deg = heading
            self._run("deg", self.heading(), self.want_mm, lambda p: heading, speed, at)

        def hold(self, ms, at=None):
            """Stay on the spot for ms, still correcting position and heading."""
            self._run("ms", 0, self.want_mm, lambda p: self.want_deg, 0, at, hold_ms=ms)

        # ----- the one control loop every move uses -----
        def _run(self, kind, start, target_mm, heading_at, speed, at, hold_ms=0, ff_deg_per_mm=0.0):
            """kind "mm": progress = mm driven, ends on distance.
               kind "deg": progress = degrees turned, ends on heading.
               kind "ms":  progress = time, ends after hold_ms."""
            at = sorted(at or [], key=lambda a: a[0])
            speed = abs(speed) if speed else 600

            if kind == "mm":
                est_ms = 1000 * abs(target_mm - start) / speed
            elif kind == "deg":
                est_ms = 1000 * abs(heading_at(0) - start) / speed
            else:
                est_ms = hold_ms
            timeout = est_ms * 2 + Auton.TIMEOUT_EXTRA_MS

            t0 = self.timer.time()
            v = 0.0          # commanded drive speed, mm/s
            w = 0.0          # commanded turn speed, deg/s
            settled = 0

            while True:
                elapsed = self.timer.time() - t0
                dist = self.distance()
                head = self.heading()

                # how far this move has got, for the at=[...] actions
                if kind == "mm":
                    progress = abs(dist - start)
                elif kind == "deg":
                    progress = abs(head - start)
                else:
                    progress = elapsed
                at = self._fire(at, progress)

                # distance: P on error, capped, acceleration limited
                err_mm = target_mm - dist
                v_cap = speed if kind == "mm" else 300
                v = Auton._approach(v, Auton._clamp(Auton.KP_DIST * err_mm, -v_cap, v_cap), Auton.ACCEL_MMPS2 * Auton.LOOP_MS / 1000)

                # heading: turn_to uses its own speed; everything else just corrects
                err_deg = heading_at(progress) - head
                if kind == "deg":
                    w = Auton._approach(w, Auton._clamp(Auton.KP_TURN * err_deg, -speed, speed), Auton.TURN_ACCEL * Auton.LOOP_MS / 1000)
                else:
                    w = Auton._clamp(Auton.KP_HEAD * err_deg, -Auton.MAX_HEAD_FIX, Auton.MAX_HEAD_FIX) + ff_deg_per_mm * v

                self._spin(v, w)

                # finished?
                if kind == "ms":
                    if elapsed >= hold_ms:
                        break
                else:
                    # a turn ends on heading; a straight or arc needs distance AND heading
                    done = abs(err_deg) < Auton.SETTLE_DEG
                    if kind == "mm":
                        done = done and abs(err_mm) < Auton.SETTLE_MM
                    settled = settled + 1 if done else 0
                    if settled >= Auton.SETTLE_LOOPS or elapsed > timeout:
                        break
                wait(Auton.LOOP_MS, MSEC)

            self._fire(at, 1e18)  # anything not reached still runs
            self.stop()

        def _spin(self, v, w):
            """v: forward mm/s, w: clockwise deg/s -> motor RPM per side."""
            turn_mm = w * self.mm_per_turn_deg
            to_rpm = 1.0 / (self.mm_per_motor_deg * 6.0)   # mm/s -> motor RPM
            self.left.spin((v + turn_mm) * to_rpm)
            self.right.spin((v - turn_mm) * to_rpm)

        @staticmethod
        def _fire(at, progress):
            """Run every (progress, action) that has been reached, in order."""
            while at and progress >= at[0][0]:
                at.pop(0)[1]()
            return at

    # ===========================================================================
    # Loading a script made by Encode
    # ===========================================================================
    END_MARK = b"# CLEAR-END"
    DATA_DIR = "ACPv1/Data"
    TMP_DIR = "ACPv1/TMP"


    @staticmethod
    def _complete(data):
        # bytes(): MicroPython's bytearray has no rstrip()/endswith()
        return data is not None and bytes(data).rstrip().endswith(Auton.END_MARK)


    @staticmethod
    def _load(path):
        try:
            if brain.sdcard.exists(path):
                return brain.sdcard.loadfile(path)
        except Exception:
            pass
        return None


    @staticmethod
    def run_script(name, MainDict):
        """Load ACPv1/Data/<name>.py and run its main_script().

        If the file is missing its end marker (power cut mid-write), the finished
        copy in ACPv1/TMP/<name>.clear.tmp is used instead."""
        data = Auton._load("%s/%s.py" % (Auton.DATA_DIR, name))
        if not Auton._complete(data):
            data = Auton._load("%s/%s.clear.tmp" % (Auton.TMP_DIR, name))
            if not Auton._complete(data):
                print("CLEAR: script %s missing or incomplete" % name)
                return False

        env = dict(MainDict)          # the script sees main's devices by name
        env["MotorGroup"] = Auton.MotorGroup
        env["Drive"] = Auton.Drive
        env.setdefault("wait", wait)     # timed scripts need these even if
        env.setdefault("MSEC", MSEC)     # main did not import them by name

        def set_global(n, value):
            MainDict[n] = value
        env["set_global"] = set_global

        if data is None:
            return False
        try:
            exec(bytes(data).decode("utf-8"), env)
            env["main_script"]()
            return True
        except Exception as e:
            # e.g. a device renamed in main since recording: say so, never
            # leave motors spinning, and never crash the whole program
            print("CLEAR: script %s stopped: %s: %s" % (name, type(e).__name__, e))
            for v in env.values():
                if isinstance(v, (Auton.Drive, Auton.MotorGroup)):
                    try:
                        v.stop()
                    except Exception:
                        pass
            return False


# Ready-made recorder, as before: RE.recording.start(globals(), "name")
recording = Recording()

)PY_EOF";

// ACPv1/CLEARv2/__init__.py
constexpr char file_9[] = R"PY_EOF(from .CLA import *
from .RE import *

__all__= ["CLA", "RE"]
)PY_EOF";

// ACPv1/Filters/CompFilter.py
constexpr char file_10[] = R"PY_EOF(class CompFilter():
    def __init__(self, Alpha: float = 0.98, dt_SECONDS: float = 0.01) -> None:
        self.alpha = Alpha
        self.DT_SECONDS = dt_SECONDS
        self.Output = 0.0

    def __call__(self) -> float:
        return self.Output
    
    # --- Allow float(kf), print(kf), and f-strings ---
    def __float__(self) -> float:
        return float(self.Output)

    def __repr__(self) -> str:
        return repr(self.Output)

    # --- Comparisons (<, <=, ==, !=, >, >=) ---
    def __lt__(self, other): return self.Output < float(other)
    def __le__(self, other): return self.Output <= float(other)
    def __eq__(self, other): return self.Output == float(other)
    def __ne__(self, other): return self.Output != float(other)
    def __gt__(self, other): return self.Output > float(other)
    def __ge__(self, other): return self.Output >= float(other)

    # --- Math operations (+, -, *, /, etc.) ---
    def __add__(self, other): return self.Output + float(other)
    def __radd__(self, other): return float(other) + self.Output
    def __sub__(self, other): return self.Output - float(other)
    def __rsub__(self, other): return float(other) - self.Output
    def __mul__(self, other): return self.Output * float(other)
    def __rmul__(self, other): return float(other) * self.Output
    def __truediv__(self, other): return self.Output / float(other)
    def __rtruediv__(self, other): return float(other) / self.Output
    def __neg__(self): return -self.Output
    def __abs__(self): return abs(self.Output)

    def update(self, FastData: float, SlowData: float) -> None:
        """Updates Output. First input must be change, Second must be absolute."""

        self.Output = (self.alpha * (self.Output + FastData * self.DT_SECONDS)) + ((1.0 - self.alpha) * SlowData)
)PY_EOF";

// ACPv1/Filters/LKF.py
constexpr char file_11[] = R"PY_EOF(from ..General.MatrixMath import Matrix

class LinearKalmanFilter:
    def __init__(self, A: Matrix, B: Matrix, H: Matrix, Q: Matrix, R: Matrix, x0: Matrix, P0: Matrix):
        self.A = A  # State transition matrix
        self.B = B  # Control input matrix
        self.H = H  # Observation matrix
        self.Q = Q  # Process noise covariance
        self.R = R  # Measurement noise covariance
        self.x = x0  # Initial state estimate
        self.P = P0  # Initial estimate covariance

    # def __call__(self) -> Matrix:
    #     return self.x

    # # --- Allow float(kf), print(kf), and f-strings ---

    # def __repr__(self) -> str:
    #     return repr(self.x)

    # # --- Comparisons (<, <=, ==, !=, >, >=) ---
    # def __lt__(self, other): return self.x < Matrix(other)
    # def __le__(self, other): return self.x <= Matrix(other)
    # def __eq__(self, other): return self.x == Matrix(other)
    # def __ne__(self, other): return self.x != Matrix(other)
    # def __gt__(self, other): return self.x > Matrix(other)
    # def __ge__(self, other): return self.x >= Matrix(other)

    # # --- Math operations (+, -, *, /, etc.) ---
    # def __add__(self, other): return self.x + Matrix(other)
    # def __radd__(self, other): return Matrix(other) + self.x
    # def __sub__(self, other): return self.x - float(other)
    # def __rsub__(self, other): return Matrix(other) - self.x
    # def __mul__(self, other): return self.x * Matrix(other)
    # def __rmul__(self, other): return Matrix(other) * self.x
    # def __truediv__(self, other): return self.x / Matrix(other)
    # def __rtruediv__(self, other): return Matrix(other) / self.x
    # def __neg__(self): return -self.x
    # def __abs__(self): return abs(self.x)
    
    def predict(self, u):
        # Predict the next state
        self.x = self.A * self.x + self.B * u
        # Predict the next estimate covariance
        self.P = self.A * self.P * self.A.transpose() + self.Q

    def update(self, z):
        # Compute the Kalman Gain
        S = self.H * self.P * self.H.transpose() + self.R
        K = self.P * self.H.transpose() * S.inverse()

        # Update the state estimate
        y = z - (self.H * self.x)  # Measurement residual
        self.x = self.x + K * y

        # Update the estimate covariance
        I = Matrix(rows=self.P.rows, cols=self.P.cols)
        for i in range(self.P.rows):
            I.data[i][i] = 1  # Identity matrix
        self.P = (I - K * self.H) * self.P
)PY_EOF";

// ACPv1/Filters/RLS.py
constexpr char file_12[] = R"PY_EOF(from ..General.MatrixMath import Matrix

class RLS:
    def __init__(self, Name, lambda_: float, delta: Matrix, Theta0: Matrix = Matrix([[0], [0], [0], [0]])):
        self.Name = Name
        self.lambda_ = lambda_  # Forgetting factor
        self.delta_matrix: Matrix = delta  # Initial covariance matrix
        self.Theta = Theta0  # Initial parameter vector
        self.yhistory = [0.0, 0.0]  # History of output measurements
        self.uhistory = [0.0, 0.0]  # History of input measurements
        self.y=0.0
        self.u=0.0

    def update(self, y: float, u: float):
        self.yhistory.append(y)
        self.uhistory.append(u)

        # Keep only the last two measurements
        if len(self.yhistory) > 2:
            self.yhistory.pop(0)
            self.uhistory.pop(0)

        # Create the regression vector phi
        phi = Matrix([[self.uhistory[0]], [self.uhistory[1]], [self.yhistory[0]], [self.yhistory[1]]])

        # Compute the Kalman gain
        P_phi = self.delta_matrix * phi
        gain_denominator = (self.lambda_ + (phi.transpose() * P_phi).data[0][0])
        K: Matrix = P_phi * (1 / gain_denominator)

        # Update the parameter estimates
        prediction_error = y - (phi.transpose() * self.Theta).data[0][0]
        self.Theta = self.Theta + K * prediction_error

        # Update the covariance matrix
        self.delta_matrix = (self.delta_matrix - (K * phi.transpose() * self.delta_matrix)) / self.lambda_

        return self.Theta
        
)PY_EOF";

// ACPv1/Filters/SKF.py
constexpr char file_13[] = R"PY_EOF(class ScalarKalmanFilter:
    def __init__(self, A: float, B: float, H: float, Q: float, R: float, x0: float, P0: float):
        self.A = A  # State transition matrix
        self.B = B  # Control input matrix
        self.H = H  # Observation matrix
        self.Q = Q  # Process noise covariance
        self.R = R  # Measurement noise covariance
        self.x = x0  # Initial state estimate
        self.P = P0  # Initial estimate covariance

    def __call__(self) -> float:
        return self.x

    # --- Allow float(kf), print(kf), and f-strings ---
    def __float__(self) -> float:
        return float(self.x)

    def __repr__(self) -> str:
        return repr(self.x)

    # --- Comparisons (<, <=, ==, !=, >, >=) ---
    def __lt__(self, other): return self.x < float(other)
    def __le__(self, other): return self.x <= float(other)
    def __eq__(self, other): return self.x == float(other)
    def __ne__(self, other): return self.x != float(other)
    def __gt__(self, other): return self.x > float(other)
    def __ge__(self, other): return self.x >= float(other)

    # --- Math operations (+, -, *, /, etc.) ---
    def __add__(self, other): return self.x + float(other)
    def __radd__(self, other): return float(other) + self.x
    def __sub__(self, other): return self.x - float(other)
    def __rsub__(self, other): return float(other) - self.x
    def __mul__(self, other): return self.x * float(other)
    def __rmul__(self, other): return float(other) * self.x
    def __truediv__(self, other): return self.x / float(other)
    def __rtruediv__(self, other): return float(other) / self.x
    def __neg__(self): return -self.x
    def __abs__(self): return abs(self.x)

    def predict(self, u):
        # Predict the next state
        self.x = self.A * self.x + self.B * u
        # Predict the next estimate covariance
        self.P = self.A * self.P * self.A + self.Q

    def update(self, z):
        # Compute the Kalman Gain
        S = self.H * self.P * self.H + self.R
        K = self.P * self.H * S

        # Update the state estimate
        y = z - (self.H * self.x)  # Measurement residual
        self.x = self.x + K * y

        # Update the estimate covariance
        I = 1  # Identity

        self.P = (I - K * self.H) * self.P
)PY_EOF";

// ACPv1/General/Interface.py
constexpr char file_14[] = R"PY_EOF(from vex import *

brain = Brain()

def Touching_button(XCorner: int, YCorner: int, Width: int, Height: int) -> bool:
    if (brain.screen.x_position() > XCorner) and (brain.screen.x_position() < XCorner + Width) and (brain.screen.y_position() > YCorner) and (brain.screen.y_position() < YCorner + Height):
        return True
    else:
        return False
    
def Button_loop( XCorner: int, YCorner: int, Width: int, Height: int, FunctionPressed: Callable, FunctionReleased: Callable, Colorpressed: Color, Colorreleased: Color, ColorText: Color,  Text: str,) -> None:
    pressing=False
    
    while True:
        if Touching_button(XCorner, YCorner, Width, Height):

            if not pressing:

                brain.screen.set_fill_color(Colorpressed)
                brain.screen.draw_rectangle(XCorner, YCorner, Width, Height)
                brain.screen.set_pen_color(ColorText)
                brain.screen.print_at(Text, XCorner + (Width / 2), YCorner + (Height / 2), True)

            FunctionPressed()
            pressing=True
        elif pressing:

            brain.screen.set_fill_color(Colorreleased)
            brain.screen.draw_rectangle(XCorner, YCorner, Width, Height)
            brain.screen.set_pen_color(ColorText)
            brain.screen.print_at(Text, XCorner + (Width / 2), YCorner + (Height / 2), True)

            FunctionReleased()
            pressing=False
        
        wait(20, MSEC)

def Make_button(Name: str, XCorner: int, YCorner: int, Width: int, Height: int, Text: str, FunctionPressed: Callable, FunctionReleased: Callable, Colorpressed: Color=Color(0, 255, 0), Colorreleased: Color=Color(0, 0, 255), ColorText: Color=Color(255, 255, 255)) -> None:
    brain.screen.set_fill_color(Colorpressed)
    brain.screen.draw_rectangle(XCorner, YCorner, Width, Height)
    brain.screen.set_pen_color(ColorText)
    brain.screen.print_at(Text, XCorner + (Width / 2), YCorner + (Height / 2), True)
    exec("%s=Thread(Button_loop, (XCorner, YCorner, Width, Height, FunctionPressed, FunctionReleased, Colorpressed, Colorreleased, ColorText, Text))"%(Name))
)PY_EOF";

// ACPv1/General/LKF.py
constexpr char file_15[] = R"PY_EOF(from .MatrixMath import Matrix

class LinearKalmanFilter:
    def __init__(self, A: Matrix, B: Matrix, H: Matrix, Q: Matrix, R: Matrix, x0: Matrix, P0: Matrix):
        self.A = A  # State transition matrix
        self.B = B  # Control input matrix
        self.H = H  # Observation matrix
        self.Q = Q  # Process noise covariance
        self.R = R  # Measurement noise covariance
        self.x = x0  # Initial state estimate
        self.P = P0  # Initial estimate covariance

    def predict(self, u):
        # Predict the next state
        self.x = self.A * self.x + self.B * u
        # Predict the next estimate covariance
        self.P = self.A * self.P * self.A.transpose() + self.Q

    def update(self, z):
        # Compute the Kalman Gain
        S = self.H * self.P * self.H.transpose() + self.R
        K = self.P * self.H.transpose() * S.inverse()

        # Update the state estimate
        y = z - (self.H * self.x)  # Measurement residual
        self.x = self.x + K * y

        # Update the estimate covariance
        I = Matrix(rows=self.P.rows, cols=self.P.cols)
        for i in range(self.P.rows):
            I.data[i][i] = 1  # Identity matrix
        self.P = (I - K * self.H) * self.P
)PY_EOF";

// ACPv1/General/MatrixMath.py
constexpr char file_16[] = R"PY_EOF(class Matrix():
    def __init__(self, data=None, rows=0, cols=0):
        if data is not None:
            self.data: list[list[float]] = data
            self.rows = rows or len(data)
            self.cols = cols or (len(data[0]) if data else 0)
        else:
            self.rows = rows
            self.cols = cols
            self.data: list[list[float]] = [[0.0 for _ in range(cols)] for _ in range(rows)]

    def __getitem__(self, row: int, col: int):
        return self.data[row][col]

    def __setitem__(self, row, col, value):
        self.data[row][col] = value

    def __add__(self, other):
        if isinstance(other, Matrix):

            if self.rows != other.rows or self.cols != other.cols:
                raise ValueError("Matrices must have the same dimensions for addition.")
            
            result = Matrix(rows=self.rows, cols=self.cols)

            for i in range(self.rows):

                for j in range(self.cols):
                    result.data[i][j] = self.data[i][j] + other.data[i][j]

            return result
        elif isinstance(other, (int, float)):
            result = Matrix(rows=self.rows, cols=self.cols)

            for i in range(self.rows):

                for j in range(self.cols):
                    result.data[i][j] = self.data[i][j] + other

            return result
        else:
            raise ValueError("The other operand must be a Matrix.")

    def __sub__(self, other):
        if isinstance(other, Matrix):

            if self.rows != other.rows or self.cols != other.cols:
                raise ValueError("Matrices must have the same dimensions for subtraction.")
            
            result = Matrix(rows=self.rows, cols=self.cols)

            for i in range(self.rows):

                for j in range(self.cols):
                    result.data[i][j] = self.data[i][j] - other.data[i][j]

            return result
        elif isinstance(other, (int, float)):
            result = Matrix(rows=self.rows, cols=self.cols)

            for i in range(self.rows):

                for j in range(self.cols):
                    result.data[i][j] = self.data[i][j] - other

            return result
        else:
            raise ValueError("The other operand must be a Matrix.")
        
    def __mul__(self, other):
        if isinstance(other, Matrix):

            if self.cols != other.rows:
                raise ValueError("Matrices must have compatible dimensions for multiplication.")

            data=[[0.0 for _ in range(other.cols)] for _ in range(self.rows)]

            for i in range(self.rows):

                for j in range(other.cols):
                    data[i][j] = sum(self.data[i][k] * other.data[k][j] for k in range(self.cols))

            result = Matrix(data=data, rows=self.rows, cols=other.cols)
        elif isinstance(other, (int, float)):
            result = Matrix(rows=self.rows, cols=self.cols)

            for i in range(self.rows):

                for j in range(self.cols):
                    result.data[i][j] = self.data[i][j] * other
        else:
            raise ValueError("The other operand must be a Matrix.")
        
        return result

    def __truediv__(self, other):
        if isinstance(other, (int, float)):
            result = Matrix(rows=self.rows, cols=self.cols)

            for i in range(self.rows):

                for j in range(self.cols):
                    result.data[i][j] = self.data[i][j] / other

            return result
        else:
            raise ValueError("The other operand must be a scalar (int or float).")

    def __str__(self):
        string = ""

        for row in self.data:
            string += "[%s] \n"%(str(row))

        return string

    def matrix_multiply(self, other):
        if not isinstance(other, Matrix):

            if self.cols != other.rows:
                raise ValueError("Matrices must have compatible dimensions for multiplication.")
            
            result = Matrix(rows=self.rows, cols=other.cols)

            for i in range(self.rows):

                for j in range(other.cols):
                    result.data[i][j] = sum(self.data[i][k] * other.data[k][j] for k in range(self.cols))

            return result
        else:
            raise ValueError("The other operand must be a Matrix.")

    def transpose(self):
        result = Matrix(rows=self.cols, cols=self.rows)

        for i in range(self.rows):

            for j in range(self.cols):
                result.data[j][i] = self.data[i][j]

        return result

    def inverse(self):
        if self.rows != self.cols:
            raise ValueError("Only square matrices can be inverted.")

        size = self.rows
        augmented = [self.data[row][:] + [1.0 if row == col else 0.0 for col in range(size)] for row in range(size)]

        for column in range(size):
            pivot_row = max(range(column, size),key=lambda row: abs(augmented[row][column]))
            pivot = augmented[pivot_row][column]

            if abs(pivot) <= 1e-12:
                raise ValueError("Matrix is singular and cannot be inverted.")

            if pivot_row != column:
                augmented[column], augmented[pivot_row] = (augmented[pivot_row], augmented[column])

            pivot = augmented[column][column]
            augmented[column] = [value / pivot for value in augmented[column]]

            for row in range(size):
                if row == column:
                    continue

                factor = augmented[row][column]
                augmented[row] = [current - factor * pivot_value for current, pivot_value in zip(augmented[row], augmented[column])]

        return Matrix(data=[row[size:] for row in augmented], rows=size, cols=size)
)PY_EOF";

// ACPv1/General/RLS.py
constexpr char file_17[] = R"PY_EOF(from .MatrixMath import Matrix

class RLS:
    def __init__(self, Name, lambda_: float, delta: Matrix, Theta0: Matrix = Matrix([[0], [0], [0], [0]])):
        self.Name = Name
        self.lambda_ = lambda_  # Forgetting factor
        self.delta_matrix: Matrix = delta  # Initial covariance matrix
        self.Theta = Theta0  # Initial parameter vector
        self.yhistory = [0.0, 0.0]  # History of output measurements
        self.uhistory = [0.0, 0.0]  # History of input measurements
        self.y=0.0
        self.u=0.0

    def update(self, y: float, u: float):
        self.yhistory.append(y)
        self.uhistory.append(u)

        # Keep only the last two measurements
        if len(self.yhistory) > 2:
            self.yhistory.pop(0)
            self.uhistory.pop(0)

        # Create the regression vector phi
        phi = Matrix([[self.uhistory[0]], [self.uhistory[1]], [self.yhistory[0]], [self.yhistory[1]]])

        # Compute the Kalman gain
        P_phi = self.delta_matrix * phi
        gain_denominator = (self.lambda_ + (phi.transpose() * P_phi).data[0][0])
        K: Matrix = P_phi * (1 / gain_denominator)

        # Update the parameter estimates
        prediction_error = y - (phi.transpose() * self.Theta).data[0][0]
        self.Theta = self.Theta + K * prediction_error

        # Update the covariance matrix
        self.delta_matrix = (self.delta_matrix - (K * phi.transpose() * self.delta_matrix)) / self.lambda_

        return self.Theta
        
)PY_EOF";

// ACPv1/General/__init__.py
constexpr char file_18[] = R"PY_EOF(from .debug import *
from ..Filters.LKF import *
from ..Filters.RLS import *
from .MatrixMath import *
from .Interface import *

__all__= ["debug", "MatrixMath", "Interface"]
)PY_EOF";

// ACPv1/General/debug.py
constexpr char file_19[] = R"PY_EOF(from vex import *
import sys

utime = Timer()

"""Used for debugging functions in code."""

def debug_start(func):
    """Does error handling, prints all variables, and gives time fof funtion."""

    def wrapper(*args, **kwargs):
        try:
            speed:float=utime.time()
            print("Startingdebug for %s"%(func))
            func(*args, **kwargs)
            print(func)
            print("Time of function: %f Msec"%(utime.time() -speed))
            print(locals())
        except Exception as e:
            sys.print_exception(e) # type: ignore
    return wrapper

def debug_handling(func):
    """Puts in error handling."""

    def wrapper(*args, **kwargs):
        try:
            func(*args, **kwargs)
        except Exception as e:
            sys.print_exception(e) # type: ignore
    return wrapper

def debug_print(func):
    """Prints variables."""

    def wrapper(*args, **kwargs):
        print("Startingdebug for %s"%(func))
        func(*args, **kwargs)
        print(func)
        print(locals())
    return wrapper

def debug_time(func):
    """Prints time to exec the function."""

    def wrapper(*args, **kwargs):
        speed:float=utime.time()
        func(*args, **kwargs)
        print("Time of function: %f Msec"%(utime.time() - speed))
    return wrapper
)PY_EOF";

struct PyModule {
    const char* name;    // path relative to src/, e.g. "drive/__init__.py"
    const char* source;
    size_t size;         // bytes, without the terminating 0
};

constexpr size_t MODULE_COUNT = 20;
constexpr PyModule MODULES[] = {
    {"apfCode.py", file_0, sizeof(file_0) - 1},
    {"main.py", file_1, sizeof(file_1) - 1},
    {"ACPv1/ASAP.py", file_2, sizeof(file_2) - 1},
    {"ACPv1/NLADRCC.py", file_3, sizeof(file_3) - 1},
    {"ACPv1/PIDC.py", file_4, sizeof(file_4) - 1},
    {"ACPv1/__init__.py", file_5, sizeof(file_5) - 1},
    {"ACPv1/CLEARv2/CLA.py", file_6, sizeof(file_6) - 1},
    {"ACPv1/CLEARv2/ControllerInterface.py", file_7, sizeof(file_7) - 1},
    {"ACPv1/CLEARv2/RE.py", file_8, sizeof(file_8) - 1},
    {"ACPv1/CLEARv2/__init__.py", file_9, sizeof(file_9) - 1},
    {"ACPv1/Filters/CompFilter.py", file_10, sizeof(file_10) - 1},
    {"ACPv1/Filters/LKF.py", file_11, sizeof(file_11) - 1},
    {"ACPv1/Filters/RLS.py", file_12, sizeof(file_12) - 1},
    {"ACPv1/Filters/SKF.py", file_13, sizeof(file_13) - 1},
    {"ACPv1/General/Interface.py", file_14, sizeof(file_14) - 1},
    {"ACPv1/General/LKF.py", file_15, sizeof(file_15) - 1},
    {"ACPv1/General/MatrixMath.py", file_16, sizeof(file_16) - 1},
    {"ACPv1/General/RLS.py", file_17, sizeof(file_17) - 1},
    {"ACPv1/General/__init__.py", file_18, sizeof(file_18) - 1},
    {"ACPv1/General/debug.py", file_19, sizeof(file_19) - 1},
};

} // namespace frozen_py
