# Cleanup

The following thing were cleaned up:

1. Add binary directoriest to .gitignore
2. Remove binaries executables from project
3. a) Rename `sources` to `data` directory.
   b) Update .vcxproject include assets path. i.e. `<None Include="sources\shaders\SkyboxFrag.glsl" />` to `<None Include="data\shaders\SkyboxFrag.glsl" />`
   c) Cleanup code using asset names to match. i.e. `setMeshTextureFile(chunk.opaqueMeshObj, "sources/textures/all.png");` to `setMeshTextureFile(chunk.opaqueMeshObj, "data/textures/all.png");`
4. Make build directory
5. Move MSVC Solution and Project files to build\
   a) Fix include dirs: Properties > C++ > General > Additional Include Directories > `$(SolutionDir)..\GLFW\include;$(SolutionDir)..\GLEW\include;$(SolutionDir)..\;$(SolutionDir)..\stb\;$(SolutionDir)..\source\;%(AdditionalIncludeDirectories)`
   b) Fix linker dirs: Properties > Linker > General > Additional Library Directories > `$(SolutionDir)..\GLFW\lib-vc2022;$(SolutionDir)..\GLEW\lib\Release\x64;%(AdditionalLibraryDirectories)`
   c) Fix debugging dir: Properties > Debugging > Working Directory > `$(ProjectDir)..\`

Cleanup shader source to always have #version at the head
Cleanup shader source to always list the file name as a comment at the top

Cleanup shader root path
* Indent source path strings
* Remove common root path

From:

```c
const char* shaderPathSkyBoxVert = "sources/shaders/SkyboxVertex.glsl";
const char* shaderPathSkyBoxFrag = "sources/shaders/SkyboxFrag.glsl";
const char* shaderPathLightVert = "sources/shaders/LightVertex.glsl";
const char* shaderPathLightFrag = "sources/shaders/LightFrag.glsl";
const char* shaderPathMainVert = "sources/shaders/MainVertex.glsl";
const char* shaderPathMainFrag = "sources/shaders/MainFrag.glsl";
const char* shaderPathDepthVert = "sources/shaders/DepthShadowVertex.glsl";
const char* shaderPathDepthFrag = "sources/shaders/DepthShadowFrag.glsl";
```

To:

```c
const char* shaderPathSkyBoxVert = "SkyboxVertex.glsl";
const char* shaderPathSkyBoxFrag = "SkyboxFrag.glsl";
const char* shaderPathLightVert  = "LightVertex.glsl";
const char* shaderPathLightFrag  = "LightFrag.glsl";
const char* shaderPathMainVert   = "MainVertex.glsl";
const char* shaderPathMainFrag   = "MainFrag.glsl";
const char* shaderPathDepthVert  = "DepthShadowVertex.glsl";
const char* shaderPathDepthFrag  = "DepthShadowFrag.glsl";
```

Since this data is tied together we can put it in struct:

```c
    struct ShaderSource_t {
        const char *pVertexFileName;
        const char *pFragmentFileName;
    };

    ShaderSource_t gaShaderSources[ NUM_SHADERS ] = {
          { "SkyboxVertex.glsl"     , "SkyboxFrag.glsl"      } // SHADER_SKYBOX
        , { "LightVertex.glsl"      , "LightFrag.glsl"       } // SHADER_LIGHT
        , { "MainVertex.glsl"       , "MainFrag.glsl"        } // SHADER_TERRAIN_SANS_SHADOW
        , { "DepthShadowVertex.glsl", "DepthShadowFrag.glsl" } // SHADER_TERRAIN_WITH_SHADOW
    };
```
