// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "MyMeshComponent.generated.h"


UCLASS(meta = (BlueprintSpawnableComponent))
class CUSTOMSHADER_API UMyMeshComponent : public UPrimitiveComponent
{
	GENERATED_BODY()
public:
	//（1）创建场景代理
	//作用：游戏线程与渲染线程的通信渠道
	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;

	//（2）计算包围盒
	//完成计算这个物体有多大的计算，后续要用于视锥体剔除
	//类比 Unity：Mesh.bounds / Renderer.bounds
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
	
	//（3）获取使用的材质
	//对于一个组件来说，可能会有多个材质，这个函数的作用就是把它们都返回出来
	// 类比 Unity：Renderer.materials
	virtual void GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials, bool bGetDebugMaterials) const override;

	//获取当前设置的函数
	UMaterialInterface* GetMyMaterial() const;
private:
	//可编辑变量：在编辑器里指定材质
	UPROPERTY(EditAnywhere, Category = Rendering)
	TObjectPtr<UMaterialInterface> MyMaterial;
};
