#include "MyMeshVertexFactory.h"
#include "MeshMaterialShader.h"
#include "MaterialDomain.h"
#include "MeshDrawShaderBindings.h"
#include "RHI.h"
#include "RHIDefinitions.h"
#include "DataDrivenShaderPlatformInfo.h"

// 注册顶点工厂类型
// 参数 1：顶点工厂类名
// 参数 2：Shader文件路径（根据自己shader文件路径自定义）
// 参数 3：顶点工厂标志
IMPLEMENT_VERTEX_FACTORY_TYPE(FMyMeshVertexFactory,
	"/Plugins/CustomShader/Private/MyMeshVertexFactory.ush",
	EVertexFactoryFlags::UsedWithMaterials // 可用用于材质
	| EVertexFactoryFlags::SupportsManualVertexFetch // 支持Manual vertex fetch
);
//实现全局 Shader 参数结构体
IMPLEMENT_GLOBAL_SHADER_PARAMETER_STRUCT(FMyMeshVFParameters, "MyMeshVF");

// 构造函数
FMyMeshVertexFactory::FMyMeshVertexFactory(ERHIFeatureLevel::Type InFeatureLevel)
	: FVertexFactory(InFeatureLevel),
	PositionVertexBuffer(nullptr),
	TangentVertexBuffer(nullptr) {
}

//初始化 RHI，告诉 GPU顶点数据在内存里是怎么排列的
void FMyMeshVertexFactory::InitRHI(FRHICommandListBase& RHICmdList) {

	//1.还没有申明过顶点流
	check(Streams.Num() == 0);

	// 2. 创建顶点声明元素列表
	FVertexDeclarationElementList Elements;
	// 顶点流0 ：位置
	//每个顶点流可以有自己的缓冲区、步长、偏移量
	FVertexStreamComponent PosComponent;
	PosComponent.VertexBuffer = PositionVertexBuffer;
	PosComponent.Stride = sizeof(FVector3f);
	PosComponent.Offset = 0;
	PosComponent.VertexStreamUsage = EVertexStreamUsage::Default;
	PosComponent.Type = VET_Float3;
	Elements.Add(AccessStreamComponent(PosComponent, 0));
	//AccessStreamComponent把 FVertexStreamComponent 转换成 FVertexElement

	// 顶点流1：切线
	FVertexStreamComponent TangentXComponent;
	TangentXComponent.VertexBuffer = TangentVertexBuffer;
	TangentXComponent.Stride = sizeof(FPackedNormal) * 2;
	TangentXComponent.Offset = 0;
	TangentXComponent.VertexStreamUsage = EVertexStreamUsage::Default;
	TangentXComponent.Type = VET_PackedNormal;
	Elements.Add(AccessStreamComponent(TangentXComponent, 1));

	// 顶点流2：法线
	FVertexStreamComponent TangentZComponent;
	TangentZComponent.VertexBuffer = TangentVertexBuffer;
	TangentZComponent.Stride = sizeof(FPackedNormal) * 2;
	TangentZComponent.Offset = sizeof(FPackedNormal);
	TangentZComponent.VertexStreamUsage = EVertexStreamUsage::Default;
	TangentZComponent.Type = VET_PackedNormal;
	Elements.Add(AccessStreamComponent(TangentZComponent, 2));

	//初始化顶点声明
	InitDeclaration(Elements, EVertexInputStreamType::Default);
	check(GetDeclaration());
}

//根据平台决定是否编译这个 Shader permutation
//Shader permutation不同的宏定义，编译出不同版本的 Shader
bool FMyMeshVertexFactory::ShouldCompilePermutation(const FVertexFactoryShaderPermutationParameters& Parameters) {
	return RHISupportsManualVertexFetch(Parameters.Platform);
}

//修改 Shader 编译环境
void FMyMeshVertexFactory::ModifyCompilationEnvironment(const FVertexFactoryShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment) {
	if (RHISupportsManualVertexFetch(Parameters.Platform)) {
		OutEnvironment.SetDefineIfUnset(TEXT("MANUAL_VERTEX_FETCH"), TEXT("1"));
	}
}

void FMyMeshVertexFactory::ValidateCompiledResult(const FVertexFactoryType* Type, EShaderPlatform Platform, const FShaderParameterMap& ParameterMap, TArray<FString>& OutErrors) {

}

//释放 RHI
void FMyMeshVertexFactory::ReleaseRHI() {
	UniformBuffer.SafeRelease();
	FVertexFactory::ReleaseRHI();
}



void FMyMeshVFShaderParameters::GetElementShaderBindings(
	const FSceneInterface* Scene,
	const FSceneView* View,
	const FMeshMaterialShader* Shader,
	const EVertexInputStreamType InputStreamType,
	ERHIFeatureLevel::Type FeatureLevel,
	const FVertexFactory* VertexFactory,
	const FMeshBatchElement& BatchElement,
	FMeshDrawSingleShaderBindings& ShaderBindings,
	FVertexInputStreamArray& VertexStreams) const
{
	//1. 把基类指针转换成我们的类型
	FMyMeshVertexFactory* CustomShaderVF = (FMyMeshVertexFactory*)VertexFactory;
	//2. 获取 Shader 的 Uniform Buffer 参数
	const auto& ShaderParameter = Shader->GetUniformBufferParameter<FMyMeshVFParameters>();
	//3. 把 C++ 的 Uniform Buffer 绑定到 Shader
	ShaderBindings.Add(ShaderParameter, CustomShaderVF->UniformBuffer);
}

IMPLEMENT_TYPE_LAYOUT(FMyMeshVFShaderParameters);
IMPLEMENT_VERTEX_FACTORY_PARAMETER_TYPE(FMyMeshVertexFactory, EShaderFrequency::SF_Vertex, FMyMeshVFShaderParameters);