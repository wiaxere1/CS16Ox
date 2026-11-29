#pragma once
#include "sdk.h"
#include <windows.h>
#include <cstdint>

namespace hl {
    struct entity_state_t {
        int entityType;
        int number;
        float msg_time;
        int messagenum;
        sdk::Vec3 origin;
        sdk::Vec3 angles;
        int modelindex;
        int sequence;
        float frame;
        int colormap;
        short skin;
        short solid;
        int effects;
        float scale;
        unsigned char eflags;
        unsigned char pad0[3];
        int rendermode;
        int renderamt;
        unsigned char rendercolor[3];
        unsigned char pad1;
        int renderfx;
        int movetype;
        float animtime;
        float framerate;
        int body;
        unsigned char controller[4];
        unsigned char blending[4];
        sdk::Vec3 velocity;
        sdk::Vec3 mins;
        sdk::Vec3 maxs;
        int aiment;
        int owner;
        float friction;
        float gravity;
        int team;
        int playerclass;
        int health;
        int spectator;
        int weaponmodel;
        int gaitsequence;
        sdk::Vec3 basevelocity;
        int usehull;
        int oldbuttons;
        int onground;
        int iStepLeft;
        float flFallVelocity;
        float fov;
        int weaponanim;
        sdk::Vec3 startpos;
        sdk::Vec3 endpos;
        float impacttime;
        float starttime;
        int iuser1, iuser2, iuser3, iuser4;
        float fuser1, fuser2, fuser3, fuser4;
        sdk::Vec3 vuser1, vuser2, vuser3, vuser4;
    };

    struct cl_entity_t {
        int index;
        int player;
        entity_state_t baseline;
        entity_state_t prevstate;
        entity_state_t curstate;
        int current_position;
        char ph[64 * 28];
        char mouth[8];
        char latched[80];
        float lastmove;
        sdk::Vec3 origin;
        sdk::Vec3 angles;
        sdk::Vec3 attachment[4];
        int trivial_accept;
        void* model;
        void* efrag;
        void* topnode;
        float syncbase;
        int visframe;
        int cvFloorColor;
    };

    struct cl_enginefunc_t {
        void* pfnSPR_Load; void* pfnSPR_Frames; void* pfnSPR_Height; void* pfnSPR_Width;
        void* pfnSPR_Set; void* pfnSPR_Draw; void* pfnSPR_DrawHoles; void* pfnSPR_DrawAdditive;
        void* pfnSPR_EnableScissor; void* pfnSPR_DisableScissor; void* pfnSPR_GetList;
        void* pfnFillRGBA; void* pfnGetScreenInfo;
        void* pfnSetCrosshair; void* pfnRegisterVariable; void* pfnGetCvarFloat; void* pfnGetCvarString;
        void* pfnAddCommand; void* pfnHookUserMsg; void* pfnServerCmd; void* pfnClientCmd;
        void* pfnGetPlayerInfo; void* pfnPlaySoundByName; void* pfnPlaySoundByIndex;
        void* pfnAngleVectors; void* pfnTextMessageGet; void* pfnDrawCharacter; void* pfnDrawConsoleString;
        void* pfnDrawSetTextColor; void* pfnDrawConsoleStringLen; void* pfnConsolePrint; void* pfnCenterPrint;
        int (__cdecl* GetWindowCenterX)(void);
        int (__cdecl* GetWindowCenterY)(void);
        void (__cdecl* GetViewAngles)(float*);
        void (__cdecl* SetViewAngles)(float*);
        int (__cdecl* GetMaxClients)(void);
        void* Cvar_SetValue; void* Cmd_Argc; void* Cmd_Argv; void* Con_Printf; void* Con_DPrintf;
        void* Con_NPrintf; void* Con_NXPrintf; void* PhysInfo_ValueForKey; void* ServerInfo_ValueForKey;
        void* GetClientMaxspeed; void* CheckParm; void* Key_Event; void* GetMousePosition; void* IsNoClipping;
        cl_entity_t* (__cdecl* GetLocalPlayer)(void);
        void* GetViewModel;
        cl_entity_t* (__cdecl* GetEntityByIndex)(int);
        float (__cdecl* GetClientTime)(void);
    };
}

namespace engine {
    bool Init();
    hl::cl_enginefunc_t* Eng();
    hl::cl_entity_t* GetEntity(int idx);
    hl::cl_entity_t* GetLocal();
    int MaxClients();
    const char* StatusNote();
}