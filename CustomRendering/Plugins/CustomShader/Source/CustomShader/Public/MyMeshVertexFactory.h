#pragma once

#include "CoreMinimal.h"
#include "ShaderParameters.h"
#include "Components.h"
#include "VertexFactory.h"
#include "GlobalRenderResources.h"

//全局Shader参数结构体：用于传递顶点工厂相关的参数到Shader里
//定义 C++ 和 Shader 之间传递的 Uniform Buffer
BEGIN_GLOBAL_SHADER_PARAMETER_STRUCT(FMyMeshVFParameters, )
	//SRV：着色器资源视图
	SHADER_PARAMETER_SRV(Buffer<float2>, VertexFetch_TexCoordBuffer)
	//UV 描述信息占位
	SHADER_PARAMETER(FInt32Vector4, VertexFetch_Parameters)
END_GLOBAL_SHADER_PARAMETER_STRUCT()


//自定义顶点工厂：定义顶点数据在内存中的存储方式以及Shader如何读
class FMyMeshVertexFactory : public FVertexFactory {
	DECLARE_VERTEX_FACTORY_TYPE(FMyMeshVertexFactory);
public:
	FVertexBuffer* PositionVertexBuffer;
	FVertexBuffer* TangentVertexBuffer;
	FUniformBufferRHIRef UniformBuffer;

	// 构造函数
	FMyMeshVertexFactory(ERHIFeatureLevel::Type InFeatureLevel);
	
	// 初始化 RHI
	virtual void InitRHI(FRHICommandListBase& RHICmdList) override;

	// 释放 RHI
	virtual void ReleaseRHI() override;

	// 决定对应Shader是否编译
	static bool ShouldCompilePermutation(const FVertexFactoryShaderPermutationParameters& Parameters);

	// 修改Shader编译参数
	static void ModifyCompilationEnvironment(const FVertexFactoryShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment);

	// 验证Shader编译结果是否符合预期
	static void ValidateCompiledResult(const FVertexFactoryType* Type, EShaderPlatform Platform, const FShaderParameterMap& ParameterMap, TArray<FString>& OutErrors);

};


// Shader uniform buffer binding
//每帧绘制前，把 C++ 的数据绑定到 Shader
class FMyMeshVFShaderParameters : public FVertexFactoryShaderParameters {
	DECLARE_TYPE_LAYOUT(FMyMeshVFShaderParameters, NonVirtual);
public:
	void GetElementShaderBindings(
		const FSceneInterface* Scene,
		const FSceneView* View,
		const FMeshMaterialShader* Shader,
		const EVertexInputStreamType InputStreamType,
		ERHIFeatureLevel::Type FeatureLevel,
		const FVertexFactory* VertexFactory,
		const FMeshBatchElement& BatchElement,
		FMeshDrawSingleShaderBindings& ShaderBindings,
		FVertexInputStreamArray& VertexStreams) const;
};