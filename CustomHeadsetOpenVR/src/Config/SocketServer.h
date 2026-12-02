#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <functional>

#ifdef _WIN32
#include <Windows.h>
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>
#endif

// a single client connected to a SocketServer
struct SocketClient{
	std::string id;
	// serializes writes to the connection, since the client thread and broadcast threads both write
	std::mutex writeLock;
	// set once a write to this client has timed out because it stopped reading. Writes then
	// fail fast instead of paying the timeout again on every broadcast.
	std::atomic<bool> writeTimedOut = false;
	// set by the PauseOutput command and cleared by ResumeOutput. While set, writes are
	// silently dropped (reported as successful) so that a client which does not want events
	// does not have to run a read loop to keep the broadcasting thread unblocked.
	std::atomic<bool> outputPaused = false;
	#ifdef _WIN32
	HANDLE handle = INVALID_HANDLE_VALUE;
	#else
	int fd = -1;
	#endif
};

// Generic socket server that accepts client connections and reads framed messages from them.
// On Windows each server is a named pipe called \\.\pipe\<socketName>, on Linux a unix socket
// called <socketName>.sock in the XDG_RUNTIME_DIR (falling back to /tmp if it is not set).
// Messages are formatted as [uint8 name size, name string, null, uint32 data size (little endian), data, null]
// The base class handles accepting connections, the message framing and the client lifecycle.
// Subclasses define the protocol by overriding the On* hooks and by sending events and
// responses with the SendClientMessage/BroadcastMessage functions.
// Two commands are handled by the base class for every protocol and never reach OnMessage:
//   PauseOutput  - stop sending events to this client, dropping them instead of writing them
//   ResumeOutput - start sending events to this client again
// Pausing lets a client that only sends commands, and does not want events, skip implementing a
// read loop: without it the event stream would fill the pipe buffer and every write to that
// client would then stall for the full write timeout before being dropped.
class SocketServer{
public:
	SocketServer(const std::string& socketName, const std::string& clientIdPrefix);
	virtual ~SocketServer() = default;
	// start the accept loop in a background thread (does nothing if already started)
	void Start();
	bool started = false;

protected:
	// called on the client's thread right after it connects, before the message read loop.
	// send any initial state events to the client here.
	virtual void OnClientConnected(SocketClient* client){}
	// called on the client's thread for each complete message received.
	// return false to disconnect the client.
	virtual bool OnMessage(SocketClient* client, const std::string& name, const std::string& data){ return true; }
	// called on the client's thread when it disconnects, before it is removed from the client list. clean up any per client state here.
	virtual void OnClientDisconnecting(SocketClient* client){}
	// called after the accept loop thread has been started. start any additional threads here.
	virtual void OnStarted(){}

	// send a message to a single client, returns false if the connection was lost
	bool SendClientMessage(SocketClient* client, const std::string& name, const char* data, size_t dataSize);
	bool SendClientMessage(SocketClient* client, const std::string& name, const std::string& data);
	// send a message to all connected clients
	void BroadcastMessage(const std::string& name, const char* data, size_t dataSize);
	// send a message to all connected clients for which shouldSend returns true
	void BroadcastMessageTo(const std::string& name, const char* data, size_t dataSize, const std::function<bool(SocketClient*)>& shouldSend);

private:
	// accepts connections until the process exits, spawning a client thread for each one
	void AcceptLoop();
	// reads framed messages from a client until it disconnects, then cleans it up
	void ClientThread(SocketClient* client);
	// creates a client with a new id and adds it to the client list
	SocketClient* CreateClient();

	std::string socketName;
	std::string clientIdPrefix;
	// all currently connected clients
	std::vector<SocketClient*> clients;
	std::mutex clientsLock;
	std::atomic<uint64_t> nextClientId = 0;
};
