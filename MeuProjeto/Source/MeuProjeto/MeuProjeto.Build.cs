using UnrealBuildTool;

public class MeuProjeto : ModuleRules
{
    public MeuProjeto(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Faction implementations/test fixtures intentionally use file-local
        // helpers. Compile separately so unity regrouping cannot merge scopes.
        bUseUnity = false;
        // Reflection code for this module is large enough to exhaust memory when
        // UBT packs it into the default 384 KiB generated-code unity chunks.
        // Smaller chunks keep clean and incremental builds reliable on the
        // development machine without changing runtime behavior.
        NumIncludedBytesPerUnityCPPOverride = 64 * 1024;
        PublicIncludePaths.Add(ModuleDirectory);
        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "UMG",
            "Slate",
            "SlateCore",
            "Paper2D",
            "Json",
            "JsonUtilities"
        });
    }
}
