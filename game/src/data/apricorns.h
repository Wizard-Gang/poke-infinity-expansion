struct ApricornTree
{
    u8 minimum;
    u8 maximum;
    enum ApricornType apricornType;
};

const struct ApricornTree gApricornTrees[APRICORN_TREE_COUNT] =
{
    #if APRICORN_TREE_COUNT > 0
    [APRICORN_TREE_NONE] =
    {
        .minimum = 1,
        .maximum = 1,
        .apricornType = APRICORN_RED,
    },
    #endif
    #if IS_HGSS
    [APRICORN_TREE_ROUTE29] =
    {
        .minimum = 1,
        .maximum = 1,
        .apricornType = APRICORN_GREEN,
    },
    [APRICORN_TREE_ROUTE30_SOUTH] =
    {
        .minimum = 1,
        .maximum = 1,
        .apricornType = APRICORN_GREEN,
    },
    [APRICORN_TREE_ROUTE30_NORTH] =
    {
        .minimum = 1,
        .maximum = 1,
        .apricornType = APRICORN_PINK,
    },
    [APRICORN_TREE_ROUTE31] =
    {
        .minimum = 1,
        .maximum = 1,
        .apricornType = APRICORN_BLACK,
    },
    [APRICORN_TREE_VIOLET_CITY] =
    {
        .minimum = 1,
        .maximum = 1,
        .apricornType = APRICORN_YELLOW,
    },
    #endif
};
