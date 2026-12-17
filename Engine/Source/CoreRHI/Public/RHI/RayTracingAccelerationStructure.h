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

    struct RayTracingGeometryDescriptor
    {
		VertexAttributeDataType vertexDataType = VertexAttributeDataType::Undefined;
        VertexBufferView vertexBuffer;
        IndexBufferView indexBuffer;
        u32 vertexOffset = 0;
	};

    struct RayTracingBlasDescriptor
    {
        Array<RayTracingGeometryDescriptor> geometries;
		Aabb aabb{}; // aabb will be used if no geometries are provided
		RayTracingAccelerationStructureFlags flags = RayTracingAccelerationStructureFlags::FastTrace;
    };

    struct RayTracingTlasInstance
    {
		u32 instanceID = 0;
		u32 hitGroupIndex = 0;
		u32 instanceMask = 0xFF;
		Matrix4x4 transform = Matrix4x4::Identity();
		bool transparent = false;
        RayTracingBlas* blas = nullptr;
	};

    struct RayTracingTlasDescriptor
    {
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

        RayTracingAccelerationStructureType GetType() const;
        
    	RayTracingAccelerationStructureFlags GetFlags() const;

    };

    
    class CORERHI_API RayTracingBlas : public RayTracingAccelerationStructure
    {
    protected:
        RayTracingBlas() : RayTracingAccelerationStructure(RayTracingAccelerationStructureType::BottomLevel)
		{}

    public:

    protected:

    };

    class CORERHI_API RayTracingTlas : public RayTracingAccelerationStructure
    {
    protected:
        RayTracingTlas() : RayTracingAccelerationStructure(RayTracingAccelerationStructureType::TopLevel)
        {}

    public:

    protected:

    };
    
} // namespace CE::RHI
