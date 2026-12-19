#pragma once

namespace CE::Vulkan
{
    
    class RayTracingBlas : public RHI::RayTracingBlas
    {
        CE_NO_COPY(RayTracingBlas)
	public:

        RayTracingBlas(Device* device, const RHI::RayTracingBlasDescriptor& desc);

		~RayTracingBlas() override;

        VkAccelerationStructureKHR GetAccelerationStructure() const { return storage->GetHandle(); }

    private:

        Device* device = nullptr;

        Ptr<AccelerationStructureStorage> storage;

        Array<VkAccelerationStructureGeometryKHR> geometryDescriptors;
        Array<VkAccelerationStructureBuildRangeInfoKHR> rangeInfos;
        
        u64 buildScratchSize = 0;

        friend class CommandList;
	};

}