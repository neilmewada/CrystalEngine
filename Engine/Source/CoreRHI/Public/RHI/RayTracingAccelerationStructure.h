#pragma once

namespace CE::RHI
{
    class RayTracingBlas;

    enum class RayTracingAccelerationStructureFlags
    {
		None = 0,
		AllowUpdate = BIT(0),
		AllowCompaction = BIT(1),
		FastTrace = BIT(2),
		FastBuild = BIT(3)
    };
	ENUM_CLASS_FLAGS(RayTracingAccelerationStructureFlags);

    enum class RayTracingAccelerationStructureType
    {
	    TopLevel = 0,
        BottomLevel
    };
    ENUM_CLASS(RayTracingAccelerationStructureType);

    enum class RayTracingGeometryFlags
    {
        None = 0,
        Opaque = BIT(0),   // any-hit skipped → faster. Leave unset for alpha-tested submeshes
        NoDuplicateAnyHit = BIT(1),   // any-hit runs at most once per primitive (needed for some alpha/counting logic)
    };
    ENUM_CLASS_FLAGS(RayTracingGeometryFlags);

    struct RayTracingGeometryDescriptor
    {
		VertexAttributeDataType vertexDataType = VertexAttributeDataType::Float3;
        VertexBufferView vertexBuffer;
        IndexBufferView indexBuffer;
        u32 vertexOffset = 0;
        RayTracingGeometryFlags flags = RayTracingGeometryFlags::Opaque;
	};

    struct RayTracingBlasDescriptor
    {
        Name name = "BLAS";
        Array<RayTracingGeometryDescriptor> geometries;
		Aabb aabb{}; // aabb will be used if no geometries are provided
		RayTracingAccelerationStructureFlags flags = RayTracingAccelerationStructureFlags::FastTrace;
    };

    enum class RayTracingInstanceFlags
    {
        None = 0,
        DisableTriangleCulling = BIT(0),
        FrontFaceCounterClockwise = BIT(1),
        ForceOpaque = BIT(2),
        ForceNonOpaque = BIT(3),
    };
    ENUM_CLASS_FLAGS(RayTracingInstanceFlags);

    struct RayTracingTlasInstance
    {
		u32 instanceID = 0;
		u32 hitGroupIndex = 0;
		u32 instanceMask = 0xFF;
		Matrix4x4 localToWorld = Matrix4x4::Identity();
        RayTracingBlas* blas = nullptr;
        RayTracingInstanceFlags flags = RayTracingInstanceFlags::None;
        u8 mask = 0xff;
	};

    struct RayTracingTlasDescriptor
    {
        Name name = "TLAS";
        u32 maxInstanceCount = 0;
        RayTracingAccelerationStructureFlags flags = RayTracingAccelerationStructureFlags::AllowUpdate | RayTracingAccelerationStructureFlags::FastTrace;
    };

    class CORERHI_API RayTracingAccelerationStructure : public RHIResource, public IDeviceObject
    {
    protected:

        RayTracingAccelerationStructure(RayTracingAccelerationStructureType type) 
    		: RHIResource(type == RayTracingAccelerationStructureType::BottomLevel ? ResourceType::RayTracingBlas : ResourceType::RayTracingTlas)
			, IDeviceObject(type == RayTracingAccelerationStructureType::BottomLevel ? DeviceObjectType::Blas : DeviceObjectType::Tlas)
        {}

    public:

        RayTracingAccelerationStructureType GetType() const
        {
            return GetResourceType() == ResourceType::RayTracingTlas ? RayTracingAccelerationStructureType::TopLevel : RayTracingAccelerationStructureType::BottomLevel;
        }
        
    	RayTracingAccelerationStructureFlags GetFlags() const
    	{
            return flags;
    	}

    protected:

        RayTracingAccelerationStructureFlags flags = RayTracingAccelerationStructureFlags::None;

    };

    
    class CORERHI_API RayTracingBlas : public RayTracingAccelerationStructure
    {
    protected:
        RayTracingBlas(const RayTracingBlasDescriptor& desc) : RayTracingAccelerationStructure(RayTracingAccelerationStructureType::BottomLevel)
        {
            flags = desc.flags;
        }

    public:

    protected:

    };

    class CORERHI_API RayTracingTlas : public RayTracingAccelerationStructure
    {
    protected:
        RayTracingTlas(const RayTracingTlasDescriptor& desc) 
    		: RayTracingAccelerationStructure(RayTracingAccelerationStructureType::TopLevel)
			, maxInstanceCount(desc.maxInstanceCount)
        {
            flags = desc.flags;
        }

    public:

        //! CPU only: writes this frame slot's instances. No GPU work.
        virtual void SetInstances(u32 frameSlot, ArrayView<const RayTracingTlasInstance> instances) = 0;

        virtual u32 GetInstanceCount(u32 frameSlot) const = 0;

        u32 GetMaxInstanceCount() const { return maxInstanceCount; }

    protected:

        u32 maxInstanceCount = 0;

    };
    
} // namespace CE::RHI
