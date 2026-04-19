// Fill out your copyright notice in the Description page of Project Settings.


#include "MyMeshComponent.h"
#include "PrimitiveSceneProxy.h"
#include "MyMeshVertexFactory.h"
#include "MaterialDomain.h"
#include "MeshDrawShaderBindings.h"
#include "MeshMaterialShader.h"

//静态常量：立方体的顶点数（6个面 × 2个三角形 × 3个顶点 = 36）
static const uint32 NumVertices = 36;

//场景代理类：负责在渲染线程上渲染组件
class FMyMeshSceneProxy : public FPrimitiveSceneProxy {
public:
	//构造函数：用于接收游戏线程传来的组件数据，并进行必要的初始化
	FMyMeshSceneProxy(UMyMeshComponent* InComponent);

	//（1）获取类型哈希值
	virtual SIZE_T GetTypeHash() const override;
	//（2）获取内存占用
	virtual uint32 GetMemoryFootprint() const override;
	//（3）创建渲染线程资源
	virtual void CreateRenderThreadResources() override;
	//（4）获取视图相关性，用于视锥体剔除
	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override;
	//（5）收集动态网格元素，告诉渲染线程如何渲染这个组件
	virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& ViewFamily, uint32 VisibilityMap, FMeshElementCollector& Collector) const override;
	~FMyMeshSceneProxy();
private:

	//（1）自定义顶点工厂：用于定义顶点数据的格式和来源
	FMyMeshVertexFactory VertexFactory;
	//（2）顶点/索引缓冲区
	TUniquePtr<FVertexBuffer> PositionVertexBuffer;
	TUniquePtr<FVertexBuffer> TangentVertexBuffer;
	TUniquePtr<FIndexBuffer> IndexBuffer;
private:
	//（3）材质渲染代理：用于在渲染线程上访问材质数据
	FMaterialRenderProxy* MyMaterialRenderProxy;
};


//构造函数FMyMeshSceneProxy的具体实现
//只做一件事就是把游戏线程的材质复制过来
FMyMeshSceneProxy::FMyMeshSceneProxy(UMyMeshComponent* InComponent)
	:FPrimitiveSceneProxy(InComponent),
	VertexFactory(InComponent->GetWorld()->GetFeatureLevel()) {
	MyMaterialRenderProxy = InComponent->GetMyMaterial() ? InComponent->GetMyMaterial()->GetRenderProxy() : nullptr;
}


SIZE_T FMyMeshSceneProxy::GetTypeHash() const {
	static size_t UniquePointer;
	return reinterpret_cast<size_t>(&UniquePointer);
}

uint32 FMyMeshSceneProxy::GetMemoryFootprint() const {
	return sizeof(*this) + GetAllocatedSize();
}

//Position index buffer：位置顶点缓冲区
class FMyCubePositionVertexBuffer : public FVertexBuffer {
public:
	virtual void InitRHI(FRHICommandListBase& RHICmdList) override {
		// 1.这里我们定义了立方体的顶点数据，每个面由两个三角形组成，每个三角形由三个顶点组成，所以总共有36个顶点。
		//每个顶点包含一个位置属性（FVector3f）。
		FVector3f Data[]{
			{-50.0f, -50.0f, -50.0f}, { 50.0f, -50.0f, -50.0f}, { 50.0f,  50.0f, -50.0f}, { 50.0f,  50.0f, -50.0f}, {-50.0f,  50.0f, -50.0f}, {-50.0f, -50.0f, -50.0f},
			{-50.0f, -50.0f,  50.0f}, { 50.0f,  50.0f,  50.0f}, { 50.0f, -50.0f,  50.0f}, { 50.0f,  50.0f,  50.0f}, {-50.0f, -50.0f,  50.0f}, {-50.0f,  50.0f,  50.0f},
			{-50.0f,  50.0f,  50.0f}, {-50.0f, -50.0f, -50.0f}, {-50.0f,  50.0f, -50.0f}, {-50.0f, -50.0f, -50.0f}, {-50.0f,  50.0f,  50.0f}, {-50.0f, -50.0f,  50.0f},
			{ 50.0f,  50.0f,  50.0f}, { 50.0f,  50.0f, -50.0f}, { 50.0f, -50.0f, -50.0f}, { 50.0f, -50.0f, -50.0f}, { 50.0f, -50.0f,  50.0f}, { 50.0f,  50.0f,  50.0f},
			{-50.0f, -50.0f, -50.0f}, { 50.0f, -50.0f,  50.0f}, { 50.0f, -50.0f, -50.0f}, { 50.0f, -50.0f,  50.0f}, {-50.0f, -50.0f, -50.0f}, {-50.0f, -50.0f,  50.0f},
			{-50.0f,  50.0f, -50.0f}, { 50.0f,  50.0f, -50.0f}, { 50.0f,  50.0f,  50.0f}, { 50.0f,  50.0f,  50.0f}, {-50.0f,  50.0f,  50.0f}, {-50.0f,  50.0f, -50.0f},
		};
		// 2. 计算缓冲区大小
		constexpr uint32 BufferSize = NumVertices * sizeof(FVector3f);
		// 3. 给缓冲区起个名字
		FRHIResourceCreateInfo CreateInfo{ TEXT("MyCubePositionVertexBuffer") };
		// 4.创建顶点缓冲区
		VertexBufferRHI = RHICmdList.CreateVertexBuffer(BufferSize, BUF_Static, CreateInfo);
		// 5.把数据复制到缓冲区
		// LockBuffer：锁定缓冲区，获取一个指针来写入数据
		void* LockedData = RHICmdList.LockBuffer(VertexBufferRHI, 0, BufferSize, RLM_WriteOnly);
		// 使用 FMemory::Memcpy 将数据从 CPU 内存复制到 GPU 内存
		FMemory::Memcpy(LockedData, Data, BufferSize);
		// UnlockBuffer：解锁缓冲区，告诉 GPU 数据已经准备好了，可以使用了
		RHICmdList.UnlockBuffer(VertexBufferRHI);
	}
};

//vertex index Buffer：切线顶点缓冲区
//存储立方体的切线（TangentX）和法线（TangentZ）
class FMyCubeTangentVertexBuffer : public FVertexBuffer {
public:
	virtual void InitRHI(FRHICommandListBase& RHICmdList) override {
		//1.切线数据结构
		struct FTangentData {
			FPackedNormal TangentX, TangentZ;
		};
		//2.创建切线数组
		FTangentData Data[NumVertices];
		//3.填充切线数据：每个面都有相同的切线和法线
		for (int32 i = 0; i < 6; ++i) { Data[i] = { FVector3f{-1.0f,  0.0f,  0.0f}, FVector3f{ 0.0f,  0.0f, -1.0f} }; }
		for (int32 i = 0; i < 6; ++i) { Data[i + 6] = { FVector3f{ 1.0f,  0.0f,  0.0f}, FVector3f{ 0.0f,  0.0f,  1.0f} }; }
		for (int32 i = 0; i < 6; ++i) { Data[i + 12] = { FVector3f{ 0.0f,  0.0f,  1.0f}, FVector3f{-1.0f,  0.0f,  0.0f} }; }
		for (int32 i = 0; i < 6; ++i) { Data[i + 18] = { FVector3f{ 0.0f,  0.0f, -1.0f}, FVector3f{ 1.0f,  0.0f,  0.0f} }; }
		for (int32 i = 0; i < 6; ++i) { Data[i + 24] = { FVector3f{ 1.0f,  0.0f,  0.0f}, FVector3f{ 0.0f, -1.0f,  0.0f} }; }
		for (int32 i = 0; i < 6; ++i) { Data[i + 30] = { FVector3f{ 1.0f,  0.0f,  0.0f}, FVector3f{ 0.0f,  1.0f,  0.0f} }; }
		//4.后面的步骤和位置缓冲区完全一样
		constexpr uint32 BufferSize = NumVertices * sizeof(FTangentData);
		FRHIResourceCreateInfo CreateInfo{ TEXT("MyCubeTangentVertexBuffer") };
		VertexBufferRHI = RHICmdList.CreateVertexBuffer(BufferSize, BUF_Static, CreateInfo);
		void* LockedData = RHICmdList.LockBuffer(VertexBufferRHI, 0, BufferSize, RLM_WriteOnly);
		FMemory::Memcpy(LockedData, Data, BufferSize);
		RHICmdList.UnlockBuffer(VertexBufferRHI);
	}
};

// Index buffer：索引缓冲区
//存储立方体的顶点索引，每三个索引构成一个三角形
class FMyCubeIndexBuffer : public FIndexBuffer {
public:
	virtual void InitRHI(FRHICommandListBase& RHICmdList) override {
		uint16 Data[NumVertices];
		for (int32 i = 0; i < NumVertices; ++i) {
			Data[i] = (uint16)i;
		}
		constexpr uint32 BufferSize = NumVertices * sizeof(uint16);
		FRHIResourceCreateInfo CreateInfo{ TEXT("MyCubeIndexBuffer") };
		IndexBufferRHI = RHICmdList.CreateIndexBuffer(sizeof(uint16), BufferSize, BUF_Static, CreateInfo);
		void* LockedData = RHICmdList.LockBuffer(IndexBufferRHI, 0, BufferSize, RLM_WriteOnly);
		FMemory::Memcpy(LockedData, Data, BufferSize);
		RHICmdList.UnlockBuffer(IndexBufferRHI);
	}
};

//创建渲染线程资源的具体实现
void FMyMeshSceneProxy::CreateRenderThreadResources() {

	//1.获取渲染线程的 RHI 命令列表
	FRHICommandListImmediate& RHICmdList = FRHICommandListExecutor::GetImmediateCommandList();
	
	//2. 创建位置顶点缓冲区
	PositionVertexBuffer = MakeUnique<FMyCubePositionVertexBuffer>();
	PositionVertexBuffer->InitResource(RHICmdList);

	//3. 创建切线顶点缓冲区
	TangentVertexBuffer = MakeUnique<FMyCubeTangentVertexBuffer>();
	TangentVertexBuffer->InitResource(RHICmdList);

	//4. 创建索引缓冲区
	IndexBuffer = MakeUnique<FMyCubeIndexBuffer>();
	IndexBuffer->InitResource(RHICmdList);

	// 5.初始化VertexFactory
	//需要先创建缓冲区再进行初始化，因为顶点工厂需要使用这些缓冲区的数据。
	VertexFactory.PositionVertexBuffer = PositionVertexBuffer.Get();
	VertexFactory.TangentVertexBuffer = TangentVertexBuffer.Get();
	VertexFactory.InitResource(RHICmdList);
}

FPrimitiveViewRelevance FMyMeshSceneProxy::GetViewRelevance(const FSceneView* View) const {
	FPrimitiveViewRelevance Result;
	Result.bDrawRelevance = IsShown(View);
	Result.bDynamicRelevance = true;
	Result.bStaticRelevance = false;
	return Result;
}

//收集动态网格元素的具体实现
//每帧渲染前，渲染线程调用
//作用：构建 FMeshBatch （卡车的规矩，是只能放包装规格（VertexFactory）相同，并且外观（Material）也相同的货物（FMeshBatchElement））
void FMyMeshSceneProxy::GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& ViewFamily, uint32 VisibilityMap, FMeshElementCollector& Collector) const {
	//1.确定使用的材质
	FMaterialRenderProxy* MaterialRenderProxy = MyMaterialRenderProxy ? MyMaterialRenderProxy : UMaterial::GetDefaultMaterial(MD_Surface)->GetRenderProxy();
	//2. 逐 View 处理
	for (int32 ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex) {
		//检查当前 View 是否需要渲染这个组件（视锥体剔除的结果会体现在 VisibilityMap 中）
		if (VisibilityMap & (1 << ViewIndex)) {

			//3.分配一个新的 FMeshBatch 给渲染线程
			FMeshBatch& MeshBatch = Collector.AllocateMesh();

			//4. 填充 MeshBatch 的基本信息
			//（1）不作为遮挡物
			MeshBatch.bUseAsOccluder = false;
			//（2）顶点工厂
			MeshBatch.VertexFactory = &VertexFactory;
			//（3）材质
			MeshBatch.MaterialRenderProxy = MaterialRenderProxy;
			//（4）翻转剔除
			MeshBatch.ReverseCulling = IsLocalToWorldDeterminantNegative();
			//（5）深度优先级
			MeshBatch.DepthPriorityGroup = SDPG_World;
			//（6）图元类型
			MeshBatch.Type = EPrimitiveType::PT_TriangleList;

			//5. 填充 MeshBatchElement
			FMeshBatchElement& Element = MeshBatch.Elements[0];
			//起始索引
			Element.FirstIndex = 0;
			//三角形数量（顶点数 / 3，因为每三个顶点构成一个三角形）
			Element.NumPrimitives = NumVertices / 3;
			//索引缓冲区
			Element.IndexBuffer = IndexBuffer.Get();
			//最小顶点索引
			Element.MinVertexIndex = 0;
			//最大顶点索引
			Element.MaxVertexIndex = NumVertices - 1;

			//6.绑定 Primitive Uniform Buffer
			//传递物体的世界矩阵、光照信息等 Shader 里会自动用这个
			Element.PrimitiveUniformBuffer = GetUniformBuffer();

			//7. 其他设置
			MeshBatch.bCanApplyViewModeOverrides = false;

			//8.把这个 MeshBatch 添加到 Collector 中，等待渲染线程处理
			Collector.AddMesh(ViewIndex, MeshBatch);
		}
	}
}

//析构函数：释放资源
FMyMeshSceneProxy::~FMyMeshSceneProxy() {
	VertexFactory.ReleaseResource();
	if (PositionVertexBuffer) PositionVertexBuffer->ReleaseResource();
	if (TangentVertexBuffer) TangentVertexBuffer->ReleaseResource();
	if (IndexBuffer) IndexBuffer->ReleaseResource();
}



//（1）创建场景代理
//当组件被添加到场景中时，游戏线程会调用这个函数来创建一个场景代理（Scene Proxy）。
//场景代理是一个在渲染线程上运行的对象，它负责将组件的数据传递给渲染线程，并告诉渲染线程如何渲染这个组件。
//通过创建自定义的场景代理，我们可以完全控制这个组件在渲染线程上的表现。
FPrimitiveSceneProxy* UMyMeshComponent::CreateSceneProxy() {
	return new FMyMeshSceneProxy(this);
}

//获取材质的函数实现
UMaterialInterface* UMyMeshComponent::GetMyMaterial() const {
	return MyMaterial.Get();
}

//（2）获取使用的材质
//这里UE会得到组件的多个材质，UE会对这些材质进行排序，减少DrawCall。
void UMyMeshComponent::GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials, bool bGetDebugMaterials) const {
	if (MyMaterial) {
		OutMaterials.Add(MyMaterial.Get());
	}
}

//（3）计算包围盒的函数实现
//包围盒是一个包含了物体所有顶点的最小立方体。它通常用于视锥体剔除（Frustum Culling）和碰撞检测等功能。
FBoxSphereBounds UMyMeshComponent::CalcBounds(const FTransform& LocalToWorld) const {
	//在这个函数中，我们创建了一个中心在原点，边长为100的立方体包围盒。
	FBoxSphereBounds MyBounds{ {0.0,0.0,0.0}, {50.0, 50.0, 50.0}, 50.0 };
	//然后我们使用传入的LocalToWorld变换将这个包围盒转换到世界空间。
	return MyBounds.TransformBy(LocalToWorld);
}