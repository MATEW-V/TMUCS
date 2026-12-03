#include <Arduino.h>
// data types
// filtered ultrasonic readings in cm, 999 = no echo / no wall
struct USData
{
  float front;
  float fr; // front-right
  float br; // back-right
};

// wall estimate from the two side sensors
struct WallData
{
  float d;     // distance to wall, cm
  float theta; // heading to wall, rad (+ = nose pointing away)
  bool valid;
};

// one ultrasonic sensor: pins, filter history, echo timing
struct Sonar
{
  int trig;
  int echo;
  float hist[3]; // last 3 raw readings for the median
  int histIdx;
  float filtered;
  unsigned long trigUs;
  unsigned long riseUs;
};

// pins
// motor driver
const int A_1B = 5;  // right reverse
const int A_1A = 6;  // right forward
const int B_1B = 9;  // left forward
const int B_1A = 10; // left reverse

// speaka
const int SPEAKER = 13;

// ultrasonic sensors
const int frontTrig = 3;
const int frontEcho = 4;
const int frTrig = 7;
const int frEcho = 8;
const int brTrig = 11;
const int brEcho = 12;

// IR sensors (digital, inverted: 1 = black, 0 = white)
const int frontIR = A0;
const int rightIR = A1;

// constants
// motors
const int FULL_SPEED = 255;             // turning speed
const int WALL_SPEED = 190;             // following speed, leaves room to steer
const int RIGHT_FWD_TRIM = -25;          // right motor is faster going forward
const int LEFT_BACK_TRIM = 14;          // left motor trim when reversing
const unsigned long TURN_MS = 725;      // NEW 90deg turn idk why
const unsigned long SPIN_360_MS = 2650; // full spin that is 4* 90 but less bc static fric or wtv
const unsigned long SONAR_LAG = 50;     // filtr delay keep it low it breaks

// ultrasonic
const float NO_ECHO = 999;
const unsigned long SLOT_MS = 20;                 // one sensor per slot, each sensor updates every 60 ms
const unsigned long ECHO_START_TIMEOUT_US = 7000; // echo should rise right after trigger
const unsigned long ECHO_MAX_US = 6000;           // ~100 cm, longer = no echo
const float EMA_ALPHA = 0.5;                      // weight of newest median

// wall following
const float TARGET_CM = 16.0;
const float SENSOR_SPACING_CM = 10.0; // L between side sensors. new is 10
const unsigned long CONTROL_MS = 30;

// controller
const float KP_D = 1.8;    // pwm per cm of distance error
const float KP_TH = 100.0; // pwm per rad of heading error (damping)
const float KI_D = 1.0;    // pwm per cm*s
const float I_MAX = 20.0;  // integral clamp
const float MAX_STEER = 200;
const float ED_MAX = 8.0;       // distance error clamp, cm
const float RECOVER_STEER = 10; // steer when the wall is lost

// fsm thresholds
const float FRONT_STOP_CM = 20; // front wall closer = stop
const float LOST_WALL_CM = 30;  // side sensor farther = wall lost
const int CONFIRM = 1;          // readings in a row to trust an event

const unsigned long START_DELAY_MS = 5000;

// sensor indexes
const int S_FR = 0;
const int S_BR = 1;
const int S_FRONT = 2;

// globals
Sonar sonars[3] = {
    {frTrig, frEcho, {999, 999, 999}, 0, 999, 0, 0},
    {brTrig, brEcho, {999, 999, 999}, 0, 999, 0, 0},
    {frontTrig, frontEcho, {999, 999, 999}, 0, 999, 0, 0}};

// sensor read phase: i = idle, r = waiting for echo rise, f = waiting for echo fall
char usPhase = 'i';
int activeSensor = S_FR;
unsigned long slotStartMs = 0;

// f = search, w = wall follow + find corner, p = done, w = waypoint
char state = 'f';
int corner = -1; // 0 = W/W, 1 = W/B, 2 = B/W, 3 = B/B (front IR / right IR), -1 = unknown

// consecutive front readings closer than FRONT_STOP_CM, updated when the front sonar finishes
int frontClose = 0;

USData us;

// controller
float integral = 0;
float lastTheta = 0; // last valid heading
unsigned long lastControlMs = 0;

void setup()
{
  Serial.begin(9600);

  pinMode(A_1B, OUTPUT);
  pinMode(A_1A, OUTPUT);
  pinMode(B_1B, OUTPUT);
  pinMode(B_1A, OUTPUT);
  pinMode(frontIR, INPUT);
  pinMode(rightIR, INPUT);
  pinMode(SPEAKER, OUTPUT);

  for (int i = 0; i < 3; i++)
  {
    pinMode(sonars[i].trig, OUTPUT);
    pinMode(sonars[i].echo, INPUT);
  }

  delay(START_DELAY_MS);

  // fill the filters before moving
  slotStartMs = millis();
  flushSonars(400);
}

void loop()
{
  // turnLeft(2650);
  // stopMove();
  // delay(2000);
  // turnLeft(2200);
  // delay(2000);
  // stopMove();
  // delay(2000);
  us = readUSData();
  if (state == 'f')
  {
    APPROACH();
    state = 'w';
  }
  else if (state == 'w')
  {
    FINDCORNER();
    NAVIGATE();
  }

  else
    stopMove();
}

// helpers
// keep reading the sonars for ms so the filters and counters refresh
void flushSonars(unsigned long ms)
{
  unsigned long t0 = millis();
  while (millis() - t0 < ms)
    us = readUSData();
}

// majority of 5 reads
bool irBlack(int pin)
{
  int highs = 0;
  for (int i = 0; i < 5; i++)
  {
    highs += digitalRead(pin);
    delay(5);
  }
  return highs >= 3;
}

// beeper n times
void beep(int n)
{
  for (int i = 0; i < n; i++)
  {
    tone(SPEAKER, 2000, 200); // 2 kHz for 200 ms
    delay(400);               // 200 on, 200 off
  }
}

// sensors
float median3(float a, float b, float c)
{
  return max(min(a, b), min(max(a, b), c));
}

// median of last 3 removes spikes, 999 passes straight through
void finishReading(float raw)
{
  Sonar &s = sonars[activeSensor];

  s.hist[s.histIdx] = raw;
  s.histIdx = (s.histIdx + 1) % 3;

  float m = median3(s.hist[0], s.hist[1], s.hist[2]);
  if (m >= NO_ECHO)
    s.filtered = NO_ECHO;
  else if (s.filtered >= NO_ECHO)
    s.filtered = m;
  else
    s.filtered = EMA_ALPHA * m + (1.0 - EMA_ALPHA) * s.filtered;

  // counter for the fsm
  if (activeSensor == S_FRONT)
    frontClose = (s.filtered < FRONT_STOP_CM) ? frontClose + 1 : 0;

  // next sensor, only one pings at a time
  activeSensor = (activeSensor + 1) % 3;
  usPhase = 'i';
  slotStartMs = millis();
}

// non-blocking, call every loop, returns latest filtered distances
USData readUSData()
{
  Sonar &s = sonars[activeSensor];

  if (usPhase == 'i')
  {
    if (millis() - slotStartMs >= SLOT_MS)
    {
      digitalWrite(s.trig, LOW);
      delayMicroseconds(2);
      digitalWrite(s.trig, HIGH);
      delayMicroseconds(10);
      digitalWrite(s.trig, LOW);
      s.trigUs = micros();
      usPhase = 'r';
    }
  }
  else if (usPhase == 'r')
  {
    if (digitalRead(s.echo) == HIGH)
    {
      s.riseUs = micros();
      usPhase = 'f';
    }
    else if (micros() - s.trigUs > ECHO_START_TIMEOUT_US)
    {
      finishReading(NO_ECHO);
    }
  }
  else
  {
    if (digitalRead(s.echo) == LOW)
    {
      finishReading((micros() - s.riseUs) / 58.0);
    }
    else if (micros() - s.riseUs > ECHO_MAX_US)
    {
      finishReading(NO_ECHO);
    }
  }

  USData data;
  data.front = sonars[S_FRONT].filtered;
  data.fr = sonars[S_FR].filtered;
  data.br = sonars[S_BR].filtered;
  return data;
}

// distance and heading from the two side sensors
WallData estimateWall(USData data)
{
  WallData w;
  w.valid = (data.fr < LOST_WALL_CM && data.br < LOST_WALL_CM);
  w.d = 0;
  w.theta = 0;
  if (w.valid)
  {
    w.theta = atan2(data.fr - data.br, SENSOR_SPACING_CM);
    w.d = (data.fr + data.br) / 2.0 * cos(w.theta);
  }
  return w;
}

// controller
// PI on distance, P on heading, returns omega (+ = turn left)
float steerPI(WallData w, float dt)
{
  float eD = constrain(w.d - TARGET_CM, -ED_MAX, ED_MAX); // + = too far from wall
  float eTh = w.theta;                                    // + = nose pointing away

  integral += eD * dt;
  integral = constrain(integral, -I_MAX, I_MAX);

  // + = steer right, toward wall
  float u = KP_D * eD + KP_TH * eTh + KI_D * integral;
  u = constrain(u, -MAX_STEER, MAX_STEER);

  return -u;
}

// follow wall with PI, stop if an obstacle is directly ahead
void WALL_FOLLOW()
{
  if (frontClose >= CONFIRM)
  {
    integral = 0;
    stopMove();
    return;
  }
  unsigned long now = millis();
  if (now - lastControlMs < CONTROL_MS)
    return;
  float dt = (now - lastControlMs) / 1000.0;
  lastControlMs = now;
  if (dt > 0.2)
    dt = 0.2; // cap dt after a state change

  WallData wall = estimateWall(us);
  float omega;
  if (wall.valid)
  {
    lastTheta = wall.theta;
    omega = steerPI(wall, dt);
  }
  else
  {
    // wall lost, only correct if last heading was clearly off
    if (lastTheta > 0.1)
      omega = -RECOVER_STEER; // pointing away, turn right
    else if (lastTheta < -0.1)
      omega = RECOVER_STEER; // pointing at wall, turn left
    else
      omega = 0;
  }

  setMotors(WALL_SPEED - (int)omega, WALL_SPEED + (int)omega);
}

// follow the wall until something is directly ahead
void FOLLOW_UNTIL_FRONT(int half) //normal wallfollow func needs while loop for multile ticks
{
  integral = 0;
  lastTheta = 0;
  float t0 = millis();
  lastControlMs = millis();
  flushSonars(400);              // fresh data, clears stale frontClose
  
  while (true)
  {
    us = readUSData();
    if (frontClose >= CONFIRM)
      break;
    if (half && (lastControlMs - t0 > 4800)) {
      break;
    }

    WALL_FOLLOW();
  }
  stopMove();
  delay(200);
}

// turn left 90 and refresh sensors
void TURN_LEFT_90()
{
  turnLeft(TURN_MS);
  stopMove();
  delay(200);
  flushSonars(400);
  integral = 0;
  lastTheta = 0;
}

void SEARCH()
{ // spins 360 + wtv angle to closest point
  float minD = NO_ECHO;
  int steps = 0;
  int lsteps = -1;

  while (steps <= 27)
  {
    us = readUSData();
    
    if (us.front < minD)
    {
      minD = us.front;
      lsteps = steps;
    }
    turnLeft(100); 
    steps++;
  }
  for (int i = 0; i < lsteps; i++) {
    turnRight(100);
  }
  stopMove();
  delay(200);
  flushSonars(400);
}

void APPROACH()
{
  us = readUSData();

  while (us.front > 50)
  {
    SEARCH();
    if (frontClose != 1)
    {
      moveForward(200);
      delay(1500);
    }
  }
  // approach da wall
  while (frontClose < CONFIRM)
  {
    us = readUSData();
    moveForward(200);
  }
  stopMove();
  delay(200);

  // 90 deg turn to wallfollow
  turnLeft(TURN_MS);
  stopMove();
  delay(200);
  flushSonars(400);
  // reset integral and heading
  integral = 0;
  lastTheta = 0;
}
// wall follow until the front sonar sees the end wall, then ID the corner
void FINDCORNER()
{
  FOLLOW_UNTIL_FRONT(0);
  if (frontClose < CONFIRM)
    return;

  stopMove();
  delay(200);

  corner = (irBlack(frontIR) ? 2 : 0) + (irBlack(rightIR) ? 1 : 0); // 0 WW, 1 WB, 2 BW, 3 BB

  Serial.print("corner: ");
  Serial.println(corner);
  //front is first color, 2nd is side sensor
  //beep(corner + 1); // W/W = 1, W/B = 2, B/W = 3, B/B = 4 (beep times)
  state = 'p';
}
void WAYPOINT()
{
  // stand still 3 sec maybe beep
  stopMove();
  beep(2);
  delay(3000);
}

void NAVIGATE()
{
  us = readUSData();
  if (corner == 0)
  { // WW corner
    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);
    WAYPOINT();

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);
    WAYPOINT();

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);

    TURN_LEFT_90();
    delay(500);
    
    FOLLOW_UNTIL_FRONT(1);
    WAYPOINT();
    stopMove();
  }
  else if (corner == 1)
  { // WB corner
    TURN_LEFT_90();
    delay(500);
    FOLLOW_UNTIL_FRONT(1);
    WAYPOINT();

    FOLLOW_UNTIL_FRONT(0); // no turn before this, 

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);
    WAYPOINT();

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);
    WAYPOINT();
  }
  else if (corner == 2)
  { // BW corner
    WAYPOINT();

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);
    WAYPOINT();

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);

    TURN_LEFT_90();
    delay(500);
    FOLLOW_UNTIL_FRONT(1);
    WAYPOINT();
  }
  else if (corner == 3)
  { // BB corner
    WAYPOINT();

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);

    TURN_LEFT_90();
    delay(500);
    FOLLOW_UNTIL_FRONT(1);
    WAYPOINT();

    FOLLOW_UNTIL_FRONT(0); 

    TURN_LEFT_90();
    FOLLOW_UNTIL_FRONT(0);
    WAYPOINT();
  }
  stopMove();
}

// motor control
// speeds -255..255, positive = forward
void setMotors(int left, int right)
{
  left = constrain(left, -255, 255);
  right = constrain(right, -255, 255);

  if (right > 0)
    right = max(0, right - RIGHT_FWD_TRIM);
  if (left < 0)
    left = min(0, left + LEFT_BACK_TRIM);

  if (right >= 0)
  {
    analogWrite(A_1B, 0);
    analogWrite(A_1A, right);
  }
  else
  {
    analogWrite(A_1B, -right);
    analogWrite(A_1A, 0);
  }

  if (left >= 0)
  {
    analogWrite(B_1B, left);
    analogWrite(B_1A, 0);
  }
  else
  {
    analogWrite(B_1B, 0);
    analogWrite(B_1A, -left);
  }
}

void moveForward(int speed) { setMotors(speed, speed); }
// turns only set the motors, caller decides when to stop
void turnRight(int time)
{
  analogWrite(A_1B, FULL_SPEED);
  analogWrite(A_1A, 0);
  analogWrite(B_1B, FULL_SPEED);
  analogWrite(B_1A, 0);
  delay(time);
}

void turnLeft(int time)
{
  analogWrite(A_1B, 0);
  analogWrite(A_1A, FULL_SPEED);
  analogWrite(B_1B, 0);
  analogWrite(B_1A, FULL_SPEED);
  delay(time);
}

void stopMove()
{
  analogWrite(A_1B, 0);
  analogWrite(A_1A, 0);
  analogWrite(B_1B, 0);
  analogWrite(B_1A, 0);
}