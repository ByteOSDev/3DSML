#include "model_viewer.hpp"
#include "ui.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cerrno>
#include <climits>
#include <dirent.h>
#include <sys/stat.h>

#include "../build/model_viewer_shbin.h"

namespace
{
    constexpr unsigned MAX_SOURCE = 2048;
    constexpr unsigned MAX_OUTPUT = 4096;
    constexpr unsigned MAX_MODELS = 32;
    constexpr const char* MODEL_DIR = "sdmc:/3ds/3DSML/models/";

    struct Vec3 { float x, y, z; };
    struct Vertex { float x, y, z, r, g, b, a; };

    Vec3 positions[MAX_SOURCE];
    Vec3 normals[MAX_SOURCE];
    float texcoords[MAX_SOURCE][2];
    Vertex outputVertices[MAX_OUTPUT];
    char modelNames[MAX_MODELS][64];
    unsigned modelCount = 0;
    unsigned selectedModel = 0;
    unsigned vertexCount = 0;
    char loadedName[64] = "Built-in cube";
    float angleX = 0.32f;
    float angleY = 0.55f;
    float materialR = 0.72f, materialG = 0.78f, materialB = 0.96f;
    bool initialized = false;
    DVLB_s* shaderDvlb = nullptr;
    shaderProgram_s shaderProgram = {};
    int projectionLocation = -1;
    int modelViewLocation = -1;
    C3D_Mtx projection = {};
    void* vertexBuffer = nullptr;

    float Clamp(float value)
    {
        if (!std::isfinite(value)) return 0.0f;
        return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
    }

    Vec3 Subtract(const Vec3& a, const Vec3& b)
    {
        return {a.x-b.x, a.y-b.y, a.z-b.z};
    }

    Vec3 Cross(const Vec3& a, const Vec3& b)
    {
        return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    }

    Vec3 Normalize(Vec3 value)
    {
        const float length = std::sqrt(value.x*value.x + value.y*value.y + value.z*value.z);
        if (length < 0.00001f) return {0.0f, 0.0f, 1.0f};
        return {value.x/length, value.y/length, value.z/length};
    }

    int ResolveIndex(int index, unsigned count)
    {
        const long long value = index;
        if (value > 0) return value <= static_cast<long long>(count) ? static_cast<int>(value - 1) : -1;
        if (value < 0) return -value <= static_cast<long>(count) ?
            static_cast<int>(static_cast<long>(count) + value) : -1;
        return -1;
    }

    void AddVertex(const Vec3& position, const Vec3& normal)
    {
        if (vertexCount >= MAX_OUTPUT) return;
        const Vec3 light = Normalize({-0.35f, 0.55f, 1.0f});
        const float diffuse = Clamp(0.30f + 0.70f *
            std::max(0.0f, normal.x*light.x + normal.y*light.y + normal.z*light.z));
        Vertex& vertex = outputVertices[vertexCount++];
        vertex = {position.x, position.y, position.z,
            Clamp(materialR*diffuse), Clamp(materialG*diffuse),
            Clamp(materialB*diffuse), 1.0f};
    }

    void UploadVertices()
    {
        if (vertexBuffer && vertexCount)
            std::memcpy(vertexBuffer, outputVertices, vertexCount * sizeof(Vertex));
    }

    void LoadBuiltInCube()
    {
        vertexCount = 0;
        materialR = 0.72f; materialG = 0.78f; materialB = 0.96f;
        const Vec3 p[] = {
            {-1,-1, 1},{1,-1, 1},{1,1,1},{-1,1,1},
            {1,-1,-1},{-1,-1,-1},{-1,1,-1},{1,1,-1}
        };
        const unsigned faces[][6] = {
            {0,1,2,0,2,3},{4,5,6,4,6,7},{5,0,3,5,3,6},
            {1,4,7,1,7,2},{3,2,7,3,7,6},{5,4,1,5,1,0}
        };
        for (unsigned face=0; face<6; ++face)
        {
            const Vec3 normal = Normalize(Cross(Subtract(p[faces[face][1]],p[faces[face][0]]),
                Subtract(p[faces[face][2]],p[faces[face][0]])));
            for (unsigned i=0; i<6; ++i) AddVertex(p[faces[face][i]], normal);
        }
        std::snprintf(loadedName, sizeof(loadedName), "Built-in cube");
        UploadVertices();
    }

    bool ParseFaceIndex(const char* token, int& position, int& texcoord, int& normal)
    {
        position = texcoord = normal = 0;
        if (!token || !*token)
            return false;

        const char* cursor = token;
        const auto parseIndex = [](const char*& value, int& output, bool required) -> bool
        {
            if (!*value || *value == '/')
                return !required;
            errno = 0;
            char* end = nullptr;
            const long parsed = std::strtol(value, &end, 10);
            if (end == value || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
                return false;
            output = static_cast<int>(parsed);
            value = end;
            return output != 0;
        };

        if (!parseIndex(cursor, position, true))
            return false;
        if (*cursor == '/')
        {
            ++cursor;
            if (*cursor == '/')
            {
                ++cursor;
                if (!parseIndex(cursor, normal, true))
                    return false;
            }
            else
            {
                if (!parseIndex(cursor, texcoord, true))
                    return false;
                if (*cursor == '/')
                {
                    ++cursor;
                    if (!parseIndex(cursor, normal, true))
                        return false;
                }
            }
        }
        return *cursor == '\0';
    }

    void LoadMaterial(const char* objPath, const char* materialFile)
    {
        char path[256];
        const char* slash = std::strrchr(objPath, '/');
        const unsigned prefix = slash ? static_cast<unsigned>(slash - objPath + 1) : 0;
        if (prefix + std::strlen(materialFile) >= sizeof(path)) return;
        std::memcpy(path, objPath, prefix);
        std::snprintf(path + prefix, sizeof(path) - prefix, "%s", materialFile);
        FILE* file = std::fopen(path, "r");
        if (!file) return;
        char line[256];
        while (std::fgets(line, sizeof(line), file))
        {
            float r, g, b;
            if (std::sscanf(line, "Kd %f %f %f", &r, &g, &b) == 3)
            {
                materialR = Clamp(r); materialG = Clamp(g); materialB = Clamp(b);
                break;
            }
        }
        std::fclose(file);
    }

    bool LoadObj(const char* path)
    {
        FILE* file = std::fopen(path, "r");
        if (!file) return false;
        std::fseek(file,0,SEEK_END);
        const long fileSize=std::ftell(file);
        std::rewind(file);
        if (fileSize<=0 || fileSize>512L*1024L)
        {
            std::fclose(file);
            return false;
        }
        unsigned positionCount=0, normalCount=0, texcoordCount=0;
        vertexCount=0;
        materialR=0.72f; materialG=0.78f; materialB=0.96f;
        char line[1024];
        while (std::fgets(line, sizeof(line), file))
        {
            if (line[0]=='v' && line[1]==' ')
            {
                if (positionCount >= MAX_SOURCE) continue;
                Vec3 p={};
                if (std::sscanf(line+2,"%f %f %f",&p.x,&p.y,&p.z)==3 &&
                    std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
                    std::fabs(p.x) <= 1000000.0f && std::fabs(p.y) <= 1000000.0f &&
                    std::fabs(p.z) <= 1000000.0f)
                    positions[positionCount++]=p;
            }
            else if (line[0]=='v' && line[1]=='n')
            {
                if (normalCount >= MAX_SOURCE) continue;
                Vec3 n={};
                if (std::sscanf(line+3,"%f %f %f",&n.x,&n.y,&n.z)==3 &&
                    std::isfinite(n.x) && std::isfinite(n.y) && std::isfinite(n.z) &&
                    std::fabs(n.x) <= 1000000.0f && std::fabs(n.y) <= 1000000.0f &&
                    std::fabs(n.z) <= 1000000.0f)
                    normals[normalCount++]=n;
            }
            else if (line[0]=='v' && line[1]=='t')
            {
                if (texcoordCount >= MAX_SOURCE) continue;
                float u=0.0f,v=0.0f;
                if (std::sscanf(line+3,"%f %f",&u,&v)==2 && std::isfinite(u) && std::isfinite(v))
                {
                    texcoords[texcoordCount][0]=u;
                    texcoords[texcoordCount][1]=v;
                    ++texcoordCount;
                }
            }
            else if (line[0]=='m' && std::strncmp(line,"mtllib ",7)==0)
            {
                char materialFile[160]={};
                if (std::sscanf(line+7,"%159s",materialFile)==1) LoadMaterial(path,materialFile);
            }
            else if (line[0]=='f' && line[1]==' ')
            {
                int facePositions[32], faceNormals[32], faceCount=0;
                char* token=std::strtok(line+2," \t\r\n");
                while (token && faceCount<32)
                {
                    int pi,ti,ni;
                    if (!ParseFaceIndex(token,pi,ti,ni)) break;
                    facePositions[faceCount]=ResolveIndex(pi,positionCount);
                    faceNormals[faceCount]=ResolveIndex(ni,normalCount);
                    if (facePositions[faceCount]<0) break;
                    ++faceCount;
                    token=std::strtok(nullptr," \t\r\n");
                }
                for (int tri=1; tri+1<faceCount && vertexCount+3<=MAX_OUTPUT; ++tri)
                {
                    const int ids[3]={facePositions[0],facePositions[tri],facePositions[tri+1]};
                    const Vec3 faceNormal=Normalize(Cross(Subtract(positions[ids[1]],positions[ids[0]]),
                        Subtract(positions[ids[2]],positions[ids[0]])));
                    for (int corner=0; corner<3; ++corner)
                    {
                        const int normalIndex=faceNormals[corner==0?0:(corner==1?tri:tri+1)];
                        const Vec3 n=normalIndex>=0?Normalize(normals[normalIndex]):faceNormal;
                        AddVertex(positions[ids[corner]],n);
                    }
                }
            }
        }
        std::fclose(file);
        if (vertexCount<3) return false;

        // Center and normalize the imported mesh so differently-sized OBJ files fit the viewer.
        Vec3 minimum=positions[0], maximum=positions[0];
        for (unsigned i=1;i<positionCount;++i)
        {
            minimum.x=std::min(minimum.x,positions[i].x); minimum.y=std::min(minimum.y,positions[i].y);
            minimum.z=std::min(minimum.z,positions[i].z); maximum.x=std::max(maximum.x,positions[i].x);
            maximum.y=std::max(maximum.y,positions[i].y); maximum.z=std::max(maximum.z,positions[i].z);
        }
        const float cx=(minimum.x+maximum.x)*0.5f, cy=(minimum.y+maximum.y)*0.5f;
        const float cz=(minimum.z+maximum.z)*0.5f;
        const float extent=std::max(maximum.x-minimum.x,std::max(maximum.y-minimum.y,maximum.z-minimum.z));
        const float scale=extent>0.0001f?2.0f/extent:1.0f;
        for (unsigned i=0;i<vertexCount;++i)
        {
            outputVertices[i].x=(outputVertices[i].x-cx)*scale;
            outputVertices[i].y=(outputVertices[i].y-cy)*scale;
            outputVertices[i].z=(outputVertices[i].z-cz)*scale;
        }
        const char* base=std::strrchr(path,'/');
        std::snprintf(loadedName,sizeof(loadedName),"%.63s",base?base+1:path);
        UploadVertices();
        return true;
    }

    void ScanModels()
    {
        modelCount=1;
        std::snprintf(modelNames[0],sizeof(modelNames[0]),"Built-in cube");
        mkdir("sdmc:/3ds",0777);
        mkdir("sdmc:/3ds/3DSML",0777);
        mkdir(MODEL_DIR,0777);
        DIR* dir=opendir(MODEL_DIR);
        if (!dir) return;
        struct dirent* entry;
        while ((entry=readdir(dir)) && modelCount<MAX_MODELS)
        {
            const char* dot=std::strrchr(entry->d_name,'.');
            if (!dot || (std::strcmp(dot,".obj")!=0 && std::strcmp(dot,".OBJ")!=0)) continue;
            char candidatePath[256] = {};
            std::snprintf(candidatePath,sizeof(candidatePath),"%s%.63s",MODEL_DIR,entry->d_name);
            struct stat modelInfo = {};
            if (stat(candidatePath,&modelInfo)!=0 || !S_ISREG(modelInfo.st_mode)) continue;
            std::snprintf(modelNames[modelCount],sizeof(modelNames[modelCount]),"%.63s",entry->d_name);
            ++modelCount;
        }
        closedir(dir);
        if (selectedModel >= modelCount) selectedModel = 0;
    }

    bool LoadSelected()
    {
        if (selectedModel==0) { LoadBuiltInCube(); return true; }
        char path[256];
        std::snprintf(path,sizeof(path),"%s%s",MODEL_DIR,modelNames[selectedModel]);
        if (!LoadObj(path)) return false;
        return true;
    }
}

namespace ModelViewer
{
    bool Initialize()
    {
        if (initialized) return true;
        shaderDvlb=DVLB_ParseFile((u32*)model_viewer_shbin,model_viewer_shbin_size);
        if (!shaderDvlb) return false;
        shaderProgramInit(&shaderProgram);
        shaderProgramSetVsh(&shaderProgram,&shaderDvlb->DVLE[0]);
        C3D_BindProgram(&shaderProgram);
        projectionLocation=shaderInstanceGetUniformLocation(shaderProgram.vertexShader,"projection");
        modelViewLocation=shaderInstanceGetUniformLocation(shaderProgram.vertexShader,"modelView");
        C3D_AttrInfo* attributes=C3D_GetAttrInfo();
        AttrInfo_Init(attributes);
        AttrInfo_AddLoader(attributes,0,GPU_FLOAT,3);
        AttrInfo_AddLoader(attributes,1,GPU_FLOAT,4);
        C3D_TexEnv* environment=C3D_GetTexEnv(0);
        C3D_TexEnvInit(environment);
        C3D_TexEnvSrc(environment,C3D_Both,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(environment,C3D_Both,GPU_REPLACE);
        Mtx_PerspTilt(&projection,45.0f*3.14159265f/180.0f,400.0f/240.0f,0.1f,100.0f,false);
        vertexBuffer=linearAlloc(sizeof(Vertex)*MAX_OUTPUT);
        if (!vertexBuffer)
        {
            shaderProgramFree(&shaderProgram); DVLB_Free(shaderDvlb); shaderDvlb=nullptr;
            return false;
        }
        C3D_BufInfo* bufferInfo=C3D_GetBufInfo();
        BufInfo_Init(bufferInfo);
        BufInfo_Add(bufferInfo,vertexBuffer,sizeof(Vertex),2,0x10);
        ScanModels();
        LoadBuiltInCube();
        initialized=true;
        return true;
    }

    void Shutdown()
    {
        if (!initialized) return;
        if (vertexBuffer) linearFree(vertexBuffer);
        vertexBuffer=nullptr;
        shaderProgramFree(&shaderProgram);
        DVLB_Free(shaderDvlb);
        shaderDvlb=nullptr;
        initialized=false;
    }

    void Render(C3D_RenderTarget* target,float eyeOffset)
    {
        if (!Initialize() || !target) return;
        C3D_FrameDrawOn(target);
        C3D_BindProgram(&shaderProgram);
        C3D_AttrInfo* attributes=C3D_GetAttrInfo();
        AttrInfo_Init(attributes);
        AttrInfo_AddLoader(attributes,0,GPU_FLOAT,3);
        AttrInfo_AddLoader(attributes,1,GPU_FLOAT,4);
        C3D_BufInfo* bufferInfo=C3D_GetBufInfo();
        BufInfo_Init(bufferInfo);
        BufInfo_Add(bufferInfo,vertexBuffer,sizeof(Vertex),2,0x10);
        C3D_TexEnv* environment=C3D_GetTexEnv(0);
        C3D_TexEnvInit(environment);
        C3D_TexEnvSrc(environment,C3D_Both,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(environment,C3D_Both,GPU_REPLACE);
        C3D_DepthMap(true,-1.0f,0.0f);
        C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);
        C3D_CullFace(GPU_CULL_NONE);
        C3D_Mtx modelView;
        Mtx_Identity(&modelView);
        Mtx_Translate(&modelView,eyeOffset,0.0f,-3.5f,true);
        Mtx_RotateX(&modelView,angleX,true);
        Mtx_RotateY(&modelView,angleY,true);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projectionLocation,&projection);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,modelViewLocation,&modelView);
        C3D_DrawArrays(GPU_TRIANGLES,0,vertexCount);
    }

    void DrawInfo()
    {
        const UI::Palette& colors=UI::Colors();
        UI::FillRect(12,34,184,58,colors.panel);
        UI::DrawText("3D Model Viewer",20,42,0.62f,colors.ink);
        UI::DrawText(loadedName,20,67,0.40f,colors.accentDark);
        UI::DrawText("Use the 3D slider for depth",18,211,0.40f,colors.accentDark);
    }

    void DrawControls()
    {
        const UI::Palette& colors=UI::Colors();
        UI::DrawText("Models on SD",14,12,0.66f,colors.ink);
        UI::DrawText("Folder: sdmc:/3ds/3DSML/models/",14,39,0.31f,colors.muted);
        const unsigned first=selectedModel>5?selectedModel-5:0;
        for (unsigned row=0;row<6 && first+row<modelCount;++row)
        {
            const unsigned index=first+row;
            const float y=66.0f+row*23.0f;
            if (index==selectedModel) UI::DrawSelection(10,y-3,300,21);
            UI::DrawText(modelNames[index],18,y,0.40f,index==selectedModel?colors.panel:colors.ink);
        }
        UI::DrawText("Up/Down Select  Left/Right Rotate",10,207,0.30f,colors.accentDark);
        UI::DrawText("A Load  X Rescan  B Back",10,223,0.30f,colors.accentDark);
    }

    bool Update(u32 pressed,bool touchPressed,const touchPosition& touch)
    {
        if (!Initialize())
        {
            UI::ShowPopup("3D Viewer unavailable","The Citro3D model shader could not be initialized.");
            return false;
        }
        if (pressed&KEY_B) return false;
        if ((pressed&KEY_UP) && selectedModel>0) --selectedModel;
        if ((pressed&KEY_DOWN) && selectedModel+1<modelCount) ++selectedModel;
        if (pressed&KEY_LEFT) angleY-=0.10f;
        if (pressed&KEY_RIGHT) angleY+=0.10f;
        if (pressed&KEY_X) ScanModels();
        if (touchPressed && touch.py>=63 && touch.py<204)
        {
            const unsigned row=(static_cast<unsigned>(touch.py)-63)/23;
            const unsigned first=selectedModel>5?selectedModel-5:0;
            if (first+row<modelCount) selectedModel=first+row;
        }
        if (pressed&KEY_A || (touchPressed && touch.py>=63 && touch.py<204))
        {
            if (!LoadSelected())
            {
                LoadBuiltInCube();
                UI::ShowPopup("Model load failed","Check that the OBJ file has valid vertices and faces.");
            }
        }
        return true;
    }
}
