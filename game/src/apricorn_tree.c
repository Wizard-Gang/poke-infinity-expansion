#include "global.h"
#include "apricorn_tree.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "item.h"
#include "random.h"
#include "string_util.h"
#include "data/apricorns.h"

#if (APRICORN_TREE_COUNT > 0)
STATIC_ASSERT(APRICORN_TREE_COUNT <= NUM_APRICORN_TREE_VARS * 16, ApricornTreesFitTheirVariables);
#endif

static bool32 IsApricornTree(u32 id)
{
    return id != APRICORN_TREE_NONE && id < APRICORN_TREE_COUNT;
}

void DailyResetApricornTrees(void)
{
#if (APRICORN_TREE_COUNT > 0)
    for (u32 i = 0; i < NUM_APRICORN_TREE_VARS; i++)
        VarSet(APRICORN_TREE_VARS_START + i, 0);
#endif
}

void ObjectEventInteractionGetApricornTreeData(void)
{
    u32 id = GetObjectEventApricornTreeId(gSelectedObjectEvent);
    gSpecialVar_0x8004 = GetApricornTypeByApricornTreeId(id);
    gSpecialVar_0x8005 = GetApricornCountByApricornTreeId(id);

    CopyItemNameHandlePlural(gSpecialVar_0x8004, gStringVar1, gSpecialVar_0x8005);
}

void ObjectEventInteractionPickApricornTree(void)
{
    u32 id = GetObjectEventApricornTreeId(gSelectedObjectEvent);
    enum ApricornType apricorn = GetApricornTypeByApricornTreeId(id);

    if (APRICORN_TREE_COUNT > 0 && IsApricornTreePicked(id))
        gSpecialVar_0x8006 = FALSE;
    else
        gSpecialVar_0x8006 = CheckBagHasSpace((enum Item)apricorn, GetApricornCountByApricornTreeId(id));

    if (gSpecialVar_0x8006)
    {
        AddBagItem((enum Item)apricorn, GetApricornCountByApricornTreeId(id));
        SetApricornTreePicked(id);
    }
    gSpecialVar_Result = GetItemPocket((enum Item)apricorn);
}

enum ApricornType GetApricornTypeByApricornTreeId(u32 id)
{
    if (IsApricornTree(id))
        return gApricornTrees[id].apricornType;
    else
        return 0;
}

u8 GetApricornCountByApricornTreeId(u32 id)
{
    if (IsApricornTreePicked(id))
        return 0;

    if (APRICORN_TREE_COUNT > 0)
    {
        if (gApricornTrees[id].maximum > gApricornTrees[id].minimum)
            return gApricornTrees[id].minimum + Random() % (gApricornTrees[id].maximum - gApricornTrees[id].minimum + 1);
        else
            return gApricornTrees[id].minimum;
    }
    else
        return 0;
}

bool8 IsApricornTreePicked(u32 id)
{
    if (!IsApricornTree(id))
        return TRUE;

#if (APRICORN_TREE_COUNT > 0)
    return (VarGet(APRICORN_TREE_VARS_START + id / 16) >> (id % 16)) & 1;
#else
    return TRUE;
#endif
}

void SetApricornTreePicked(u32 id)
{
    if (!IsApricornTree(id))
        return;

#if (APRICORN_TREE_COUNT > 0)
    u32 var = APRICORN_TREE_VARS_START + id / 16;
    VarSet(var, VarGet(var) | (1 << (id % 16)));
#endif
}
