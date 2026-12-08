// SPDX-License-Identifier: BSD-2-Clause
// One-way native command lifecycle; failures never become completed work.
#pragma once
#include <stdint.h>
namespace SweetMetal {
enum class QueueStatus:uint32_t {Created,Enqueued,Committed,Scheduled,Completed,Error};
struct QueueState {
    QueueStatus status=QueueStatus::Created;bool encoderOpen=false,invalid=false;
    bool beginEncoder(){if(status!=QueueStatus::Created || encoderOpen || invalid)return false;encoderOpen=true;return true;}
    bool endEncoder(){if(!encoderOpen || status!=QueueStatus::Created)return false;encoderOpen=false;return true;}
    bool enqueue(){if(status!=QueueStatus::Created || encoderOpen || invalid)return false;status=QueueStatus::Enqueued;return true;}
    bool commit(){if((status!=QueueStatus::Created && status!=QueueStatus::Enqueued) || encoderOpen || invalid)return false;status=QueueStatus::Committed;return true;}
    bool schedule(){if(status!=QueueStatus::Committed)return false;status=QueueStatus::Scheduled;return true;}
    bool finish(bool success){if(status!=QueueStatus::Scheduled)return false;status=success?QueueStatus::Completed:QueueStatus::Error;return true;}
};

// Apple iOS 16 MTLCommandQueueSPI GPU priority levels:
// 0=Low, 1=BelowNormal, 2=Normal (default), 3=AboveNormal, 4=High, 5=Immediate.
static constexpr uint64_t kGPUPriorityLow=0;
static constexpr uint64_t kGPUPriorityNormal=2;
static constexpr uint64_t kGPUPriorityMax=5;
static constexpr uint64_t kDefaultQOSLevel=2;
static constexpr uint32_t kMaxResourceGroups=64;

struct QueueSPIState {
    uint64_t gpuPriority=kGPUPriorityNormal;
    uint16_t gpuPriorityOffset=0;
    uint64_t backgroundGPUPriority=kGPUPriorityLow;
    uint16_t backgroundGPUPriorityOffset=0;
    uint64_t qosLevel=kDefaultQOSLevel;
    uint64_t statOptions=0;
    uint64_t statLocations=0;
    int32_t backgroundTrackingPID=0;
    bool profilingEnabled=false;
    bool statEnabled=false;
    bool skipRender=false;
    bool executionEnabled=true;
    bool commitSynchronously=false;

    bool setGPUPriority(uint64_t priority,uint16_t offset=0)
    {
        if(priority>kGPUPriorityMax)return false;
        gpuPriority=priority;
        gpuPriorityOffset=offset;
        return true;
    }
    bool setBackgroundGPUPriority(uint64_t priority,uint16_t offset=0)
    {
        if(priority>kGPUPriorityMax)return false;
        backgroundGPUPriority=priority;
        backgroundGPUPriorityOffset=offset;
        return true;
    }
    void setBackgroundTrackingPID(int32_t pid)
    {
        backgroundTrackingPID=pid<0?0:pid;
    }
};

struct CommandBufferSPIState {
    uint64_t protectionOptions=0;
    uint64_t listIndex=0;
    uint32_t resourceGroupCount=0;
    bool profilingEnabled=false;
    bool statEnabled=false;

    void setProtectionOptions(uint64_t options){protectionOptions=options;}
    void setListIndex(uint64_t index){listIndex=index;}
    void setResourceGroupCount(uint64_t count)
    {
        resourceGroupCount=count>kMaxResourceGroups?kMaxResourceGroups:static_cast<uint32_t>(count);
    }
    void dropResourceGroups(uint64_t count)
    {
        uint32_t drop=count>kMaxResourceGroups?kMaxResourceGroups:static_cast<uint32_t>(count);
        resourceGroupCount=drop>=resourceGroupCount?0u:(resourceGroupCount-drop);
    }
};
}
