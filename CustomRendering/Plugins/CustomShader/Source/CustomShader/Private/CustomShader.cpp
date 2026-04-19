// Copyright Epic Games, Inc. All Rights Reserved.

#include "CustomShader.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#define LOCTEXT_NAMESPACE "FCustomShaderModule"

void FCustomShaderModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	// 获取插件根目录
	FString PluginDir = IPluginManager::Get().FindPlugin(TEXT("CustomShader"))->GetBaseDir();

	// 映射 Shader 路径 到 插件的 Shaders 目录（推荐）
	AddShaderSourceDirectoryMapping(TEXT("/Plugins/CustomShader"), FPaths::Combine(PluginDir, TEXT("Shaders")));
}

void FCustomShaderModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FCustomShaderModule, CustomShader)