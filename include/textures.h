// textures.h - every picture of the game, loaded ONCE at the start with loadTexture()
// (same idea as the book's ResourceManager::LoadTexture in the 2D Game chapters,
//  but with simple global variables). The image files are in assets/textures/.
#pragma once
#include "renderer.h"
#include <string>

#ifndef ASSET_DIR
#define ASSET_DIR "assets/"   // CMakeLists.txt gives the real path
#endif

// environment
unsigned int grassBlockTex, dirtTex, cobblestoneTex, fenceGateTex, oakSignTex, grassTex, skyTex;
unsigned int poplarRedTex, poplarYellowTex, poplarOrangeTex, azaleaTex, bushTex, roseBushTex;
unsigned int poppyTex, redTulipTex, orangeTulipTex, daisyTex, wildflowersTex, redMushroomTex, brownMushroomTex;
unsigned int sheepTex, babySheepTex, babyMooshroomTex, pumpkinTex;
// players and enemies
unsigned int steveTex, clericTex, ironGolemTex, skeletonTex, spiderTex, ravagerTex;
// weapons and projectiles
unsigned int swordTex, potionTex, arrowTex, windChargeTex, splashTex;
// user interface
unsigned int emeraldTex, heartTex, witheredHeartTex;
// cutscene only
unsigned int ironBlockTex, carvedPumpkinTex, surpriseTex, steveFrontTex, skeletonFrontTex, pillagerTex, houseTex;

// "environment/Oak_Sign.png" -> full path inside the assets folder
unsigned int loadGameTexture(const std::string& file, bool pixelArt = false) {
    return loadTexture((std::string(ASSET_DIR) + "textures/" + file).c_str(), pixelArt);
}

// call once after initRenderer()
void loadGameTextures() {
    // 16x16 Minecraft pictures -> pixelArt = true so they stay sharp
    grassBlockTex  = loadGameTexture("environment/BlockSprite_grass-block.png", true);
    dirtTex        = loadGameTexture("environment/dirt.jpg", true);
    cobblestoneTex = loadGameTexture("environment/BlockSprite_mossy-cobblestone.png", true);
    oakSignTex     = loadGameTexture("environment/Oak_Sign.png", true);
    grassTex       = loadGameTexture("environment/grass (between lanes).png", true);
    redMushroomTex   = loadGameTexture("environment/plants/BlockSprite_red-mushroom.png", true);
    brownMushroomTex = loadGameTexture("environment/plants/BlockSprite_brown-mushroom.png", true);
    witheredHeartTex = loadGameTexture("ui/Withered_Heart.png", true);
    splashTex        = loadGameTexture("weapons/splash effect.png", true);

    fenceGateTex = loadGameTexture("environment/Crimson_Fence_Gate_JE1_BE1.png");
    skyTex       = loadGameTexture("environment/sun.png");

    poplarRedTex    = loadGameTexture("environment/plants/Poplar_Tree_Red_Leaves.png");
    poplarYellowTex = loadGameTexture("environment/plants/Poplar_Tree_Yellow_Leaves.png");
    poplarOrangeTex = loadGameTexture("environment/plants/Poplar_Tree_Orange_Leaves.png");
    azaleaTex       = loadGameTexture("environment/plants/Azalea_Tree.png");
    bushTex         = loadGameTexture("environment/plants/Bush_JE1_BE1.png");
    roseBushTex     = loadGameTexture("environment/plants/Rose_Bush_JE4_BE3.png");
    poppyTex        = loadGameTexture("environment/plants/Poppy_JE8_BE2.png");
    redTulipTex     = loadGameTexture("environment/plants/Red_Tulip_JE7_BE2.png");
    orangeTulipTex  = loadGameTexture("environment/plants/Orange_Tulip_JE7_BE2.png");
    daisyTex        = loadGameTexture("environment/plants/Oxeye_Daisy_JE7_BE2.png");
    wildflowersTex  = loadGameTexture("environment/plants/Wildflowers_4_(S)_JE1.png");

    sheepTex         = loadGameTexture("environment/White_Sheep_JE5.png");
    babySheepTex     = loadGameTexture("environment/Baby_White_Sheep_JE4_BE7.png");
    babyMooshroomTex = loadGameTexture("environment/Baby_Brown_Mooshroom_JE5_BE4.png");
    pumpkinTex       = loadGameTexture("environment/Pumpkin_JE3.png");

    steveTex     = loadGameTexture("players.enemies/steve.png");
    clericTex    = loadGameTexture("players.enemies/Plains_Cleric.png");
    ironGolemTex = loadGameTexture("players.enemies/Iron_Golem.png");
    skeletonTex  = loadGameTexture("players.enemies/Skeleton.png");
    spiderTex    = loadGameTexture("players.enemies/spider.png");
    ravagerTex   = loadGameTexture("players.enemies/Ravager.png");

    swordTex      = loadGameTexture("weapons/Diamond_Sword.png");
    potionTex     = loadGameTexture("weapons/potion_bottle.png");
    arrowTex      = loadGameTexture("weapons/arrow.png");
    windChargeTex = loadGameTexture("weapons/Wind_Charge (for spider attack).png");

    emeraldTex = loadGameTexture("ui/Emerald.png");
    heartTex   = loadGameTexture("ui/heart.png");

    ironBlockTex     = loadGameTexture("cutscene only/Block_of_Iron.png");
    carvedPumpkinTex = loadGameTexture("cutscene only/Carved_Pumpkin.png");
    surpriseTex      = loadGameTexture("cutscene only/exclamation and question mark.png");
    steveFrontTex    = loadGameTexture("cutscene only/steve_cutscene.png");
    skeletonFrontTex = loadGameTexture("cutscene only/skeletone_cutscene.png");
    pillagerTex      = loadGameTexture("cutscene only/Pillager_cutscene.png");
    houseTex         = loadGameTexture("environment/base 2.png");
}
