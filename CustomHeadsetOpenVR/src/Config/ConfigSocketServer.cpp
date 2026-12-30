#include "ConfigSocketServer.h"
#include "SocketServer.h"
#include "ConfigLoader.h"
#include "../Driver/DriverLog.h"
#include "nlohmann/json.hpp"

#include <string>
#include <vector>
#include <set>
#include <map>
#include <thread>
#include <mutex>
#include <chrono>
#include <condition_variable>
#include <cstring>

// whether the driver is running a headset itself (not a headset run by another driver and not none)
static uint8_t GetIsRunningHeadset(){
	Config::HeadsetType type = driverConfigLoader.info.connectedHeadset;
	return (!Config::IsOtherHeadset(type) && type != Config::HeadsetType::None) ? 1 : 0;
}

static uint32_t GetHeadsetType(){
	return (uint32_t)driverConfigLoader.info.connectedHeadset;
}

// SocketServer subclass that implements the driver config protocol. This is the real implementation of the config socket server and is kept private to this file, the public ConfigSocketServer simply proxies to the single instance of this class.
class ConfigSocketImpl : public SocketServer{
public:
	ConfigSocketImpl() : SocketServer("CustomHeadset", "pipe"){}
	
	
	// broadcast the state events (IsRunningHeadset, HeadsetType) to all connected clients, but only for the values that have changed since the last broadcast. IsCustomHeadsetEnabled is a constant (always 1) so it is only ever sent on connection, not here.
	void BroadcastStateEventsIfChanged(){
		std::lock_guard<std::mutex> lock(stateEventsLock);
		uint8_t isRunningHeadset = GetIsRunningHeadset();
		if(isRunningHeadset != lastIsRunningHeadset){
			lastIsRunningHeadset = isRunningHeadset;
			BroadcastMessage("IsRunningHeadset", (const char*)&isRunningHeadset, 1);
		}
		uint32_t headsetType = GetHeadsetType();
		if(headsetType != lastHeadsetType){
			lastHeadsetType = headsetType;
			BroadcastMessage("HeadsetType", (const char*)&headsetType, 4);
		}
	}
	
	// broadcast an override event (OverrideSet or OverrideRemoved) to all clients that opted in via the ReceiveOverrides command. eventJson must contain an "overrideId" field.
	void BroadcastOverrideEvent(const std::string& eventName, const std::string& eventJson){
		std::lock_guard<std::mutex> lock(overrideClientsLock);
		BroadcastMessageTo(eventName, eventJson.data(), eventJson.size(), [this](SocketClient* client){
			return overrideClients.find(client) != overrideClients.end();
		});
	}
	
protected:
	// send the current state of all events to a newly connected client
	void OnClientConnected(SocketClient* client) override{
		uint8_t enabled = 1;
		SendClientMessage(client, "IsCustomHeadsetEnabled", (const char*)&enabled, 1);
		uint8_t isRunningHeadset = GetIsRunningHeadset();
		SendClientMessage(client, "IsRunningHeadset", (const char*)&isRunningHeadset, 1);
		uint32_t headsetType = GetHeadsetType();
		SendClientMessage(client, "HeadsetType", (const char*)&headsetType, 4);
		SendClientMessage(client, "ConfigFolder", driverConfigLoader.GetConfigFolder());
	}
	
	// handle one received message, returns false if the client should be disconnected
	bool OnMessage(SocketClient* client, const std::string& name, const std::string& data) override{
		DriverLog("ConfigSocketServer: handling socket message %s", name.c_str());
		if(name == "ConfigOverride"){
			if(data.empty()){
				// a blank override unsets the client's override
				driverConfigLoader.RemoveConfigOverride(client->id);
			}else{
				driverConfigLoader.SetConfigOverride(client->id, data);
			}
			return true;
		}
		if(name == "Reset"){
			DriverLog("ConfigSocketServer: reset from %s", client->id.c_str());
			RevertClient(client);
			return true;
		}
		if(name == "ReceiveOverrides"){
			// opt this client in to receive OverrideSet/OverrideRemoved events, then dump all existing overrides
			{
				std::lock_guard<std::mutex> lock(overrideClientsLock);
				overrideClients.insert(client);
			}
			DriverLog("ConfigSocketServer: %s opted in to receive overrides", client->id.c_str());
			std::lock_guard<std::mutex> lock(driverConfigLoader.configOverridesLock);
			for(auto& overridePair : driverConfigLoader.configOverrides){
				if(overridePair.second == nullptr){
					continue;
				}
				nlohmann::json eventJson = *static_cast<nlohmann::json*>(overridePair.second);
				eventJson["overrideId"] = overridePair.first;
				std::string eventJsonString = eventJson.dump();
				SendClientMessage(client, "OverrideSet", eventJsonString);
			}
			return true;
		}
		DriverLog("ConfigSocketServer: unknown message from %s: %s", client->id.c_str(), name.c_str());
		return true;
	}
	
	// revert the disconnecting client
	void OnClientDisconnecting(SocketClient* client) override{
		RevertClient(client);
	}
	
	// seed the last broadcast state so only real changes are sent by the state event monitor
	void OnStarted() override{
		std::lock_guard<std::mutex> lock(stateEventsLock);
		lastIsRunningHeadset = GetIsRunningHeadset();
		lastHeadsetType = GetHeadsetType();
	}
	
private:
	// revert the client the same way disconnecting would: stop sending it override events and remove its config override
	void RevertClient(SocketClient* client){
		{
			std::lock_guard<std::mutex> lock(overrideClientsLock);
			overrideClients.erase(client);
		}
		driverConfigLoader.RemoveConfigOverride(client->id);
	}
	
	// clients that opted in to receive override events via the ReceiveOverrides command
	std::set<SocketClient*> overrideClients;
	std::mutex overrideClientsLock;
	
	// last state broadcast to clients, used to detect changes
	uint8_t lastIsRunningHeadset = 0;
	uint32_t lastHeadsetType = 0;
	// protects the last state values above, which are written by the state event monitor thread and seeded when the server starts
	std::mutex stateEventsLock;
	
	
	
};

// the single config socket server implementation that the public ConfigSocketServer proxies to
static ConfigSocketImpl configSocketImpl = {};

// ---------------------------------------------------------------------------
// packed foveation socket server
//

// the value type of a packed foveation config option
enum class PackedFoveationValueType{
	Bool,
	Int,
	Double,
};

// one packed foveation config option. the event name is the custom shader config
// option without the packedFoveation prefix.
struct PackedFoveationOption{
	const char* name;
	const char* configKey; // the key in the customShader config object
	PackedFoveationValueType type;
};
static const PackedFoveationOption packedFoveationOptions[] = {
	{"CenterSizeX", "packedFoveationCenterSizeX", PackedFoveationValueType::Double},
	{"CenterSizeY", "packedFoveationCenterSizeY", PackedFoveationValueType::Double},
	{"FovX", "packedFoveationFovX", PackedFoveationValueType::Double},
	{"FovY", "packedFoveationFovY", PackedFoveationValueType::Double},
	{"Centered", "packedFoveationCentered", PackedFoveationValueType::Bool},
	{"GridCount", "packedFoveationGridCount", PackedFoveationValueType::Int},
	{"CellPadding", "packedFoveationCellPadding", PackedFoveationValueType::Double},
	{"FoveaPadding", "packedFoveationFoveaPadding", PackedFoveationValueType::Double},
	{"DataThreshold", "packedFoveationDataThreshold", PackedFoveationValueType::Double},
	{"FoveaTransition", "packedFoveationFoveaTransition", PackedFoveationValueType::Double},
	{"DataPixelSize", "packedFoveationDataPixelSize", PackedFoveationValueType::Int},
	{"DisableForInvalidData", "packedFoveationDisableForInvalidData", PackedFoveationValueType::Bool},
	{"Enable", "enablePackedFoveation", PackedFoveationValueType::Bool},
};

static const PackedFoveationOption* FindPackedFoveationOption(const std::string& name){
	for(const PackedFoveationOption& option : packedFoveationOptions){
		if(name == option.name){
			return &option;
		}
	}
	return nullptr;
}

// the PackedFoveationSupport event payload, all option event names joined by |
static std::string BuildPackedFoveationSupport(){
	std::string support;
	for(const PackedFoveationOption& option : packedFoveationOptions){
		if(!support.empty()){
			support += "|";
		}
		support += option.name;
	}
	return support;
}

// pack a bool as the single byte used in events
static std::string PackPackedFoveationBool(bool value){
	char byte = value ? 1 : 0;
	return std::string(&byte, 1);
}

// pack a little endian integer of the given byte width
static std::string PackPackedFoveationInt(uint64_t value, size_t byteCount){
	std::string bytes(byteCount, '\0');
	for(size_t i = 0; i < byteCount; i++){
		bytes[i] = (char)((value >> (8 * i)) & 0xFF);
	}
	return bytes;
}

// pack a double as 8 little endian bytes
static std::string PackPackedFoveationDouble(double value){
	uint64_t bits = 0;
	std::memcpy(&bits, &value, sizeof(bits));
	return PackPackedFoveationInt(bits, sizeof(bits));
}

// read a little endian integer from the raw event bytes
static uint64_t UnpackPackedFoveationInt(const std::string& data){
	uint64_t value = 0;
	for(size_t i = 0; i < data.size() && i < 8; i++){
		value |= (uint64_t)(uint8_t)data[i] << (8 * i);
	}
	return value;
}

// the current value of a packed foveation option from the active config, encoded as the raw bytes used in events: bools as a single byte, ints as 4 little endian bytes and doubles as 8 little endian bytes
static std::string GetPackedFoveationValue(const PackedFoveationOption& option){
	const CustomShaderConfig& shader = driverConfig.customShader;
	std::string key = option.configKey;
	if(key == "packedFoveationCenterSizeX") return PackPackedFoveationDouble(shader.packedFoveationCenterSizeX);
	if(key == "packedFoveationCenterSizeY") return PackPackedFoveationDouble(shader.packedFoveationCenterSizeY);
	if(key == "packedFoveationFovX") return PackPackedFoveationDouble(shader.packedFoveationFovX);
	if(key == "packedFoveationFovY") return PackPackedFoveationDouble(shader.packedFoveationFovY);
	if(key == "packedFoveationCentered") return PackPackedFoveationBool(shader.packedFoveationCentered);
	if(key == "packedFoveationGridCount") return PackPackedFoveationInt((uint32_t)shader.packedFoveationGridCount, 4);
	if(key == "packedFoveationCellPadding") return PackPackedFoveationDouble(shader.packedFoveationCellPadding);
	if(key == "packedFoveationFoveaPadding") return PackPackedFoveationDouble(shader.packedFoveationFoveaPadding);
	if(key == "packedFoveationDataThreshold") return PackPackedFoveationDouble(shader.packedFoveationDataThreshold);
	if(key == "packedFoveationFoveaTransition") return PackPackedFoveationDouble(shader.packedFoveationFoveaTransition);
	if(key == "packedFoveationDataPixelSize") return PackPackedFoveationInt((uint32_t)shader.packedFoveationDataPixelSize, 4);
	if(key == "packedFoveationDisableForInvalidData") return PackPackedFoveationBool(shader.packedFoveationDisableForInvalidData);
	if(key == "enablePackedFoveation") return PackPackedFoveationBool(shader.enablePackedFoveation);
	return "";
}

// parse a binary value written by a client into a json value for the config, returns null on failure
static nlohmann::json ParsePackedFoveationValue(const PackedFoveationOption& option, const std::string& data){
	switch(option.type){
	case PackedFoveationValueType::Bool:
		if(data.size() != 1){
			return nullptr;
		}
		return data[0] != 0;
	case PackedFoveationValueType::Int:
		if(data.size() != 4){
			return nullptr;
		}
		return (int)(int32_t)UnpackPackedFoveationInt(data);
	case PackedFoveationValueType::Double:
		if(data.size() != 8){
			return nullptr;
		}
		{
			uint64_t bits = UnpackPackedFoveationInt(data);
			double value = 0;
			std::memcpy(&value, &bits, sizeof(value));
			return value;
		}
	}
	return nullptr;
}

// SocketServer subclass for controlling packed foveation. On connection the client is sent a PackedFoveationSupport event listing the supported option events joined by |, followed by the current value of every option. Values are binary: bools are a single byte, ints are 4 little endian bytes and doubles are 8 little endian bytes. Writing an option event applies the value as a customShader config override for that client. Whenever any of the values change, including from applying overrides, the new value is sent back out to all clients. Reset or disconnecting removes the client's override, reverting the values to the base config and effectively disabling packed foveation.
class PackedFoveationSocketImpl : public SocketServer{
public:
	PackedFoveationSocketImpl() : SocketServer("PackedFoveation", "foveation"){}
	
	// broadcast the packed foveation option events to all connected clients, but only for the values that have changed since the last broadcast.
	void BroadcastValuesIfChanged(){
		std::lock_guard<std::mutex> lock(valuesLock);
		for(const PackedFoveationOption& option : packedFoveationOptions){
			std::string value = GetPackedFoveationValue(option);
			if(value != lastValues[option.name]){
				lastValues[option.name] = value;
				BroadcastMessage(option.name, value.data(), value.size());
			}
		}
	}
	
protected:
	// send the supported options and the current value of every option to a new client
	void OnClientConnected(SocketClient* client) override{
		static std::string support = BuildPackedFoveationSupport();
		SendClientMessage(client, "PackedFoveationSupport", support);
		for(const PackedFoveationOption& option : packedFoveationOptions){
			std::string value = GetPackedFoveationValue(option);
			SendClientMessage(client, option.name, value);
		}
	}
	
	// handle one received message, returns false if the client should be disconnected
	bool OnMessage(SocketClient* client, const std::string& name, const std::string& data) override{
		if(name == "Reset"){
			DriverLog("PackedFoveationSocketServer: reset from %s", client->id.c_str());
			// removing the override reverts the config and broadcasts the reverted values
			RevertClient(client);
			return true;
		}
		const PackedFoveationOption* option = FindPackedFoveationOption(name);
		if(option == nullptr){
			DriverLog("PackedFoveationSocketServer: unknown message from %s: %s", client->id.c_str(), name.c_str());
			return true;
		}
		nlohmann::json value = ParsePackedFoveationValue(*option, data);
		if(value.is_null()){
			DriverLog("PackedFoveationSocketServer: invalid value for %s from %s (%u bytes)", name.c_str(), client->id.c_str(), (uint32_t)data.size());
			return true;
		}
		// merge the value into this client's customShader override. only values explicitly
		// written by the client are included so the override only applies those.
		std::string overrideJson;
		{
			std::lock_guard<std::mutex> lock(valuesLock);
			nlohmann::ordered_json& shaderOverride = clientOverrides[client];
			shaderOverride[option->configKey] = value;
			nlohmann::ordered_json configOverride = {{"customShader", shaderOverride}};
			overrideJson = configOverride.dump();
		}
		// applying the override reloads the config, which broadcasts the new values back out
		driverConfigLoader.SetConfigOverride(client->id, overrideJson);
		return true;
	}
	
	// revert the disconnecting client
	void OnClientDisconnecting(SocketClient* client) override{
		RevertClient(client);
	}
	
	// seed the last sent values so only real changes are broadcast
	void OnStarted() override{
		std::lock_guard<std::mutex> lock(valuesLock);
		for(const PackedFoveationOption& option : packedFoveationOptions){
			lastValues[option.name] = GetPackedFoveationValue(option);
		}
	}
	
private:
	// revert the client the same way disconnecting would: remove its per-client override values and its config override, reverting the values to the base config
	void RevertClient(SocketClient* client){
		{
			std::lock_guard<std::mutex> lock(valuesLock);
			clientOverrides.erase(client);
		}
		driverConfigLoader.RemoveConfigOverride(client->id);
	}
	
	// per client customShader override containing only the values the client has explicitly written
	std::map<SocketClient*, nlohmann::ordered_json> clientOverrides;
	// the last value sent for each option event, used to detect changes
	std::map<std::string, std::string> lastValues;
	// protects the maps above, which are accessed from the client threads and the config loader threads
	std::mutex valuesLock;
};

// the single packed foveation socket server instance
static PackedFoveationSocketImpl packedFoveationSocketImpl = {};

// event used to wake the state event monitor thread early. the config loader signals it when the  config is reloaded or info is written so changed state events are sent immediately instead of waiting for the next poll, without blocking the calling thread on socket writes.
static std::mutex stateEventLock;
static std::condition_variable stateEventCondition;
static bool stateEventSignaled = false;

// periodically check the state of the events and broadcast any changes. waits on the state event
// with a timeout of the poll interval so it can also be triggered on demand.
static void StateEventMonitorThread(){
	while(true){
		{
			std::unique_lock<std::mutex> lock(stateEventLock);
			stateEventCondition.wait_for(lock, std::chrono::milliseconds(250), []{ return stateEventSignaled; });
			stateEventSignaled = false;
		}
		configSocketImpl.BroadcastStateEventsIfChanged();
		packedFoveationSocketImpl.BroadcastValuesIfChanged();
	}
}

void ConfigSocketServer::Start(){
	if(started){
		return;
	}
	started = true;
	configSocketImpl.Start();
	packedFoveationSocketImpl.Start();
	std::thread eventMonitor(StateEventMonitorThread);
	eventMonitor.detach();
}

void ConfigSocketServer::BroadcastStateEvents(){
	// wake the state event monitor thread so it broadcasts any changed events immediately
	std::lock_guard<std::mutex> lock(stateEventLock);
	stateEventSignaled = true;
	stateEventCondition.notify_one();
}

void ConfigSocketServer::BroadcastOverrideEvent(const std::string& eventName, const std::string& eventJson){
	configSocketImpl.BroadcastOverrideEvent(eventName, eventJson);
}

ConfigSocketServer configSocketServer = {};
