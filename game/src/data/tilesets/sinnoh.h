// Converted from the maps of Pokémon Platinum. See CREDITS.md.
#if IS_DPPT

static const u32 sTiles_SinnohHouseA[] = INCGFX_U32("data/tilesets/primary/sinnoh/house/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohHouse[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/house/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohHouseA[] = INCBIN_U16("data/tilesets/primary/sinnoh/house/metatiles.bin");
static const u16 sMetatileAttributes_SinnohHouseA[] = INCBIN_U16("data/tilesets/primary/sinnoh/house/metatile_attributes.bin");
const struct Tileset gTileset_SinnohHouseA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohHouseA,
    .palettes = sPalettes_SinnohHouse,
    .metatiles = sMetatiles_SinnohHouseA,
    .metatileAttributes = sMetatileAttributes_SinnohHouseA,
    .callback = NULL,
};

static const u32 sTiles_SinnohHouseB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/house/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohHouseB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/house/metatiles.bin");
static const u16 sMetatileAttributes_SinnohHouseB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/house/metatile_attributes.bin");
const struct Tileset gTileset_SinnohHouseB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohHouseB,
    .palettes = sPalettes_SinnohHouse,
    .metatiles = sMetatiles_SinnohHouseB,
    .metatileAttributes = sMetatileAttributes_SinnohHouseB,
    .callback = NULL,
};

static const u32 sTiles_SinnohLakeVerityA[] = INCGFX_U32("data/tilesets/primary/sinnoh/lake_verity/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohLakeVerity[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/lake_verity/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohLakeVerityA[] = INCBIN_U16("data/tilesets/primary/sinnoh/lake_verity/metatiles.bin");
static const u16 sMetatileAttributes_SinnohLakeVerityA[] = INCBIN_U16("data/tilesets/primary/sinnoh/lake_verity/metatile_attributes.bin");
const struct Tileset gTileset_SinnohLakeVerityA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohLakeVerityA,
    .palettes = sPalettes_SinnohLakeVerity,
    .metatiles = sMetatiles_SinnohLakeVerityA,
    .metatileAttributes = sMetatileAttributes_SinnohLakeVerityA,
    .callback = NULL,
};

static const u32 sTiles_SinnohLakeVerityB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/lake_verity/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohLakeVerityB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/lake_verity/metatiles.bin");
static const u16 sMetatileAttributes_SinnohLakeVerityB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/lake_verity/metatile_attributes.bin");
const struct Tileset gTileset_SinnohLakeVerityB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohLakeVerityB,
    .palettes = sPalettes_SinnohLakeVerity,
    .metatiles = sMetatiles_SinnohLakeVerityB,
    .metatileAttributes = sMetatileAttributes_SinnohLakeVerityB,
    .callback = NULL,
};

static const u32 sTiles_SinnohMartA[] = INCGFX_U32("data/tilesets/primary/sinnoh/mart/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohMart[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/mart/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohMartA[] = INCBIN_U16("data/tilesets/primary/sinnoh/mart/metatiles.bin");
static const u16 sMetatileAttributes_SinnohMartA[] = INCBIN_U16("data/tilesets/primary/sinnoh/mart/metatile_attributes.bin");
const struct Tileset gTileset_SinnohMartA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohMartA,
    .palettes = sPalettes_SinnohMart,
    .metatiles = sMetatiles_SinnohMartA,
    .metatileAttributes = sMetatileAttributes_SinnohMartA,
    .callback = NULL,
};

static const u32 sTiles_SinnohMartB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/mart/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohMartB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/mart/metatiles.bin");
static const u16 sMetatileAttributes_SinnohMartB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/mart/metatile_attributes.bin");
const struct Tileset gTileset_SinnohMartB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohMartB,
    .palettes = sPalettes_SinnohMart,
    .metatiles = sMetatiles_SinnohMartB,
    .metatileAttributes = sMetatileAttributes_SinnohMartB,
    .callback = NULL,
};

static const u32 sTiles_SinnohPokemonCenter1FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/pokemon_center_1f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohPokemonCenter1F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohPokemonCenter1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohPokemonCenter1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/pokemon_center_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohPokemonCenter1FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohPokemonCenter1FA,
    .palettes = sPalettes_SinnohPokemonCenter1F,
    .metatiles = sMetatiles_SinnohPokemonCenter1FA,
    .metatileAttributes = sMetatileAttributes_SinnohPokemonCenter1FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohPokemonCenter1FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/pokemon_center_1f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohPokemonCenter1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/pokemon_center_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohPokemonCenter1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/pokemon_center_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohPokemonCenter1FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohPokemonCenter1FB,
    .palettes = sPalettes_SinnohPokemonCenter1F,
    .metatiles = sMetatiles_SinnohPokemonCenter1FB,
    .metatileAttributes = sMetatileAttributes_SinnohPokemonCenter1FB,
    .callback = NULL,
};

static const u32 sTiles_SinnohRoute201A[] = INCGFX_U32("data/tilesets/primary/sinnoh/route201/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohRoute201[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/route201/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohRoute201A[] = INCBIN_U16("data/tilesets/primary/sinnoh/route201/metatiles.bin");
static const u16 sMetatileAttributes_SinnohRoute201A[] = INCBIN_U16("data/tilesets/primary/sinnoh/route201/metatile_attributes.bin");
const struct Tileset gTileset_SinnohRoute201A =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohRoute201A,
    .palettes = sPalettes_SinnohRoute201,
    .metatiles = sMetatiles_SinnohRoute201A,
    .metatileAttributes = sMetatileAttributes_SinnohRoute201A,
    .callback = NULL,
};

static const u32 sTiles_SinnohRoute201B[] = INCGFX_U32("data/tilesets/secondary/sinnoh/route201/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohRoute201B[] = INCBIN_U16("data/tilesets/secondary/sinnoh/route201/metatiles.bin");
static const u16 sMetatileAttributes_SinnohRoute201B[] = INCBIN_U16("data/tilesets/secondary/sinnoh/route201/metatile_attributes.bin");
const struct Tileset gTileset_SinnohRoute201B =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohRoute201B,
    .palettes = sPalettes_SinnohRoute201,
    .metatiles = sMetatiles_SinnohRoute201B,
    .metatileAttributes = sMetatileAttributes_SinnohRoute201B,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownA[] = INCGFX_U32("data/tilesets/primary/sinnoh/sandgem_town/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohSandgemTown[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohSandgemTownA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohSandgemTownA,
    .palettes = sPalettes_SinnohSandgemTown,
    .metatiles = sMetatiles_SinnohSandgemTownA,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownA,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/sandgem_town/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohSandgemTownB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohSandgemTownB,
    .palettes = sPalettes_SinnohSandgemTown,
    .metatiles = sMetatiles_SinnohSandgemTownB,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownB,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownAssistantsHouse1FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohSandgemTownAssistantsHouse1F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohSandgemTownAssistantsHouse1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownAssistantsHouse1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownAssistantsHouse1FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohSandgemTownAssistantsHouse1FA,
    .palettes = sPalettes_SinnohSandgemTownAssistantsHouse1F,
    .metatiles = sMetatiles_SinnohSandgemTownAssistantsHouse1FA,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownAssistantsHouse1FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownAssistantsHouse1FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/sandgem_town_assistants_house_1f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohSandgemTownAssistantsHouse1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town_assistants_house_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownAssistantsHouse1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town_assistants_house_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownAssistantsHouse1FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohSandgemTownAssistantsHouse1FB,
    .palettes = sPalettes_SinnohSandgemTownAssistantsHouse1F,
    .metatiles = sMetatiles_SinnohSandgemTownAssistantsHouse1FB,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownAssistantsHouse1FB,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownAssistantsHouse2FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohSandgemTownAssistantsHouse2F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohSandgemTownAssistantsHouse2FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownAssistantsHouse2FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town_assistants_house_2f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownAssistantsHouse2FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohSandgemTownAssistantsHouse2FA,
    .palettes = sPalettes_SinnohSandgemTownAssistantsHouse2F,
    .metatiles = sMetatiles_SinnohSandgemTownAssistantsHouse2FA,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownAssistantsHouse2FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownAssistantsHouse2FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/sandgem_town_assistants_house_2f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohSandgemTownAssistantsHouse2FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town_assistants_house_2f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownAssistantsHouse2FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town_assistants_house_2f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownAssistantsHouse2FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohSandgemTownAssistantsHouse2FB,
    .palettes = sPalettes_SinnohSandgemTownAssistantsHouse2F,
    .metatiles = sMetatiles_SinnohSandgemTownAssistantsHouse2FB,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownAssistantsHouse2FB,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownLabA[] = INCGFX_U32("data/tilesets/primary/sinnoh/sandgem_town_lab/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohSandgemTownLab[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohSandgemTownLabA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownLabA[] = INCBIN_U16("data/tilesets/primary/sinnoh/sandgem_town_lab/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownLabA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohSandgemTownLabA,
    .palettes = sPalettes_SinnohSandgemTownLab,
    .metatiles = sMetatiles_SinnohSandgemTownLabA,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownLabA,
    .callback = NULL,
};

static const u32 sTiles_SinnohSandgemTownLabB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/sandgem_town_lab/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohSandgemTownLabB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town_lab/metatiles.bin");
static const u16 sMetatileAttributes_SinnohSandgemTownLabB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/sandgem_town_lab/metatile_attributes.bin");
const struct Tileset gTileset_SinnohSandgemTownLabB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohSandgemTownLabB,
    .palettes = sPalettes_SinnohSandgemTownLab,
    .metatiles = sMetatiles_SinnohSandgemTownLabB,
    .metatileAttributes = sMetatileAttributes_SinnohSandgemTownLabB,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownA[] = INCGFX_U32("data/tilesets/primary/sinnoh/twinleaf_town/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohTwinleafTown[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohTwinleafTownA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohTwinleafTownA,
    .palettes = sPalettes_SinnohTwinleafTown,
    .metatiles = sMetatiles_SinnohTwinleafTownA,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownA,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/twinleaf_town/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohTwinleafTownB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohTwinleafTownB,
    .palettes = sPalettes_SinnohTwinleafTown,
    .metatiles = sMetatiles_SinnohTwinleafTownB,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownB,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownPlayersHouse1FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohTwinleafTownPlayersHouse1F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohTwinleafTownPlayersHouse1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownPlayersHouse1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownPlayersHouse1FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohTwinleafTownPlayersHouse1FA,
    .palettes = sPalettes_SinnohTwinleafTownPlayersHouse1F,
    .metatiles = sMetatiles_SinnohTwinleafTownPlayersHouse1FA,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownPlayersHouse1FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownPlayersHouse1FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/twinleaf_town_players_house_1f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohTwinleafTownPlayersHouse1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_players_house_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownPlayersHouse1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_players_house_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownPlayersHouse1FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohTwinleafTownPlayersHouse1FB,
    .palettes = sPalettes_SinnohTwinleafTownPlayersHouse1F,
    .metatiles = sMetatiles_SinnohTwinleafTownPlayersHouse1FB,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownPlayersHouse1FB,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownPlayersHouse2FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohTwinleafTownPlayersHouse2F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohTwinleafTownPlayersHouse2FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownPlayersHouse2FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_players_house_2f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownPlayersHouse2FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohTwinleafTownPlayersHouse2FA,
    .palettes = sPalettes_SinnohTwinleafTownPlayersHouse2F,
    .metatiles = sMetatiles_SinnohTwinleafTownPlayersHouse2FA,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownPlayersHouse2FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownPlayersHouse2FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/twinleaf_town_players_house_2f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohTwinleafTownPlayersHouse2FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_players_house_2f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownPlayersHouse2FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_players_house_2f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownPlayersHouse2FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohTwinleafTownPlayersHouse2FB,
    .palettes = sPalettes_SinnohTwinleafTownPlayersHouse2F,
    .metatiles = sMetatiles_SinnohTwinleafTownPlayersHouse2FB,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownPlayersHouse2FB,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownRivalsHouse1FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohTwinleafTownRivalsHouse1F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohTwinleafTownRivalsHouse1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownRivalsHouse1FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownRivalsHouse1FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohTwinleafTownRivalsHouse1FA,
    .palettes = sPalettes_SinnohTwinleafTownRivalsHouse1F,
    .metatiles = sMetatiles_SinnohTwinleafTownRivalsHouse1FA,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownRivalsHouse1FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownRivalsHouse1FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/twinleaf_town_rivals_house_1f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohTwinleafTownRivalsHouse1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_rivals_house_1f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownRivalsHouse1FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_rivals_house_1f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownRivalsHouse1FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohTwinleafTownRivalsHouse1FB,
    .palettes = sPalettes_SinnohTwinleafTownRivalsHouse1F,
    .metatiles = sMetatiles_SinnohTwinleafTownRivalsHouse1FB,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownRivalsHouse1FB,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownRivalsHouse2FA[] = INCGFX_U32("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/tiles.png", ".4bpp.smol");
static const u16 ALIGNED(4) sPalettes_SinnohTwinleafTownRivalsHouse2F[][16] =
{
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/00.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/01.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/02.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/03.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/04.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/05.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/06.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/07.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/08.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/09.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/10.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/11.pal", ".gbapal"),
    INCGFX_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/palettes/12.pal", ".gbapal"),
};
static const u16 sMetatiles_SinnohTwinleafTownRivalsHouse2FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownRivalsHouse2FA[] = INCBIN_U16("data/tilesets/primary/sinnoh/twinleaf_town_rivals_house_2f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownRivalsHouse2FA =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = sTiles_SinnohTwinleafTownRivalsHouse2FA,
    .palettes = sPalettes_SinnohTwinleafTownRivalsHouse2F,
    .metatiles = sMetatiles_SinnohTwinleafTownRivalsHouse2FA,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownRivalsHouse2FA,
    .callback = NULL,
};

static const u32 sTiles_SinnohTwinleafTownRivalsHouse2FB[] = INCGFX_U32("data/tilesets/secondary/sinnoh/twinleaf_town_rivals_house_2f/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohTwinleafTownRivalsHouse2FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_rivals_house_2f/metatiles.bin");
static const u16 sMetatileAttributes_SinnohTwinleafTownRivalsHouse2FB[] = INCBIN_U16("data/tilesets/secondary/sinnoh/twinleaf_town_rivals_house_2f/metatile_attributes.bin");
const struct Tileset gTileset_SinnohTwinleafTownRivalsHouse2FB =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohTwinleafTownRivalsHouse2FB,
    .palettes = sPalettes_SinnohTwinleafTownRivalsHouse2F,
    .metatiles = sMetatiles_SinnohTwinleafTownRivalsHouse2FB,
    .metatileAttributes = sMetatileAttributes_SinnohTwinleafTownRivalsHouse2FB,
    .callback = NULL,
};

// Mossdeep's tiles and colors, with a bell tower drawn for this town
static const u32 sTiles_SinnohLarkspire[] = INCGFX_U32("data/tilesets/secondary/sinnoh/larkspire/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohLarkspire[] = INCBIN_U16("data/tilesets/secondary/sinnoh/larkspire/metatiles.bin");
static const u16 sMetatileAttributes_SinnohLarkspire[] = INCBIN_U16("data/tilesets/secondary/sinnoh/larkspire/metatile_attributes.bin");
const struct Tileset gTileset_SinnohLarkspire =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohLarkspire,
    .palettes = gTilesetPalettes_Mossdeep,
    .metatiles = sMetatiles_SinnohLarkspire,
    .metatileAttributes = sMetatileAttributes_SinnohLarkspire,
    .callback = NULL,
};

// The tiles of Mossdeep's Gym. Here its arrows carry the player.
static const u16 sMetatiles_SinnohLarkspireGym[] = INCBIN_U16("data/tilesets/secondary/sinnoh/larkspire_gym/metatiles.bin");
static const u16 sMetatileAttributes_SinnohLarkspireGym[] = INCBIN_U16("data/tilesets/secondary/sinnoh/larkspire_gym/metatile_attributes.bin");
const struct Tileset gTileset_SinnohLarkspireGym =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_MossdeepGym,
    .palettes = gTilesetPalettes_MossdeepGym,
    .metatiles = sMetatiles_SinnohLarkspireGym,
    .metatileAttributes = sMetatileAttributes_SinnohLarkspireGym,
    .callback = NULL,
};

// The wooden rooms of the Abandoned Ship, with a bell drawn for this house
static const u32 sTiles_SinnohMistfenBellHouse[] = INCGFX_U32("data/tilesets/secondary/sinnoh/mistfen_bell_house/tiles.png", ".4bpp.smol");
static const u16 sMetatiles_SinnohMistfenBellHouse[] = INCBIN_U16("data/tilesets/secondary/sinnoh/mistfen_bell_house/metatiles.bin");
static const u16 sMetatileAttributes_SinnohMistfenBellHouse[] = INCBIN_U16("data/tilesets/secondary/sinnoh/mistfen_bell_house/metatile_attributes.bin");
const struct Tileset gTileset_SinnohMistfenBellHouse =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = sTiles_SinnohMistfenBellHouse,
    .palettes = gTilesetPalettes_InsideShip,
    .metatiles = sMetatiles_SinnohMistfenBellHouse,
    .metatileAttributes = sMetatileAttributes_SinnohMistfenBellHouse,
    .callback = NULL,
};

// The gravestones of Mt. Pyre. Two more hold a bell, one silent and one that rings.
static const u16 sMetatiles_SinnohStillwaterGym[] = INCBIN_U16("data/tilesets/secondary/sinnoh/stillwater_gym/metatiles.bin");
static const u16 sMetatileAttributes_SinnohStillwaterGym[] = INCBIN_U16("data/tilesets/secondary/sinnoh/stillwater_gym/metatile_attributes.bin");
const struct Tileset gTileset_SinnohStillwaterGym =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_Facility,
    .palettes = gTilesetPalettes_Facility,
    .metatiles = sMetatiles_SinnohStillwaterGym,
    .metatileAttributes = sMetatileAttributes_SinnohStillwaterGym,
    .callback = NULL,
};

#endif // IS_DPPT
