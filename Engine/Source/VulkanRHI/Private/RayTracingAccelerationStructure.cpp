#include "VulkanRHIPrivate.h"

namespace CE::Vulkan
{
	static VkFormat ToVkFormat(RHI::VertexAttributeDataType dataType)
	{
		switch (dataType)
		{
		case VertexAttributeDataType::Float:
			return VK_FORMAT_R32_SFLOAT;
			break;
		case VertexAttributeDataType::Float2:
			return VK_FORMAT_R32G32_SFLOAT;
			break;
		case VertexAttributeDataType::Float3:
			return VK_FORMAT_R32G32B32_SFLOAT;
			break;
		case VertexAttributeDataType::Float4:
			return VK_FORMAT_R32G32B32A32_SFLOAT;
			break;
		case VertexAttributeDataType::Int:
			return VK_FORMAT_R32_SINT;
			break;
		case VertexAttributeDataType::Int2:
			return VK_FORMAT_R32G32_SINT;
			break;
		case VertexAttributeDataType::Int3:
			return VK_FORMAT_R32G32B32_SINT;
			break;
		case VertexAttributeDataType::Int4:
			return VK_FORMAT_R32G32B32A32_SINT;
			break;
		case VertexAttributeDataType::UInt:
			return VK_FORMAT_R32_UINT;
			break;
		case VertexAttributeDataType::UInt2:
			return VK_FORMAT_R32G32_UINT;
			break;
		case VertexAttributeDataType::UInt3:
			return VK_FORMAT_R32G32B32_UINT;
			break;
		case VertexAttributeDataType::UInt4:
			return VK_FORMAT_R32G32B32A32_UINT;
			break;
		case VertexAttributeDataType::Undefined:
			break;
		case VertexAttributeDataType::Char4:
			return VK_FORMAT_R8G8B8A8_SNORM;
			break;
		case VertexAttributeDataType::UChar4:
			return VK_FORMAT_R8G8B8A8_UNORM;
			break;
		}

		return VK_FORMAT_UNDEFINED;
	}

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

	AccelerationStructureStorage::AccelerationStructureStorage(Device* device, VkAccelerationStructureTypeKHR type, u64 size, const Name& debugName)
		: device(device), size(size)
	{
		// Programmer errors
		CE_ASSERT(device != nullptr, "AccelerationStructureStorage: device is null");
		CE_ASSERT(size > 0, "AccelerationStructureStorage '{}': size must be greater than 0", debugName);

		if (device == nullptr || size == 0)
		{
			return;
		}

		CE_ASSERT(device->HasBufferDeviceAddressExt(), "AccelerationStructureStorage '{}': acceleration structures require buffer device address support", debugName);

		RHI::BufferDescriptor bufferDesc{};
		bufferDesc.name = debugName.GetString() + " Storage";
		bufferDesc.bindFlags = BufferBindFlags::StructuredBuffer | BufferBindFlags::RayTracingAccelerationStructure;
		bufferDesc.bufferSize = size;
		bufferDesc.defaultHeapType = MemoryHeapType::Default;

		buffer = new Vulkan::Buffer(device, bufferDesc);

		if (buffer->GetVkBuffer() == VK_NULL_HANDLE)
		{
			CE_LOG(Error, All, "Failed to create storage buffer for acceleration structure '{}' ({} bytes)", debugName, size);
			return;
		}

		VkAccelerationStructureCreateInfoKHR accelerationStructCI{};
		accelerationStructCI.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
		accelerationStructCI.size = size;
		accelerationStructCI.type = type;
		accelerationStructCI.offset = 0;
		accelerationStructCI.buffer = buffer->GetVkBuffer();

		VkResult result = device->vkCreateAccelerationStructureKHR(device->GetHandle(), &accelerationStructCI, VULKAN_CPU_ALLOCATOR, &handle);
		if (result != VK_SUCCESS)
		{
			CE_LOG(Error, All, "vkCreateAccelerationStructureKHR failed for '{}' ({} bytes). VkResult: {}", debugName, size, (int)result);
			handle = VK_NULL_HANDLE;
			return;
		}

		VkAccelerationStructureDeviceAddressInfoKHR addressInfo{};
		addressInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
		addressInfo.accelerationStructure = handle;

		address = device->vkGetAccelerationStructureDeviceAddressKHR(device->GetHandle(), &addressInfo);

		device->SetObjectDebugName((uint64_t)handle, VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, debugName.GetCString());
	}

	AccelerationStructureStorage::~AccelerationStructureStorage()
	{
		// Safe even if construction failed partway
		if (device != nullptr && handle != VK_NULL_HANDLE)
		{
			device->vkDestroyAccelerationStructureKHR(device->GetHandle(), handle, VULKAN_CPU_ALLOCATOR);
		}
		handle = VK_NULL_HANDLE;
		address = 0;
		delete buffer; buffer = nullptr;
	}

} // namespace CE::Vulkan
