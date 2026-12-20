#pragma once

namespace CE::Vulkan
{
	class Scope;
	class ShaderResourceManager;

	class CommandList : public RHI::CommandList
	{
	public:
		CommandList(Device* device, VkCommandBuffer commandBuffer, RHI::CommandListType type, u32 queueFamilyIndex, VkCommandPool pool);

		virtual ~CommandList();

		void SetDebugLabel(const String& label) override;

		inline u32 GetQueueFamilyIndex() const { return queueFamilyIndex; }

		inline VkCommandPool GetCommandPool() const { return pool; }

		inline VkCommandBuffer GetCommandBuffer() const { return commandBuffer; }

		void SetShaderResourceGroups(const ArrayView<RHI::ShaderResourceGroup*>& srgs) override;

		void ClearShaderResourceGroups() override;

		void SetRootConstants(u32 offset, u32 num32BitValues, const void* srcData) override;

		void SetViewports(u32 count, ViewportState* viewports) override;
		void SetScissors(u32 count, ScissorState* scissors) override;

		void CommitShaderResources() override;

		void BindPipelineState(RHI::PipelineState* pipelineState) override;

		void BindVertexBuffers(u32 firstInputSlot, u32 count, const RHI::VertexBufferView* bufferViews) override;

		void BindIndexBuffer(const RHI::IndexBufferView& bufferViews) override;

		void DrawIndexed(const DrawIndexedArguments& args) override;

		virtual void DrawLinear(const DrawLinearArguments& args) override;

		void Dispatch(u32 groupCountX, u32 groupCountY, u32 groupCountZ) override;

		void ResourceBarrier(u32 count, RHI::ResourceBarrierDescriptor* barriers) override;

		void CopyTextureRegion(const BufferToTextureCopy& region) override;
		void CopyTextureRegion(const TextureToBufferCopy& region) override;

		void CopyBufferRegion(const BufferCopy& copy) override;

		void Begin() override;
		void End() override;

		bool BeginRenderPass(RHI::RenderPass* renderPass, RHI::RenderPassFrameBuffer* frameBuffer, AttachmentClearValue* clearValuesPerAttachment) override;

		void RenderPassNextSubpass() override;

		void EndRenderPass() override;

		void BuildBlas(ArrayView<RHI::RayTracingBlas*> blas, RHI::BufferView scratchBufferView) override;

		void BuildTlas(RHI::RayTracingTlas* tlas, u32 frameSlot, bool update, RHI::BufferView scratchBufferView) override;

		void AccelerationStructureBuildBarrier() override;

	private:
		
		Device* device = nullptr;
		ShaderResourceManager* srgManager = nullptr;

		VkCommandBuffer commandBuffer = nullptr;
		VkCommandPool pool = nullptr;
		VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		u32 queueFamilyIndex = 0;
		VkQueueFlags curQueueFlags{};

		VulkanRenderPass* currentPass = nullptr;
		u32 currentSubpass = 0;
		Vulkan::Pipeline* boundPipeline = nullptr;

		bool needsSrgCommit = true;
		VkPipelineBindPoint curPipelineType = VK_PIPELINE_BIND_POINT_MAX_ENUM;

		StaticArray<Vulkan::ShaderResourceGroup*, RHI::Limits::Pipeline::MaxShaderResourceGroupCount> boundSRGs{};
		StaticArray<Vulkan::DescriptorSet*, RHI::Limits::Pipeline::MaxShaderResourceGroupCount> commitedSRGsBySetNumber{};

		friend class FrameGraphCompiler;
		friend class FrameGraphExecuter;
	};
    
} // namespace CE::Vulkan
