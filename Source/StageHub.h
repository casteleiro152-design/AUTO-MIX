#pragma once

#include <JuceHeader.h>
#include <mutex>
#include <vector>
#include <atomic>

struct StageNodeState
{
    uint64_t id = 0;
    juce::String trackName { "Track" };
    bool isMasterHub = false;

    int styleIndex = 0;
    int instrumentIndex = 0;
    float pan = 0.0f;
    float fader = 0.0f;
    float reverb = 20.0f;
    float eqLow = 0.0f;
    float eqMid = 0.0f;
    float eqHigh = 0.0f;
    bool mute = false;

    // Pending remote write from Master Hub -> Track Node
    bool hasPendingRemote = false;
    int remoteStyleIndex = 0;
    int remoteInstrumentIndex = 0;
    float remotePan = 0.0f;
    float remoteFader = 0.0f;
    float remoteReverb = 20.0f;
    float remoteEqLow = 0.0f;
    float remoteEqMid = 0.0f;
    float remoteEqHigh = 0.0f;
    bool remoteMute = false;
};

class StageHub
{
public:
    static StageHub& getInstance()
    {
        static StageHub instance;
        return instance;
    }

    uint64_t registerNode(const juce::String& initialName)
    {
        std::lock_guard<std::mutex> lock(mtx);
        uint64_t newId = nextId.fetch_add(1, std::memory_order_relaxed);
        StageNodeState state;
        state.id = newId;
        state.trackName = initialName.isNotEmpty() ? initialName : ("Track " + juce::String(newId));
        nodes.push_back(state);
        return newId;
    }

    void unregisterNode(uint64_t nodeId)
    {
        std::lock_guard<std::mutex> lock(mtx);
        nodes.erase(std::remove_if(nodes.begin(), nodes.end(),
            [nodeId](const StageNodeState& n) { return n.id == nodeId; }), nodes.end());
    }

    void updateNodeFromProcessor(uint64_t nodeId,
                                 const juce::String& trackName,
                                 bool isMasterHub,
                                 int styleIdx,
                                 int instIdx,
                                 float pan,
                                 float fader,
                                 float reverb,
                                 float eqLow,
                                 float eqMid,
                                 float eqHigh,
                                 bool mute)
    {
        std::lock_guard<std::mutex> lock(mtx);
        for (auto& n : nodes)
        {
            if (n.id == nodeId)
            {
                if (trackName.isNotEmpty())
                    n.trackName = trackName;
                n.isMasterHub = isMasterHub;
                if (!n.hasPendingRemote)
                {
                    n.styleIndex = styleIdx;
                    n.instrumentIndex = instIdx;
                    n.pan = pan;
                    n.fader = fader;
                    n.reverb = reverb;
                    n.eqLow = eqLow;
                    n.eqMid = eqMid;
                    n.eqHigh = eqHigh;
                    n.mute = mute;
                }
                return;
            }
        }
    }

    bool consumePendingRemote(uint64_t nodeId, StageNodeState& outRemote)
    {
        std::lock_guard<std::mutex> lock(mtx);
        for (auto& n : nodes)
        {
            if (n.id == nodeId && n.hasPendingRemote)
            {
                n.styleIndex = n.remoteStyleIndex;
                n.instrumentIndex = n.remoteInstrumentIndex;
                n.pan = n.remotePan;
                n.fader = n.remoteFader;
                n.reverb = n.remoteReverb;
                n.eqLow = n.remoteEqLow;
                n.eqMid = n.remoteEqMid;
                n.eqHigh = n.remoteEqHigh;
                n.mute = n.remoteMute;
                n.hasPendingRemote = false;
                outRemote = n;
                return true;
            }
        }
        return false;
    }

    void sendRemoteUpdate(uint64_t targetNodeId,
                          int styleIdx,
                          int instIdx,
                          float pan,
                          float fader,
                          float reverb,
                          float eqLow,
                          float eqMid,
                          float eqHigh,
                          bool mute)
    {
        std::lock_guard<std::mutex> lock(mtx);
        for (auto& n : nodes)
        {
            if (n.id == targetNodeId)
            {
                n.remoteStyleIndex = styleIdx;
                n.remoteInstrumentIndex = instIdx;
                n.remotePan = pan;
                n.remoteFader = fader;
                n.remoteReverb = reverb;
                n.remoteEqLow = eqLow;
                n.remoteEqMid = eqMid;
                n.remoteEqHigh = eqHigh;
                n.remoteMute = mute;
                n.hasPendingRemote = true;
                // Mirror immediately so Master Hub UI feels instantaneous
                n.styleIndex = styleIdx;
                n.instrumentIndex = instIdx;
                n.pan = pan;
                n.fader = fader;
                n.reverb = reverb;
                n.eqLow = eqLow;
                n.eqMid = eqMid;
                n.eqHigh = eqHigh;
                n.mute = mute;
                return;
            }
        }
    }

    std::vector<StageNodeState> getTrackNodesSnapshot() const
    {
        std::lock_guard<std::mutex> lock(mtx);
        std::vector<StageNodeState> result;
        for (const auto& n : nodes)
        {
            if (!n.isMasterHub)
                result.push_back(n);
        }
        return result;
    }

    bool getNodeById(uint64_t targetId, StageNodeState& outNode) const
    {
        std::lock_guard<std::mutex> lock(mtx);
        for (const auto& n : nodes)
        {
            if (n.id == targetId)
            {
                outNode = n;
                return true;
            }
        }
        return false;
    }

    int getConnectedTrackCount() const
    {
        std::lock_guard<std::mutex> lock(mtx);
        int count = 0;
        for (const auto& n : nodes)
            if (!n.isMasterHub) ++count;
        return count;
    }

    static int detectInstrumentFromName(const juce::String& name)
    {
        auto lower = name.toLowerCase();
        if (lower.contains("coro") || lower.contains("bgv") || lower.contains("harmon")) return 1;
        if (lower.contains("voz") || lower.contains("vox") || lower.contains("vocal") || lower.contains("lead")) return 0;
        if (lower.contains("solo") && (lower.contains("gtr") || lower.contains("guit"))) return 2;
        if (lower.contains("gtr") || lower.contains("guit") || lower.contains("acust")) return 3;
        if (lower.contains("bajo") || lower.contains("bass")) return 4;
        if (lower.contains("kick") || lower.contains("bombo") || lower.contains("bateria") || lower.contains("drum")) return 5;
        if (lower.contains("snare") || lower.contains("tarola") || lower.contains("caja")) return 6;
        if (lower.contains("perc") || lower.contains("chime") || lower.contains("bell") || lower.contains("conga") || lower.contains("shaker")) return 7;
        if (lower.contains("tecla") || lower.contains("piano") || lower.contains("key") || lower.contains("synth") || lower.contains("organ")) return 8;
        if (lower.contains("cuerda") || lower.contains("violin") || lower.contains("string") || lower.contains("viento") || lower.contains("brass") || lower.contains("pad")) return 9;
        return 0;
    }

private:
    StageHub() = default;
    mutable std::mutex mtx;
    std::vector<StageNodeState> nodes;
    std::atomic<uint64_t> nextId { 1 };
};
