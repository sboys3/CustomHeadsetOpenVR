#include "SocketServer.h"
#include "../Driver/DriverLog.h"

#include <thread>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <algorithm>

SocketServer::SocketServer(const std::string& socketName, const std::string& clientIdPrefix) :
	socketName(socketName),
	clientIdPrefix(clientIdPrefix){
}

// how long a single write to a client may block before that client is treated as stuck.
// bounds how long any broadcast can be held up by one client that has stopped reading.
static const uint32_t SOCKET_WRITE_TIMEOUT_MS = 500;

// aborts any pending I/O on a client that has been marked as stalled, so that its own client thread (blocked waiting for a message from it) notices immediately and tears the connection down. Without this a stalled client would stay connected, because nothing else is ever waiting on the dead connection.
static void KickStalledClient(SocketClient* client){
	#ifdef _WIN32
	// cancels the client thread's pending overlapped ReadFile
	CancelIoEx(client->handle, NULL);
	#else
	// makes the client thread's blocking read return, ending its read loop
	shutdown(client->fd, SHUT_RDWR);
	#endif
}

// write exactly length bytes, returns false if the connection was lost or the client stalled
static bool WriteAll(SocketClient* client, const char* buffer, size_t length){
	// once a client has been marked as stalled, fail every later write immediately so that a single misbehaving client cannot charge its timeout to every subsequent broadcast
	if(client->writeTimedOut){
		return false;
	}
	std::lock_guard<std::mutex> lock(client->writeLock);
	// the client has paused its output stream, so drop the message instead of filling a buffer
	if(client->outputPaused){
		return true;
	}
	size_t written = 0;
	while(written < length){
		#ifdef _WIN32
		// overlapped I/O is required because the client thread's blocking read and the broadcast thread's write happen concurrently on the same handle. A synchronous handle only allows one pending I/O at a time, which would deadlock.
		OVERLAPPED ov = {};
		ov.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
		BOOL ok = WriteFile(client->handle, buffer + written, (DWORD)(length - written), NULL, &ov);
		DWORD err = GetLastError();
		if(!ok){
			if(err == ERROR_IO_PENDING){
				DWORD transferred = 0;
				// bounded wait: a client whose buffer is full must not block the broadcasting  thread (and through it the accept loop and the config loader) indefinitely
				if(WaitForSingleObject(ov.hEvent, SOCKET_WRITE_TIMEOUT_MS) == WAIT_OBJECT_0){
					ok = GetOverlappedResult(client->handle, &ov, &transferred, FALSE) && transferred > 0;
				}else{
					// still pending, cancel it so the write is not left running on the handle once the connection is torn down, then drain the cancellation
					CancelIoEx(client->handle, &ov);
					DWORD discarded = 0;
					GetOverlappedResult(client->handle, &ov, &discarded, TRUE);
					DriverLog("SocketServer: write to %s timed out after %ums, marking it as stalled", client->id.c_str(), SOCKET_WRITE_TIMEOUT_MS);
					client->writeTimedOut = true;
					// wake the client's own read loop so the stalled connection is torn down
					KickStalledClient(client);
					ok = FALSE;
				}
			}
		}
		CloseHandle(ov.hEvent);
		if(!ok){
			return false;
		}
		// overlapped WriteFile completes the full requested length
		written = length;
		#else
		ssize_t chunk = write(client->fd, buffer + written, length - written);
		if(chunk == -1 && errno == EINTR){
			// interrupted by a signal before transferring anything, not a lost connection
			continue;
		}
		if(chunk == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)){
			// SO_SNDTIMEO expired, the client has stopped reading
			DriverLog("SocketServer: write to %s timed out after %ums, marking it as stalled", client->id.c_str(), SOCKET_WRITE_TIMEOUT_MS);
			client->writeTimedOut = true;
			// wake the client's own read loop so the stalled connection is torn down
			KickStalledClient(client);
			return false;
		}
		if(chunk <= 0){
			return false;
		}
		written += (size_t)chunk;
		#endif
	}
	return true;
}

// read exactly length bytes, returns false if the connection was lost or the stream errored
static bool ReadAll(SocketClient* client, char* buffer, size_t length){
	size_t readTotal = 0;
	while(readTotal < length){
		#ifdef _WIN32
		DWORD chunk = 0;
		OVERLAPPED ov = {};
		ov.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
		BOOL ok = ReadFile(client->handle, buffer + readTotal, (DWORD)(length - readTotal), NULL, &ov);
		DWORD err = GetLastError();
		if(ok){
			GetOverlappedResult(client->handle, &ov, &chunk, FALSE);
			ok = chunk > 0;
		}else if(err == ERROR_IO_PENDING){
			ok = WaitForSingleObject(ov.hEvent, INFINITE) == WAIT_OBJECT_0;
			if(ok) ok = GetOverlappedResult(client->handle, &ov, &chunk, FALSE) && chunk > 0;
		}
		CloseHandle(ov.hEvent);
		if(!ok){
			return false;
		}
		#else
		ssize_t chunk = read(client->fd, buffer + readTotal, length - readTotal);
		if(chunk == -1 && errno == EINTR){
			// interrupted by a signal before transferring anything, not a lost connection
			continue;
		}
		if(chunk <= 0){
			return false;
		}
		#endif
		readTotal += (size_t)chunk;
	}
	return true;
}

// send a message in the format [uint8 name size, name string, null, uint32 data size, data, null]
bool SocketServer::SendClientMessage(SocketClient* client, const std::string& name, const char* data, size_t dataSize){
	if(name.size() > 255){
		return false;
	}
	std::vector<char> buffer;
	buffer.reserve(1 + name.size() + 1 + 4 + dataSize + 1);
	buffer.push_back((char)(uint8_t)name.size());
	buffer.insert(buffer.end(), name.begin(), name.end());
	buffer.push_back(0);
	uint32_t dataSizeValue = (uint32_t)dataSize;
	buffer.push_back((char)(dataSizeValue & 0xFF));
	buffer.push_back((char)((dataSizeValue >> 8) & 0xFF));
	buffer.push_back((char)((dataSizeValue >> 16) & 0xFF));
	buffer.push_back((char)((dataSizeValue >> 24) & 0xFF));
	buffer.insert(buffer.end(), data, data + dataSize);
	buffer.push_back(0);
	return WriteAll(client, buffer.data(), buffer.size());
}

bool SocketServer::SendClientMessage(SocketClient* client, const std::string& name, const std::string& data){
	return SendClientMessage(client, name, data.data(), data.size());
}

void SocketServer::BroadcastMessage(const std::string& name, const char* data, size_t dataSize){
	std::lock_guard<std::mutex> lock(clientsLock);
	for(SocketClient* client : clients){
		SendClientMessage(client, name, data, dataSize);
	}
}

void SocketServer::BroadcastMessageTo(const std::string& name, const char* data, size_t dataSize, const std::function<bool(SocketClient*)>& shouldSend){
	std::lock_guard<std::mutex> lock(clientsLock);
	for(SocketClient* client : clients){
		if(shouldSend(client)){
			SendClientMessage(client, name, data, dataSize);
		}
	}
}

SocketClient* SocketServer::CreateClient(){
	SocketClient* client = new SocketClient();
	client->id = clientIdPrefix + "-" + std::to_string(++nextClientId);
	std::lock_guard<std::mutex> lock(clientsLock);
	clients.push_back(client);
	return client;
}

void SocketServer::ClientThread(SocketClient* client){
	// let the subclass send any initial state to the client
	OnClientConnected(client);
	
	bool connected = true;
	while(connected){
		// read message name
		uint8_t nameSize = 0;
		if(!ReadAll(client, (char*)&nameSize, 1)){
			break;
		}
		if(nameSize == 0){
			// invalid message, disconnect the client
			break;
		}
		std::string name(nameSize, '\0');
		if(!ReadAll(client, name.data(), nameSize)){
			break;
		}
		char nameNull = 0;
		if(!ReadAll(client, &nameNull, 1)){
			break;
		}
		// read message data
		uint32_t dataSize = 0;
		if(!ReadAll(client, (char*)&dataSize, 4)){
			break;
		}
		std::string data;
		if(dataSize > 0){
			// sanity limit on message size
			if(dataSize > 16 * 1024 * 1024){
				DriverLog("SocketServer %s: message from %s too large (%u bytes), disconnecting", socketName.c_str(), client->id.c_str(), dataSize);
				break;
			}
			data.resize(dataSize);
			if(!ReadAll(client, data.data(), dataSize)){
				break;
			}
		}
		char dataNull = 0;
		if(!ReadAll(client, &dataNull, 1)){
			break;
		}
		// built in commands handled by the base class, so every protocol gets them
		if(name == "PauseOutput"){
			client->outputPaused = true;
			DriverLog("SocketServer %s: %s paused its output stream", socketName.c_str(), client->id.c_str());
			continue;
		}
		if(name == "ResumeOutput"){
			client->outputPaused = false;
			DriverLog("SocketServer %s: %s resumed its output stream", socketName.c_str(), client->id.c_str());
			continue;
		}
		if(name == "Ping"){
			SendClientMessage(client, "Pong", "");
			continue;
		}
		connected = OnMessage(client, name, data);
	}
	
	// let the subclass clean up any per client state before the client is removed
	OnClientDisconnecting(client);
	
	// Unlink the client so no broadcast can pick it up again. Taking the client's write lock as well drains any write that was already running when it was unlinked.
	{
		std::lock_guard<std::mutex> lock(clientsLock);
		clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
		std::lock_guard<std::mutex> writeLock(client->writeLock);
	}
	
	#ifdef _WIN32
	DisconnectNamedPipe(client->handle);
	CloseHandle(client->handle);
	#else
	close(client->fd);
	#endif
	DriverLog("SocketServer %s: client disconnected %s", socketName.c_str(), client->id.c_str());
	delete client;
}

#ifdef _WIN32
void SocketServer::AcceptLoop(){
	while(true){
		// FILE_FLAG_OVERLAPPED is required so the client thread can have a read pending while the broadcast thread writes to the same handle. A synchronous handle only allows one pending I/O at a time, which deadlocks the two threads against each other.
		std::string pipeName = "\\\\.\\pipe\\" + socketName;
		HANDLE handle = CreateNamedPipeA(
			pipeName.c_str(),
			PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
			PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
			PIPE_UNLIMITED_INSTANCES,
			4096, 4096, 0, NULL);
		if(handle == INVALID_HANDLE_VALUE){
			DriverLog("SocketServer %s: failed to create named pipe: %d", socketName.c_str(), GetLastError());
			std::this_thread::sleep_for(std::chrono::seconds(1));
			continue;
		}
		// ConnectNamedPipe on an overlapped handle requires an OVERLAPPED struct
		OVERLAPPED connectOv = {};
		connectOv.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
		BOOL success = ConnectNamedPipe(handle, &connectOv);
		DWORD connectError = GetLastError();
		if(!success && connectError == ERROR_IO_PENDING){
			success = WaitForSingleObject(connectOv.hEvent, INFINITE) == WAIT_OBJECT_0;
			connectError = GetLastError();
		}
		CloseHandle(connectOv.hEvent);
		if(success || connectError == ERROR_PIPE_CONNECTED){
			SocketClient* client = CreateClient();
			DriverLog("SocketServer %s: client connected %s", socketName.c_str(), client->id.c_str());
			client->handle = handle;
			std::thread(&SocketServer::ClientThread, this, client).detach();
		}else{
			CloseHandle(handle);
		}
	}
}
#else
void SocketServer::AcceptLoop(){
	// put the socket in the XDG runtime directory, falling back to /tmp if it is not set
	char* runtimeDir = std::getenv("XDG_RUNTIME_DIR");
	std::string socketPath = (runtimeDir != nullptr && runtimeDir[0] != '\0' ? std::string(runtimeDir) : "/tmp") + "/" + socketName + ".sock";
	// remove any socket left over from a previous run
	unlink(socketPath.c_str());
	if(socketPath.size() >= sizeof(((struct sockaddr_un*)0)->sun_path)){
		DriverLog("SocketServer %s: socket path too long: %s", socketName.c_str(), socketPath.c_str());
		return;
	}
	int listenFd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(listenFd == -1){
		DriverLog("SocketServer %s: failed to create socket: %d", socketName.c_str(), errno);
		return;
	}
	struct sockaddr_un addr = {};
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, socketPath.c_str(), sizeof(addr.sun_path) - 1);
	if(bind(listenFd, (struct sockaddr*)&addr, sizeof(addr)) == -1){
		DriverLog("SocketServer %s: failed to bind socket %s: %d", socketName.c_str(), socketPath.c_str(), errno);
		close(listenFd);
		return;
	}
	if(listen(listenFd, 16) == -1){
		DriverLog("SocketServer %s: failed to listen on socket: %d", socketName.c_str(), errno);
		close(listenFd);
		return;
	}
	DriverLog("SocketServer %s: listening on %s", socketName.c_str(), socketPath.c_str());
	while(true){
		int clientFd = accept(listenFd, NULL, NULL);
		if(clientFd == -1){
			DriverLog("SocketServer %s: failed to accept client: %d", socketName.c_str(), errno);
			continue;
		}
		// bounds how long a write to this client may block, so that a client which stops reading cannot hold up a broadcast indefinitely.
		timeval sendTimeout = {};
		sendTimeout.tv_sec = SOCKET_WRITE_TIMEOUT_MS / 1000;
		sendTimeout.tv_usec = (SOCKET_WRITE_TIMEOUT_MS % 1000) * 1000;
		setsockopt(clientFd, SOL_SOCKET, SO_SNDTIMEO, &sendTimeout, sizeof(sendTimeout));
		SocketClient* client = CreateClient();
		DriverLog("SocketServer %s: client connected %s", socketName.c_str(), client->id.c_str());
		client->fd = clientFd;
		std::thread(&SocketServer::ClientThread, this, client).detach();
	}
}
#endif

void SocketServer::Start(){
	if(started){
		return;
	}
	started = true;
	try{
		std::thread acceptLoop(&SocketServer::AcceptLoop, this);
		acceptLoop.detach();
		OnStarted();
	}catch(const std::exception& e){
		DriverLog("SocketServer %s: failed to start: %s", socketName.c_str(), e.what());
	}
}
