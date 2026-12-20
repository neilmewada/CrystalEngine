#pragma once

namespace CE::Vulkan
{
    struct TlasBuildInputs
    {
        VkAccelerationStructureGeometryKHR          geometry{};
        VkAccelerationStructureBuildGeometryInfoKHR buildInfo{};
        VkAccelerationStructureBuildRangeInfoKHR    range{};
    };

    class RayTracingTlas : public RHI::RayTracingTlas
    {
        CE_NO_COPY(RayTracingTlas)
    public:

        RayTracingTlas(Device* device, const RHI::RayTracingTlasDescriptor& desc);

		~RayTracingTlas() override;

        bool IsValid() const { return storage != nullptr && storage->IsValid(); }

        VkAccelerationStructureKHR GetAccelerationStructure() const { return storage != nullptr ? storage->GetHandle() : VK_NULL_HANDLE; }

        u64 GetBuildScratchSize() const { return buildScratchSize; }
        u64 GetUpdateScratchSize() const { return updateScratchSize; }

        void SetInstances(u32 frameSlot, ArrayView<const RayTracingTlasInstance> instances) override;
        u32  GetInstanceCount(u32 frameSlot) const override { return instanceCounts[frameSlot]; }

        bool CanUpdate(u32 frameSlot);

        void FillBuildInputs(u32 frameSlot, bool update, VkDeviceAddress scratchAddress, TlasBuildInputs& out);

        void OnBuildRecorded(u32 frameSlot);

    private:

        static constexpr u32 MaxFrames = RHI::Limits::MaxSwapChainImageCount;

        Device* device = nullptr;

        // Acceleration structure
        Ptr<AccelerationStructureStorage> storage;
        VkBuildAccelerationStructureFlagsKHR vkBuildFlags = 0;

        // Scratch requirements
        u64 buildScratchSize = 0;
        u64 updateScratchSize = 0;

        // Per-frame instance data: host-visible, persistently mapped
        StaticArray<Vulkan::Buffer*, MaxFrames>                     instanceBuffers{};
        StaticArray<VkAccelerationStructureInstanceKHR*, MaxFrames> mappedInstances{};
        StaticArray<VkDeviceAddress, MaxFrames>                     instanceBufferAddresses{};
        StaticArray<u32, MaxFrames>                                 instanceCounts{};

        // Update-vs-rebuild state
        u32  lastBuiltInstanceCount = 0;
        bool hasBeenBuilt = false;

		friend class CommandList;
    };
    
} // namespace CE::Vulkan
