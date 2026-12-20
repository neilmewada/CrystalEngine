#include "VulkanRHIPrivate.h"

namespace CE::Vulkan
{
	static VkBuildAccelerationStructureFlagsKHR GetVkAccelerationStructureBuildFlags(RHI::RayTracingAccelerationStructureFlags buildFlags)
	{
		VkBuildAccelerationStructureFlagsKHR flags = 0;

		if (EnumHasFlag(buildFlags, RayTracingAccelerationStructureFlags::AllowCompaction))
		{
			flags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR;
		}

		if (EnumHasFlag(buildFlags, RayTracingAccelerationStructureFlags::AllowUpdate))
		{
			flags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
		}

		if (EnumHasFlag(buildFlags, RayTracingAccelerationStructureFlags::FastBuild))
		{
			flags |= VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
		}

		if (EnumHasFlag(buildFlags, RayTracingAccelerationStructureFlags::FastTrace))
		{
			flags |= VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		}

		return flags;
	}

	static VkGeometryInstanceFlagsKHR ToVkInstanceFlags(RHI::RayTracingInstanceFlags flags)
	{
		using F = RHI::RayTracingInstanceFlags;
		VkGeometryInstanceFlagsKHR result = 0;
		if (EnumHasFlag(flags, F::DisableTriangleCulling))    result |= VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
		if (EnumHasFlag(flags, F::FrontFaceCounterClockwise)) result |= VK_GEOMETRY_INSTANCE_TRIANGLE_FLIP_FACING_BIT_KHR;
		if (EnumHasFlag(flags, F::ForceOpaque))               result |= VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
		if (EnumHasFlag(flags, F::ForceNonOpaque))            result |= VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
		return result;
	}

	// Shared by the sizes query and FillBuildInputs, so both describe the same build.
	static void FillInstancesGeometry(VkAccelerationStructureGeometryKHR& geometry, VkDeviceAddress instanceData)
	{
		geometry = {};
		geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
		geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
		geometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
		geometry.geometry.instances.arrayOfPointers = VK_FALSE;
		geometry.geometry.instances.data.deviceAddress = instanceData;
	}

	RayTracingTlas::RayTracingTlas(Device* device, const RHI::RayTracingTlasDescriptor& desc)
		: RHI::RayTracingTlas(desc)
		, device(device)
	{
		CE_ASSERT(device != nullptr, "RayTracingTlas: device is null");
		CE_ASSERT(desc.maxInstanceCount > 0, "RayTracingTlas: maxInstanceCount must be > 0");
		if (device == nullptr || desc.maxInstanceCount == 0)
			return;

		const auto& accelProps = device->GetAccelerationStructureProperties();
		vkBuildFlags = GetVkAccelerationStructureBuildFlags(desc.flags);

		VkAccelerationStructureGeometryKHR geometry{};
		FillInstancesGeometry(geometry, 0);

		VkAccelerationStructureBuildGeometryInfoKHR buildInfo{};
		buildInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
		buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		buildInfo.flags = vkBuildFlags;
		buildInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		buildInfo.geometryCount = 1;
		buildInfo.pGeometries = &geometry;

		VkAccelerationStructureBuildSizesInfoKHR sizes{};
		sizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
		device->vkGetAccelerationStructureBuildSizesKHR(device->GetHandle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &maxInstanceCount, &sizes);

		const u64 scratchAlign = accelProps.minAccelerationStructureScratchOffsetAlignment;
		buildScratchSize = Memory::AlignUp(sizes.buildScratchSize, scratchAlign);
		if (EnumHasFlag(desc.flags, RHI::RayTracingAccelerationStructureFlags::AllowUpdate))
			updateScratchSize = Memory::AlignUp(sizes.updateScratchSize, scratchAlign);

		storage = new AccelerationStructureStorage(device, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, sizes.accelerationStructureSize, desc.name);
		if (!storage->IsValid())
		{
			CE_LOG(Error, All, "RayTracingTlas {}: failed to create acceleration structure", desc.name);
			storage = nullptr;
			return;
		}

		for (u32 i = 0; i < MaxFrames; i++)
		{
			RHI::BufferDescriptor bufferDesc{};
			bufferDesc.name = String::Format("{} Instances {}", desc.name, i);
			bufferDesc.bindFlags = RHI::BufferBindFlags::RayTracingInstanceBuffer;
			bufferDesc.defaultHeapType = RHI::MemoryHeapType::Upload;
			bufferDesc.bufferSize = (u64)maxInstanceCount * sizeof(VkAccelerationStructureInstanceKHR);
			bufferDesc.alignment = 16;

			instanceBuffers[i] = new Vulkan::Buffer(device, bufferDesc);

			void* mapped = nullptr;
			if (instanceBuffers[i]->GetVkBuffer() == VK_NULL_HANDLE ||
				!instanceBuffers[i]->Map(0, bufferDesc.bufferSize, &mapped) || mapped == nullptr)
			{
				CE_LOG(Error, All, "RayTracingTlas {}: failed to create/map instance buffer {}", desc.name, i);
				storage = nullptr;
				return;
			}
			mappedInstances[i] = static_cast<VkAccelerationStructureInstanceKHR*>(mapped);

			VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };
			addrInfo.buffer = instanceBuffers[i]->GetVkBuffer();
			instanceBufferAddresses[i] = device->vkGetBufferDeviceAddressKHR(device->GetHandle(), &addrInfo);
		}
	}

	RayTracingTlas::~RayTracingTlas()
	{
		for (u32 i = 0; i < MaxFrames; i++)
		{
			if (instanceBuffers[i] != nullptr && mappedInstances[i] != nullptr)
				instanceBuffers[i]->Unmap();
			delete instanceBuffers[i];
			instanceBuffers[i] = nullptr;
			mappedInstances[i] = nullptr;
		}
		storage = nullptr;
	}

	void RayTracingTlas::SetInstances(u32 frameSlot, ArrayView<const RayTracingTlasInstance> instances)
	{
		CE_ASSERT(frameSlot < MaxFrames, "RayTracingTlas: invalid frameSlot");
		if (!IsValid() || frameSlot >= MaxFrames)
			return;

		if (instances.GetSize() > maxInstanceCount)
		{
			CE_LOG(Error, All, "RayTracingTlas: {} instances exceeds max {}; extra instances dropped",
				instances.GetSize(), maxInstanceCount);
		}

		VkAccelerationStructureInstanceKHR* dst = mappedInstances[frameSlot];
		u32 count = 0;

		for (const RHI::RayTracingTlasInstance& instance : instances)
		{
			if (count >= maxInstanceCount)
				break;

			auto* blas = static_cast<Vulkan::RayTracingBlas*>(instance.blas);
			if (blas == nullptr || !blas->IsValid())
				continue; // never write address 0 into the instance buffer: that faults the GPU

			CE_ASSERT(instance.instanceID < (1u << 24), "instanceID must fit in 24 bits");
			CE_ASSERT(instance.hitGroupIndex < (1u << 24), "hitGroupIndex must fit in 24 bits");

			VkAccelerationStructureInstanceKHR vk{};
			memcpy(vk.transform.matrix[0], instance.localToWorld.rows[0].xyzw, sizeof(float) * 4);
			memcpy(vk.transform.matrix[1], instance.localToWorld.rows[1].xyzw, sizeof(float) * 4);
			memcpy(vk.transform.matrix[2], instance.localToWorld.rows[2].xyzw, sizeof(float) * 4);
			vk.instanceCustomIndex = instance.instanceID & 0xFFFFFF;
			vk.mask = instance.mask;
			vk.instanceShaderBindingTableRecordOffset = instance.hitGroupIndex & 0xFFFFFF;
			vk.flags = ToVkInstanceFlags(instance.flags);
			vk.accelerationStructureReference = blas->GetDeviceAddress();

			dst[count++] = vk; // build on the stack, then copy once: mapped memory is often write-combined
		}

		instanceCounts[frameSlot] = count;
	}

	bool RayTracingTlas::CanUpdate(u32 frameSlot)
	{
		return hasBeenBuilt && updateScratchSize > 0 && instanceCounts[frameSlot] == lastBuiltInstanceCount;
	}

	void RayTracingTlas::FillBuildInputs(u32 frameSlot, bool update, VkDeviceAddress scratchAddress, TlasBuildInputs& out)
	{
		CE_ASSERT(IsValid(), "FillBuildInputs on invalid TLAS");
		CE_ASSERT(!update || CanUpdate(frameSlot), "Update requested but not allowed");

		FillInstancesGeometry(out.geometry, instanceBufferAddresses[frameSlot]);

		out.buildInfo = {};
		out.buildInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
		out.buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		out.buildInfo.flags = vkBuildFlags;
		out.buildInfo.mode = update ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		out.buildInfo.srcAccelerationStructure = update ? storage->GetHandle() : VK_NULL_HANDLE;
		out.buildInfo.dstAccelerationStructure = storage->GetHandle();
		out.buildInfo.geometryCount = 1;
		out.buildInfo.pGeometries = &out.geometry;
		out.buildInfo.scratchData.deviceAddress = scratchAddress;

		out.range = {};
		out.range.primitiveCount = instanceCounts[frameSlot];
	}

	void RayTracingTlas::OnBuildRecorded(u32 frameSlot)
	{
		lastBuiltInstanceCount = instanceCounts[frameSlot];
		hasBeenBuilt = true;
	}

} // namespace CE::Vulkan
