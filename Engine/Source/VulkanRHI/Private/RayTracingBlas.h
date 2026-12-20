#pragma once

namespace CE::Vulkan
{
    
    class RayTracingBlas final : public RHI::RayTracingBlas
    {
        CE_NO_COPY(RayTracingBlas)
	public:

        static VkBuildAccelerationStructureFlagsKHR GetVkAccelerationStructureBuildFlags(RHI::RayTracingAccelerationStructureFlags buildFlags);

        RayTracingBlas(Device* device, const RHI::RayTracingBlasDescriptor& desc);

		~RayTracingBlas() override;

        //! Returns false if creation failed (invalid descriptor or allocation failure).
        bool IsValid() const { return storage != nullptr && storage->IsValid(); }

        VkAccelerationStructureKHR GetAccelerationStructure() const { return storage != nullptr ? storage->GetHandle() : VK_NULL_HANDLE; }

        u64 GetBuildScratchSize() const { return buildScratchSize; }

        //! Returns 0 if the BLAS was not created with AllowUpdate.
        u64 GetUpdateScratchSize() const { return updateScratchSize; }

        VkDeviceAddress GetDeviceAddress() const { return IsValid() ? storage->GetAddress() : 0; }

    private:

        Device* device = nullptr;

        Ptr<AccelerationStructureStorage> storage;

        Array<VkAccelerationStructureGeometryKHR> geometryDescriptors;
        Array<VkAccelerationStructureBuildRangeInfoKHR> rangeInfos;
        
        u64 buildScratchSize = 0;
        u64 updateScratchSize = 0;

        VkBuildAccelerationStructureFlagsKHR buildFlags{};

        friend class CommandList;
	};

}