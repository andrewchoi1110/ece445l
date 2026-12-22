/*
   Eclipse Paho MQTT-JS Utility
   by Elliot Williams for Hackaday article

   Hacked up by:  Mark McDermott for EE445L Lab 4E
   On:            5/29/23   
*/

// ---------------------------------------
// Global variables
//

var client      = null;
var hour   = "00";
var minute = "00";
var second = "00";
var ampm        = "";
var mode = 0;   // 0 = TIME, 1 = ALARM (or whatever your TM4C sends)

// TODO: update eid with your own.
var hostname = "10.5.64.250";
var port            = "9001";
var eid             = "rfa482"
var clientId        = "mqtt_ee445l_" + eid;

// Subscribe (from board_2_webpage)

var test 	= 	eid + "/test";
var hour_bd =   eid + "/b2w/hour"; 
var min_bd  =   eid + "/b2w/min";
var sec_bd  =   eid + "/b2w/sec"; 
var mode_bd =   eid + "/b2w/mode"   

// Publish (from webpage_2_board) 
 
var w2b   =  eid + "/w2b";

// -----------------------------------------------------------------------
// This is called after the webpage is completely loaded
// It is the main entry point into the JS code

function connect() {
  const url = 'ws://' + hostname + ':' + port;

  const options = {
  clean: true,
  connectTimeout: 4000,
  clientId: "web_" + eid + "_" + Math.floor(Math.random() * 1000000),
  // username/password blank is fine
};

  client = mqtt.connect(url, options);

  client.on('connect', function () { onConnect(); });

  client.on('message', function (topic, payload) {
    onMessageArrived(topic, payload);
  });

  client.on('error', function (err) {
    console.log("MQTT error:", err);
  });
}

function onConnect() {
  console.log("Client Connected.");

  client.subscribe(hour_bd);
  client.subscribe(min_bd);
  client.subscribe(sec_bd);
  client.subscribe(mode_bd);

  console.log("Subscribed to:", hour_bd, min_bd, sec_bd, mode_bd);
}

function onMessageArrived(topic, message) {
  const s = String(message).trim();
  const v = parseInt(s, 10);
  if (Number.isNaN(v)) return;

  if (topic === hour_bd) {
    hour = update(v);
  } else if (topic === min_bd) {
    minute = update(v);
  } else if (topic === sec_bd) {
    second = update(v);
  } else if (topic === mode_bd) {
    mode = v; // 0=time-setting? 1=alarm-setting? (whatever TM4C sends)
  }

  const modeEl = document.getElementById("board-mode");
  if (modeEl) {
    modeEl.innerText = (mode === 1) ? "MODE: ALARM" : "MODE: TIME";
  }
}

// -----------------------------------------------------------------------
// Provides the button logic that toggles the mode
// Triggered by pressing the HTML button "12/24"
//
function toggleMode() {
	var payload = "1";
	console.log("Publishing ", payload, " to ", w2b);
	client.publish(w2b, payload);
}
function toggle_mode() {   // if your HTML uses toggle_mode()
	toggleMode();
}

// +hour
function inc_hour() {
	var payload = "2";
	console.log("Publishing ", payload, " to ", w2b);
	client.publish(w2b, payload);
}

// +minute
function inc_min() {
	var payload = "3";
	console.log("Publishing ", payload, " to ", w2b);
	client.publish(w2b, payload);
}

// arm/disarm
function arm_disarm() {
	var payload = "4";
	console.log("Publishing ", payload, " to ", w2b);
	client.publish(w2b, payload);
}

// stop alarm
function stop_alarm() {
	var payload = "5";
	console.log("Publishing ", payload, " to ", w2b);
	client.publish(w2b, payload);
}

// toggle background
function toggle_bg() {
	var payload = "6";
	console.log("Publishing ", payload, " to ", w2b);
	client.publish(w2b, payload);
}

// //////////////////////////////////////////////////////////////////////////
//
//  ADD MORE FUNCTIONS HERE
//
// //////////////////////////////////////////////////////////////////////////


// -----------------------------------------------------------------------
// This function appends AM or PM to the time when not in 24 hour mode
//
function Board_Time() {
  document.getElementById("board-clock").innerText =
    hour + " : " + minute + " : " + second;

  setTimeout(Board_Time, 1000);
}

function update(t) {
	if (t < 10) {
		return "0" + t;
	}
	else {
		return t;
	}
}

Board_Time();