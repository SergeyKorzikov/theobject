#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"

class FTOShadersModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
#if WITH_EDITOR
		const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders")));
		if (FPaths::DirectoryExists(Folder))
		{
			AddShaderSourceDirectoryMapping(TEXT("/TheObject"), Folder);
		}
#endif
	}
};

IMPLEMENT_MODULE(FTOShadersModule, TOShaders);
