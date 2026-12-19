#pragma once

namespace CE::Vulkan
{
    
    class RayTracingBlas : public RHI::RayTracingBlas
    {
        CE_NO_COPY(RayTracingBlas)
	public:

        RayTracingBlas(Device* device, const RHI::RayTracingBlasDescriptor& desc);

		~RayTracingBlas() override;

        //! Returns false if creation failed (invalid descriptor or allocation failure).
        bool IsValid() const { return storage != nullptr && storage->IsValid(); }

        VkAccelerationStructureKHR GetAccelerationStructure() const { return storage != nullptr ? storage->GetHandle() : VK_NULL_HANDLE; }

        u64 GetBuildScratchSize() const { return buildScratchSize; }

        //! Returns 0 if the BLAS was not created with AllowUpdate.
        u64 GetUpdateScratchSize() const { return updateScratchSize; }

    private:

        Device* device = nullptr;

        Ptr<AccelerationStructureStorage> storage;

        Array<VkAccelerationStructureGeometryKHR> geometryDescriptors;
        Array<VkAccelerationStructureBuildRangeInfoKHR> rangeInfos;
        
        u64 buildScratchSize = 0;
        u64 updateScratchSize = 0;

        friend class CommandList;
	};

}