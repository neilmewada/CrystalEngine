#pragma once

namespace CE::Vulkan
{

	class AccelerationStructureStorage : public IntrusiveBase
	{
	public:

		AccelerationStructureStorage(Device* device, VkAccelerationStructureTypeKHR type, u64 size, const Name& debugName);

		~AccelerationStructureStorage() override;

		//! Returns false if creation failed. An invalid storage is still safe to destroy.
		bool IsValid() const { return handle != VK_NULL_HANDLE; }

		VkAccelerationStructureKHR GetHandle() const { return handle; }
		VkDeviceAddress            GetAddress() const { return address; }
		u64                        GetSize() const { return size; }

	private:
		Device* device = nullptr;
		VkAccelerationStructureKHR handle = VK_NULL_HANDLE;
		Vulkan::Buffer* buffer = nullptr;
		VkDeviceAddress            address = 0;
		u64                        size = 0;

	};

} // namespace CE::Vulkan
