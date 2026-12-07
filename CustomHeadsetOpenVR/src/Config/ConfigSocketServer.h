#pragma once
#include <string>

// Server that allows external applications to interact with the driver config in real time.
// On Windows this is a named pipe called \\.\pipe\CustomHeadset, on Linux a unix socket
// called CustomHeadset.sock in the XDG_RUNTIME_DIR (falling back to /tmp if unset).
// Messages are formatted as [uint8 name size, name string, null, uint32 data size (little endian), data, null]
// Events are sent to clients immediately on connection with the current state and resent whenever the state changes:
//   IsCustomHeadsetEnabled: single byte value 1
//   IsRunningHeadset: single byte value 1 if a headset is connected that is not run by another driver, 0 otherwise
//   HeadsetType: uint32 little endian connected headset type id
// Override events are only sent to clients that opted in by sending the ReceiveOverrides command:
//   OverrideSet: json object of the override with an "overrideId" field, sent when an override is added or replaced
//   OverrideRemoved: json object {"overrideId": ...}, sent when an override is removed
// Commands that clients can send:
//   ConfigOverride: json string that is merged on top of the config, unapplied when the client disconnects. An empty string unsets the client's override.
//   Reset: reverts the client the same way disconnecting would, without disconnecting the client: unsets its config override and stops sending it override events
//   ReceiveOverrides: opt in to receive Override/OverrideRemoved events, all existing overrides are dumped immediately
//   Ping: responded to with Pong
class ConfigSocketServer{
public:
	// start the server (does nothing if already started)
	void Start();
	bool started = false;
	// signal the event monitor thread to broadcast the state events (IsRunningHeadset, HeadsetType) to all connected clients, but only for the values that have changed since the last broadcast.
	void BroadcastStateEvents();
	// broadcast an override event (Override or OverrideRemoved) to all clients that opted in via ReceiveOverrides. eventJson is the json payload and must contain an "overrideId" field.
	void BroadcastOverrideEvent(const std::string& eventName, const std::string& eventJson);
};

// global config socket server object
extern ConfigSocketServer configSocketServer;
