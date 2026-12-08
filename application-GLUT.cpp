//==============================================================================
/*
    ME 384 Haptics and Teleoperated Systems
    Rowing Project Teleoperation code
*/
//==============================================================================

//------------------------------------------------------------------------------
#include "chai3d.h"
#include <cmath>
#include <fstream>
#include <chrono>
#include <ctime>
#include <iomanip>

//------------------------------------------------------------------------------
using namespace chai3d;
using namespace std;
//------------------------------------------------------------------------------
#ifndef MACOSX
#include "GL/glut.h"
#else
#include "GLUT/glut.h"
#endif
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
// GENERAL SETTINGS
//------------------------------------------------------------------------------

// stereo Mode
/*
    C_STEREO_DISABLED:            Stereo is disabled
    C_STEREO_ACTIVE:              Active stereo for OpenGL NVDIA QUADRO cards
    C_STEREO_PASSIVE_LEFT_RIGHT:  Passive stereo where L/R images are rendered next to each other
    C_STEREO_PASSIVE_TOP_BOTTOM:  Passive stereo where L/R images are rendered above each other
*/
cStereoMode stereoMode = C_STEREO_DISABLED;

// fullscreen mode
bool fullscreen = false;

// mirrored display
bool mirroredDisplay = false;

// maximum number of devices supported by this application
const int MAX_DEVICES = 16;


//------------------------------------------------------------------------------
// DECLARED VARIABLES
//------------------------------------------------------------------------------

// a world that contains all objects of the virtual environment
cWorld* world;

// a camera to render the world in the window display
cCamera* camera;

// a light source to illuminate the objects in the world
cDirectionalLight* light;

// a haptic device handler
cHapticDeviceHandler* handler;

// a pointer to the current haptic device
cGenericHapticDevicePtr hapticDevice[MAX_DEVICES];

// number of haptic devices detected
int numHapticDevices = 0;

// labels to display each haptic device model
cLabel* labelHapticDeviceModel[MAX_DEVICES];

// labels to display the position [m] of each haptic device
cLabel* labelHapticDevicePosition[MAX_DEVICES];

// label to display the stroke counter
cLabel* labelStrokeCounter;

// global variable to store the position [m] of each haptic device
cVector3d hapticDevicePosition[MAX_DEVICES];

// a font for rendering text
cFontPtr font;

// a label to display the rate [Hz] at which the simulation is running
cLabel* labelRates;

// some small spheres (cursor) representing position of each haptic device
cShapeSphere* cursor[MAX_DEVICES];

// some lines representing the velocity vector of each haptic device
cShapeLine* velocity[MAX_DEVICES];

//// a small sphere (cursor) representing the haptic device 
//cShapeSphere* cursor[MAX_DEVICES];

// flag to indicate if the haptic simulation currently running
bool simulationRunning = false;

// flag to indicate if the haptic simulation has terminated
bool simulationFinished = true;

// flag to mark a complete stroke (and keep stroke counter to only incrementing once per stroke)
bool strokeComplete = false;

// int for toggling between haptic modes
int hapticMode;

// a frequency counter to measure the simulation graphic rate
cFrequencyCounter freqCounterGraphics;

// a frequency counter to measure the simulation haptic rate
cFrequencyCounter freqCounterHaptics;

// haptic thread
cThread* hapticsThread;

// information about computer screen and GLUT display window
int screenW;
int screenH;
int windowW;
int windowH;
int windowPosX;
int windowPosY;

// vector to hold previous position of the cursor
cVector3d prevPosition(1.0, 0.0, 0.0);

//// initialize start time 
//std::chrono::time_point<std::chrono::steady_clock> startTime{};

// structure to hold data points for logging
struct DataPoint {
    double time{ 0 };
    double rollErr{ 0 }; // error in pitch axis (handle axis)
    int stroke{ 0 }; // rowing stroke count
    chai3d::cVector3d pos;
    chai3d::cQuaternion rot; // angular position in quaternion form w, x, y, z
    chai3d::cVector3d force;
    chai3d::cVector3d torque;
};

// list to store all iterations (in memory)
std::vector<DataPoint> dataLog1;
std::vector<DataPoint> dataLog2;

// bool to swtich between logging
bool recordData = false;
bool logCreated = false;

chai3d::cPrecisionClock logClock;
std::ofstream logFile;

double subjectNum;
double expBlock;


// create clock
cPrecisionClock stopWatch;

// keep count of user's stroke
int currStroke{ 0 };


//------------------------------------------------------------------------------
// DECLARED FUNCTIONS
//------------------------------------------------------------------------------

// callback when the window display is resized
void resizeWindow(int w, int h);

// callback when a key is pressed
void keySelect(unsigned char key, int x, int y);

// callback to render graphic scene
void updateGraphics(void);

// callback of GLUT timer
void graphicsTimer(int data);

// function that closes the application
void close(void);

// main haptics simulation loop
void updateHaptics(void);




//==============================================================================
/*
    TEMPLATE:    application.cpp

    Description of your application.
*/
//==============================================================================

int main(int argc, char* argv[])
{
    //--------------------------------------------------------------------------
    // INITIALIZATION
    //--------------------------------------------------------------------------
    cout << "Enter subject number: ";
    cin >> subjectNum;

    cout << endl;
    cout << "-----------------------------------" << endl;
    cout << "CHAI3D" << endl;
    cout << "-----------------------------------" << endl << endl << endl;
    cout << "Keyboard Options:" << endl << endl;
    cout << "[0] - Mode 0: Hold Lambda in zero position on startup" << endl;
    cout << "[1] - Mode 1: Null condition - no leader-follower haptics" << endl;
    cout << "[2] - Mode 2: Unilateral teleoperation" << endl;
    cout << "[3] - Mode 3: Bilateral teleoperation" << endl;
    cout << "\n" << endl;
    cout << "[r] - Record data" << endl;
    cout << "[s] - Reset stroke counter" << endl;
    cout << "[a] - Pre-test" << endl;
    cout << "[b] - Haptic test" << endl;
    cout << "[c] - Post-test" << endl;
    cout << "\n" << endl;
    cout << "[q] - Exit application" << endl;
    cout << endl << endl;


    //--------------------------------------------------------------------------
    // OPENGL - WINDOW DISPLAY
    //--------------------------------------------------------------------------

    // initialize GLUT
    glutInit(&argc, argv);

    // retrieve  resolution of computer display and position window accordingly
    screenW = glutGet(GLUT_SCREEN_WIDTH);
    screenH = glutGet(GLUT_SCREEN_HEIGHT);
    windowW = (int)(0.8 * screenH);
    windowH = (int)(0.5 * screenH);
    windowPosY = (screenH - windowH) / 2;
    windowPosX = windowPosY;

    // initialize the OpenGL GLUT window
    glutInitWindowPosition(windowPosX, windowPosY);
    glutInitWindowSize(windowW, windowH);

    if (stereoMode == C_STEREO_ACTIVE)
        glutInitDisplayMode(GLUT_RGB | GLUT_DEPTH | GLUT_DOUBLE | GLUT_STEREO);
    else
        glutInitDisplayMode(GLUT_RGB | GLUT_DEPTH | GLUT_DOUBLE);

    // create display context and initialize GLEW library
    glutCreateWindow(argv[0]);

#ifdef GLEW_VERSION
    // initialize GLEW
    glewInit();
#endif

    // setup GLUT options
    glutDisplayFunc(updateGraphics);
    glutKeyboardFunc(keySelect);
    glutReshapeFunc(resizeWindow);
    glutSetWindowTitle("CHAI3D");

    // set fullscreen mode
    if (fullscreen)
    {
        glutFullScreen();
    }


    //--------------------------------------------------------------------------
    // WORLD - CAMERA - LIGHTING
    //--------------------------------------------------------------------------

    // create a new world.
    world = new cWorld();

    // set the background color of the environment
    world->m_backgroundColor.setBlack();

    // create a camera and insert it into the virtual world
    camera = new cCamera(world);
    world->addChild(camera);

    // position and orient the camera
    camera->set(cVector3d(0.5, 0.0, 0.0),    // camera position (eye)
        cVector3d(0.0, 0.0, 0.0),    // look at position (target)
        cVector3d(0.0, 0.0, 1.0));   // direction of the (up) vector

    // set the near and far clipping planes of the camera
    camera->setClippingPlanes(0.01, 10.0);

    // set stereo mode
    camera->setStereoMode(stereoMode);

    // set stereo eye separation and focal length (applies only if stereo is enabled)
    camera->setStereoEyeSeparation(0.01);
    camera->setStereoFocalLength(0.5);

    // set vertical mirrored display mode
    camera->setMirrorVertical(mirroredDisplay);

    // create a directional light source
    light = new cDirectionalLight(world);

    // insert light source inside world
    world->addChild(light);

    // enable light source
    light->setEnabled(true);

    // define direction of light beam
    light->setDir(-1.0, 0.0, 0.0);

    // create a font
    font = NEW_CFONT_CONSOLAS_18();


    //--------------------------------------------------------------------------
    // HAPTIC DEVICE
    //--------------------------------------------------------------------------

    // create a haptic device handler
    handler = new cHapticDeviceHandler();

    // get number of haptic devices
    numHapticDevices = handler->getNumDevices();

    // setup each haptic device
    for (int i = 0; i < numHapticDevices; i++)
    {
        // get a handle to the first haptic device
        handler->getDevice(hapticDevice[i], i);

        // open a connection to haptic device
        hapticDevice[i]->open();

        // calibrate device (if necessary)
        hapticDevice[i]->calibrate();

        // retrieve information about the current haptic device
        cHapticDeviceInfo info = hapticDevice[i]->getSpecifications();

        // create a sphere (cursor) to represent the haptic device
        cursor[i] = new cShapeSphere(0.01);

        // insert cursor inside world
        world->addChild(cursor[i]);

        // create small line to illustrate the velocity of the haptic device
        velocity[i] = new cShapeLine(cVector3d(0, 0, 0), cVector3d(0, 0, 0));

        // insert line inside world
        world->addChild(velocity[i]);


        // display a reference frame if haptic device supports orientations
        if (info.m_sensedRotation == true)
        {
            // display reference frame
            cursor[i]->setShowFrame(true);

            // set the size of the reference frame
            cursor[i]->setFrameSize(0.05);
        }

        // if the device has a gripper, enable the gripper to simulate a user switch
        hapticDevice[i]->setEnableGripperUserSwitch(true);

        // create a label to display the haptic device model
        labelHapticDeviceModel[i] = new cLabel(font);
        camera->m_frontLayer->addChild(labelHapticDeviceModel[i]);
        labelHapticDeviceModel[i]->setText(info.m_modelName);

        // create a label to display the position of haptic device
        labelHapticDevicePosition[i] = new cLabel(font);
        camera->m_frontLayer->addChild(labelHapticDevicePosition[i]);

    }

    // create a label for the stroke counter
    labelStrokeCounter = new cLabel(font);
    camera->m_frontLayer->addChild(labelStrokeCounter);

    cout << "Haptic Devices Detected:" << numHapticDevices << endl;


    //--------------------------------------------------------------------------
    // WIDGETS
    //--------------------------------------------------------------------------

    // create a font
    cFontPtr font = NEW_CFONT_CALIBRI_20();

    // create a label to display the haptic rate of the simulation
    labelRates = new cLabel(font);
    labelRates->m_fontColor.setWhite();
    camera->m_frontLayer->addChild(labelRates);

    //--------------------------------------------------------------------------
    // DATA LOGGING
    //--------------------------------------------------------------------------

    if (recordData) {

        cout << "Creating log file..." << endl;

        // build a timestamped filename: log_YYYY-MM-DD_HourHour-MinMin-SecSec.csv
        std::time_t now = std::time(nullptr);
        std::tm timeInfo;
        localtime_s(&timeInfo, &now);

        std::ostringstream name;
        name << "log_S" << std::setw(2) << std::setfill('0') << subjectNum
             << "_" << std::put_time(&timeInfo, "%Y-%m-%d_%H-%M-%S") << ".csv";
        std::string filename = name.str();

        logFile.open(filename, std::ios::out | std::ios::trunc);
        if (!logFile.is_open())
        {
            cout << "Error: could not open log file." << endl;
            close();
            return (-1);
        }

        // header row 
        logFile << "Subject, ExpBlock, HapticMode, "
                    "RelativeTime1, RollErr1, Stroke1, PosX1, PosY1, PosZ1, RotW1, RotX1, RotY1, RotZ1, ForceX1, ForceY1, ForceZ1, TorqueX1, TorqueY1, TorqueZ1, "
                    "RelativeTime2, RollErr2, Stroke2, PosX2, PosY2, PosZ2, RotW2, RotX2, RotY2, RotZ2, ForceX2, ForceY2, ForceZ2, TorqueX2, TorqueY2, TorqueZ2\n";

        // begin logClock just before haptic thread
        logClock.start();
    }

    //--------------------------------------------------------------------------
    // START SIMULATION
    //--------------------------------------------------------------------------

    // create a thread which starts the main haptics rendering loop
    hapticsThread = new cThread();
    hapticsThread->start(updateHaptics, CTHREAD_PRIORITY_HAPTICS);

    // setup callback when application exits
    atexit(close);

    // start the main graphics rendering loop
    glutTimerFunc(20, graphicsTimer, 0);
    glutMainLoop();

    // exit
    return (0);
}

//------------------------------------------------------------------------------

void resizeWindow(int w, int h)
{
    windowW = w;
    windowH = h;
}

//------------------------------------------------------------------------------

void keySelect(unsigned char key, int x, int y)
{
    // option ESC: exit
    if ((key == 27) || (key == 'q'))
    {
        exit(0);
    }

    // option f: toggle fullscreen
    if (key == 'f')
    {
        if (fullscreen)
        {
            windowPosX = glutGet(GLUT_INIT_WINDOW_X);
            windowPosY = glutGet(GLUT_INIT_WINDOW_Y);
            windowW = glutGet(GLUT_INIT_WINDOW_WIDTH);
            windowH = glutGet(GLUT_INIT_WINDOW_HEIGHT);
            glutPositionWindow(windowPosX, windowPosY);
            glutReshapeWindow(windowW, windowH);
            fullscreen = false;
        }
        else
        {
            glutFullScreen();
            fullscreen = true;
        }
    }

    // option m: toggle vertical mirroring
    if (key == 'm')
    {
        mirroredDisplay = !mirroredDisplay;
        camera->setMirrorVertical(mirroredDisplay);
    }
     
    if (key == 'r') 
    {
        recordData = true;
        cout << "record data switched to true" << endl;
    }

    if (key == 's') {
        currStroke = 0;
        cout << "stroke counter reset to 0" << endl;
    }

    if (key == '0')
    {
        hapticMode = 0;
    }

    if (key == '1')
    {
        hapticMode = 1;
        cout << "haptic mode NULL enabled" << endl;
    }

    if (key == '2')
    {
        hapticMode = 2;
        cout << "haptic mode UNILAT enabled" << endl;
    }

    if (key == '3')
    {
        hapticMode = 3;
        cout << "haptic mode BILAT enabled" << endl;
    }

    if (key == 'a')
    {
        expBlock = 0;
        cout << "pre-test block started" << endl;
    }

    if (key == 'b')
    {
        expBlock = 1;
        cout << "training block started" << endl;
    }

    if (key == 'c')
    {
        expBlock = 2;
        cout << "post-test block started" << endl;
    }
}

//------------------------------------------------------------------------------

void close(void)
{
    // stop the simulation
    simulationRunning = false;

    // wait for graphics and haptics loops to terminate
    while (!simulationFinished) { cSleepMs(100); }

    if (recordData) {
        for (size_t k = 0; k < dataLog1.size(); k++) {
            const DataPoint& d1 = dataLog1[k];
            const DataPoint& d2 = dataLog2[k];

            logFile << subjectNum << "," << expBlock << "," << hapticMode << ","
                << d1.time << "," << d1.rollErr << "," << d1.stroke << ","
                << d1.pos.x() << "," << d1.pos.y() << "," << d1.pos.z() << ","
                << d1.rot.w << "," << d1.rot.x << "," << d1.rot.y << "," << d1.rot.z << ","
                << d1.force.x() << "," << d1.force.y() << "," << d1.force.z() << ","
                << d1.torque.x() << "," << d1.torque.y() << "," << d1.torque.z() << ","

                << d2.time << "," << d2.rollErr << "," << d2.stroke << ","
                << d2.pos.x() << "," << d2.pos.y() << "," << d2.pos.z() << ","
                << d2.rot.w << "," << d2.rot.x << "," << d2.rot.y << "," << d2.rot.z << ","
                << d2.force.x() << "," << d2.force.y() << "," << d2.force.z() << ","
                << d2.torque.x() << "," << d2.torque.y() << "," << d2.torque.z() << "\n";
        }
    }


    // close the log file
    if (logFile.is_open())
    {
        logFile.flush();
        logFile.close();
    }


    // close haptic device
    for (int i = 0; i < numHapticDevices; i++)
    {
        hapticDevice[i]->close();
    }

    // delete resources
    delete hapticsThread;
    delete world;
    delete handler;
}

//------------------------------------------------------------------------------

void graphicsTimer(int data)
{
    if (simulationRunning)
    {
        glutPostRedisplay();
    }

    glutTimerFunc(20, graphicsTimer, 0);
}

//------------------------------------------------------------------------------

void updateGraphics(void)
{
    /////////////////////////////////////////////////////////////////////
    // UPDATE WIDGETS
    /////////////////////////////////////////////////////////////////////

    // update haptic and graphic rate data
    labelRates->setText(cStr(freqCounterGraphics.getFrequency(), 0) + " Hz / " +
        cStr(freqCounterHaptics.getFrequency(), 0) + " Hz");

    // update position of label
    labelRates->setLocalPos((int)(0.5 * (windowW - labelRates->getWidth())), 15);

    // update stroke counter  and its position
    labelStrokeCounter->setText("Stroke Count:" + cStr(currStroke));
    labelStrokeCounter->setLocalPos((int)(0.5 * (windowW - labelRates->getWidth())), 30);

    /////////////////////////////////////////////////////////////////////
    // RENDER SCENE
    /////////////////////////////////////////////////////////////////////

    // update shadow maps (if any)
    world->updateShadowMaps(false, mirroredDisplay);

    // render world
    camera->renderView(windowW, windowH);

    // swap buffers
    glutSwapBuffers();

    // wait until all GL commands are completed
    glFinish();

    // check for any OpenGL errors
    GLenum err;
    err = glGetError();
    if (err != GL_NO_ERROR) cout << "Error:  %s\n" << gluErrorString(err);

    // signal frequency counter
    freqCounterGraphics.signal(1);

    /////////////////////////////////////////////////////////////////////
    // DATA LOGGING
    /////////////////////////////////////////////////////////////////////

    // Check continously for recordData flag to turn on and then create csv file
    if (recordData && !logCreated) {

        cout << "Creating log file..." << endl;

        // build a timestamped filename: log_YYYY-MM-DD_HourHour-MinMin-SecSec.csv
        std::time_t now = std::time(nullptr);
        std::tm timeInfo;
        localtime_s(&timeInfo, &now);

        std::ostringstream name;
        name << "log_" << std::put_time(&timeInfo, "%Y-%m-%d_%H-%M-%S") << ".csv";
        std::string filename = name.str();

        logFile.open(filename, std::ios::out | std::ios::trunc);
        if (!logFile.is_open())
        {
            cout << "Error: could not open log file." << endl;
            close();
            return;
        }

        // header row 
        logFile << "Subject, ExpBlock, HapticMode, "
                    "RelativeTime1, RollErr1, Stroke1, PosX1, PosY1, PosZ1, RotW1, RotX1, RotY1, RotZ1, ForceX1, ForceY1, ForceZ1, TorqueX1, TorqueY1, TorqueZ1, "
                    "RelativeTime2, RollErr2, Stroke2, PosX2, PosY2, PosZ2, RotW2, RotX2, RotY2, RotZ2, ForceX2, ForceY2, ForceZ2, TorqueX2, TorqueY2, TorqueZ2\n";

        logCreated = true;

        // begin logClock just before haptic thread
        logClock.start();
    }

    // Log data at same rate as updateGraphics
    if (recordData) {

        // get current time since logClock started
        double currentTime = logClock.getCurrentTimeSeconds();

        // Record positions, forces, torques, rotation, roll error
        std::array<DataPoint, 2> combinedDataLog;

        // Store rotation matrices
        std::array<cMatrix3d, 2> rotations; 

        // Loop through both DataPoint records for each haptic device
        for (int i = 0; i < 2; i++) {
            combinedDataLog[i].time = currentTime;
            combinedDataLog[i].stroke = currStroke;

            hapticDevice[i]->getPosition(combinedDataLog[i].pos);
            hapticDevice[i]->getRotation(rotations[i]);
            combinedDataLog[i].rot.fromRotMat(rotations[i]);

            hapticDevice[i]->getForce(combinedDataLog[i].force);
            hapticDevice[i]->getTorque(combinedDataLog[i].torque);
        }

        // Calculate pitch error using same math as force command
        
        // Extract roll angles (no negative signs here)
        double roll1 = atan2(rotations[0](2, 1), rotations[0](2, 2));
        double roll2 = atan2(rotations[1](2, 1), rotations[1](2, 2));

        // Mirrored error: zero when roll2 = -roll1
        double rollErr = roll1 + roll2;
        rollErr = atan2(sin(rollErr), cos(rollErr));   // wrap to [-pi, pi]

        // Append to both datalogs for clarity
        combinedDataLog[0].rollErr = rollErr;
        combinedDataLog[1].rollErr = rollErr;

        // Rows from combinedDataLog to the main data arrays holding all iterations
        dataLog1.push_back(combinedDataLog[0]);
        dataLog2.push_back(combinedDataLog[1]);
    } 

    // extract the yaw angle of the leader
    cMatrix3d leaderRot;
    hapticDevice[0]->getRotation(leaderRot);
    double leaderYaw = atan2(leaderRot(1, 0), leaderRot(0, 0));

    // extract the yaw angular velocity
    cVector3d leaderGlobalAngVel;
    hapticDevice[0]->getAngularVelocity(leaderGlobalAngVel);
    //cVector3d leaderLocalAngVel = cTranspose(leaderRot) * leaderGlobalAngVel; // convert to the local frame
    double leaderYawAngVel = leaderGlobalAngVel.z();

    //// debugging
    //cout << "Leader Yaw Angle:" << leaderYaw << " rad" << endl;
    //cout << "Leader Yaw Angular Velocity: " << leaderYawAngVel << " rad/s" << endl;

    // IF LEFT LAMBDA IS LEADER
    //if (leaderYaw < -C_PI / 2 && leaderYawAngVel > 0.4 && strokeComplete != true) {
    //    currStroke += 1;
    //    strokeComplete = true;
    //}

    //if (leaderYaw > -C_PI / 2) {
    //    strokeComplete = false;
    //}

    // IF RIGHT LAMBDA IS LEADER
    if (leaderYaw > C_PI / 2 && leaderYawAngVel < -0.4 && strokeComplete != true) {
        currStroke += 1;
        strokeComplete = true;
    }

    if (leaderYaw < C_PI / 2) {
        strokeComplete = false;
    }

}

//------------------------------------------------------------------------------

void updateHaptics(void)
{
    // simulation in now running
    simulationRunning = true;
    simulationFinished = false;

    // main haptic simulation loop
    while (simulationRunning)
    {
        /////////////////////////////////////////////////////////////////////
        // READ HAPTIC DEVICE
        /////////////////////////////////////////////////////////////////////

        // for teleop modes: read states of the devices individually
        cVector3d position1;
        cVector3d velocity1;
        cMatrix3d rotation1;
        cVector3d rotVel1;
        hapticDevice[0]->getPosition(position1);
        hapticDevice[0]->getLinearVelocity(velocity1);
        hapticDevice[0]->getRotation(rotation1);
        hapticDevice[0]->getAngularVelocity(rotVel1);


        cVector3d position2;
        cVector3d velocity2;
        cMatrix3d rotation2;
        cVector3d rotVel2;
        hapticDevice[1]->getPosition(position2);
        hapticDevice[1]->getLinearVelocity(velocity2);
        hapticDevice[1]->getRotation(rotation2);
        hapticDevice[1]->getAngularVelocity(rotVel2);


        /////////////////////////////////////////////////////////////////////
        // UPDATE 3D CURSOR MODEL
        /////////////////////////////////////////////////////////////////////

        // update position and orienation of cursor
        cursor[0]->setLocalPos(position1);
        cursor[0]->setLocalRot(rotation1);

        cursor[1]->setLocalPos(position2);
        cursor[1]->setLocalRot(rotation2);

        /////////////////////////////////////////////////////////////////////
        // COMPUTE FORCES
        /////////////////////////////////////////////////////////////////////

        // variables for forces
        cVector3d force(0, 0, 0);
        cVector3d torque(0, 0, 0);
        double gripperForce = 0.0;

        // force variables for teleoperation
        cVector3d force1(0, 0, 0);
        cVector3d force2(0, 0, 0);
        cVector3d torque1(0, 0, 0);
        cVector3d torque2(0, 0, 0);

        // Hold Lambda in zero position on startup and on pressing the 0 key
        if (hapticMode == 0) {
            // define constants
            double K = 400;
            double b = 8;
            double Kr = 0.5;
            double br = 0.01;

            // zero position of the lambda
            cVector3d zeroPos(0, 0, 0); // define target location 
            //cMatrix3d startRot1(0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 1.0);
            //cMatrix3d startRot2(0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0);
            cMatrix3d startRot;
            startRot.identity(); 

            // compute spring force 
            cVector3d springForce1 = -K * (position1 - zeroPos) - b * velocity1;
            cVector3d springForce2 = -K * (position2 - zeroPos) - b * velocity2;
            force1.add(springForce1);
            force2.add(springForce2);

            // compute spring torque
            cVector3d axis1;
            cVector3d axis2;
            double angle1;
            double angle2;
            cMatrix3d deltaRotation1 = cTranspose(startRot) * rotation1; // NO transpose! So that it flips
            cMatrix3d deltaRotation2 = cTranspose(startRot) * rotation2;
            deltaRotation1.toAxisAngle(axis1, angle1);
            deltaRotation2.toAxisAngle(axis2, angle2);
            torque1 = -(rotation1 * ((Kr * angle1) * axis1)) - br * (rotVel1);
            torque2 = -(rotation2 * ((Kr * angle2) * axis2)) - br * (rotVel2);

        }

        // Null condition - no leader-follower haptics
        if (hapticMode == 1) {
            // define constants
            double K = 400;
            double b = 8;
            double Kr = 0.5;
            double br = 0.01;

            // zero position of the lambda
            cVector3d zeroPos(0, 0, 0); // define target location 

            // compute spring force 
            cVector3d springForce1 = -K * (position1 - zeroPos) - b * velocity1;
            cVector3d springForce2 = -K * (position2 - zeroPos) - b * velocity2;
            force1.add(springForce1);
            force2.add(springForce2);

        }

        // Unilateral teleoperation 
        if (hapticMode == 2) {
            // rotational spring constants
            double Kr1 = 10.0; // I was using 2
            double Kr2 = 10.0;

            // derivative spring constants
            double Krd1 = 0.01; // N.m
            double Krd2 = 0.01;

            // compute linear forces fixing the handle in a 'pivot point'
            cVector3d zeroPos(0, 0, 0); // define target location 

            // define constants attracting cursor to the pivot point
            double K = 400;
            double b = 8;

            // compute spring force
            cVector3d springForce1 = -K * (position1 - zeroPos) - b * velocity1;
            cVector3d springForce2 = -K * (position2 - zeroPos) - b * velocity2;
            force1.add(springForce1);
            force2.add(springForce2);

            // extract roll angles
            double roll1 = atan2(rotation1(2, 1), rotation1(2, 2));
            double roll2 = atan2(rotation2(2, 1), rotation2(2, 2));
            double pitch1 = atan2(-rotation1(2, 0), sqrt(rotation1(2, 1) * rotation1(2, 1) + rotation1(2, 2) * rotation1(2, 2)));
            double pitch2 = atan2(-rotation2(2, 0), sqrt(rotation2(2, 1) * rotation2(2, 1) + rotation2(2, 2) * rotation2(2, 2)));
            // yaw of each device (needed to locate each device's pitch axis)
            double yaw1 = atan2(rotation1(1, 0), rotation1(0, 0));
            double yaw2 = atan2(rotation2(1, 0), rotation2(0, 0));

            // current pitch-joint axis of each device, in the base frame
            cVector3d pitchAxis1(-sin(yaw1), cos(yaw1), 0.0);
            cVector3d pitchAxis2(-sin(yaw2), cos(yaw2), 0.0);

            // mirrored error: zero when roll2 = -roll1
            double rollErr = roll1 + roll2;
            double pitchErr = pitch2 - pitch1;
            rollErr = atan2(sin(rollErr), cos(rollErr));   // wrap to [-pi, pi]

            // mirrored rate error: zero when w2 = -w1
            double rollRateErr = rotVel1.x() + rotVel2.x();
            double pitchRateErr = rotVel2.dot(pitchAxis2) - rotVel1.dot(pitchAxis1);

            //// axial torque on device 2 only
            //torque2 = cVector3d(0.0, -Kr2 * pitchErr - Krd2 * pitchRateErr, 0.0);

            // torque about the follower's own pitch axis
            double tau = -Kr2 * pitchErr - Krd2 * pitchRateErr;
            torque2 = tau * pitchAxis2;

        }

        // Bilateral teleoperation 
        if (hapticMode == 3) {
            // rotational spring constants
            double Kr1 = 7.5;
            double Kr2 = 10.0;

            // derivative spring constants
            double Krd1 = 0.01; // N.m
            double Krd2 = 0.01;

            // compute linear forces fixing the handle in a 'pivot point'
            cVector3d target(0, 0, 0); // define target location 

            // define spring constant attracting cursor to the target
            double K = 400;
            double b = 8;

            // compute spring force
            cVector3d springForce1 = -K * (position1 - target) - b * velocity1;
            cVector3d springForce2 = -K * (position2 - target) - b * velocity2;
            force1.add(springForce1);
            force2.add(springForce2);

            // extract roll angles
            double roll1 = atan2(rotation1(2, 1), rotation1(2, 2));
            double roll2 = atan2(rotation2(2, 1), rotation2(2, 2));
            double pitch1 = atan2(-rotation1(2, 0), sqrt(rotation1(2, 1) * rotation1(2, 1) + rotation1(2, 2) * rotation1(2, 2)));
            double pitch2 = atan2(-rotation2(2, 0), sqrt(rotation2(2, 1) * rotation2(2, 1) + rotation2(2, 2) * rotation2(2, 2)));
            // yaw of each device (needed to locate each device's pitch axis)
            double yaw1 = atan2(rotation1(1, 0), rotation1(0, 0));
            double yaw2 = atan2(rotation2(1, 0), rotation2(0, 0));

            // current pitch-joint axis of each device, in the base frame
            cVector3d pitchAxis1(-sin(yaw1), cos(yaw1), 0.0);
            cVector3d pitchAxis2(-sin(yaw2), cos(yaw2), 0.0);

            // mirrored error: zero when roll2 = -roll1
            double rollErr = roll1 + roll2;
            double pitchErr = pitch2 - pitch1;
            rollErr = atan2(sin(rollErr), cos(rollErr));   // wrap to [-pi, pi]

            // mirrored rate error: zero when w2 = -w1
            double rollRateErr = rotVel1.x() + rotVel2.x();
            double pitchRateErr = rotVel2.dot(pitchAxis2) - rotVel1.dot(pitchAxis1);

            //// axial torque on device 2 only
            //torque2 = cVector3d(0.0, -Kr2 * pitchErr - Krd2 * pitchRateErr, 0.0);

            // torque about the follower's own pitch axis
            double tau1 = -Kr1 * pitchErr - Krd1 * pitchRateErr;
            torque1 = -tau1 * pitchAxis1;
            double tau2 = -Kr2 * pitchErr - Krd2 * pitchRateErr;
            torque2 = tau2 * pitchAxis2;
        }


        /////////////////////////////////////////////////////////////////////
        // APPLY FORCES
        /////////////////////////////////////////////////////////////////////

        // send computed force, torque, and gripper force to haptic device
        hapticDevice[0]->setForceAndTorqueAndGripperForce(force1, torque1, gripperForce);
        hapticDevice[1]->setForceAndTorqueAndGripperForce(force2, torque2, gripperForce);

        // update frequency counter
        freqCounterHaptics.signal(1);

    }

    // exit haptics thread
    simulationFinished = true;
}

//-----------------------------------------------------------------------------