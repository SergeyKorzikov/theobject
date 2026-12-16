"""Materials of the epilogue: texture set (without T_ and _BC), metres per repeat, tint.  Exported to SourceAssets/epilogue.json for the engine."""
W = (1.0, 1.0, 1.0)
MATTER = dict(
    TowerConcrete=('ConcreteLight', 3.2, (1.02, 1.0, .97)),
    TowerSteel=('Plaster', 2.0, (.62, .66, .69)),
    TowerRail=(None, 1.0, (.26, .28, .29)),
    TowerGreen=(None, 1.0, (.030, .112, .100)),
    TowerSheet=('Plaster', 1.4, (.66, .67, .64)),
    FenceGreen=(None, 1.0, (.020, .118, .098)),
    Kerb=('ConcreteDark', 1.6, (1.3, 1.3, 1.25)),
    RazorWire=(None, 1.0, (.40, .42, .43)),
    GateConcrete=('ConcreteLight', 2.4, (.92, .91, .88)),
    DarkGlass=(None, 1.0, (.012, .014, .016)),
    BarnWall=('Plaster', 2.4, (.60, .60, .58)),
    BarnRoof=('Plaster', 1.6, (.30, .46, .60)),
    BarnTrim=(None, 1.0, (.24, .36, .46)),
    BarnDoor=(None, 1.0, (.10, .12, .13)),
    LampPole=(None, 1.0, (.33, .34, .35)),
    LampHead=(None, 1.0, (.22, .23, .24)),
    SiteGround=('SiteSoil', 2.6, W),              # blended with SiteGrass by the weight stored in the vertices
    SiteGravel=('SiteGravel', 2.2, W),
    Asphalt=('SiteAsphalt', 2.1, (1.13, 1.10, 1.03)),
    RoadPaint=('SiteAsphalt', 2.1, (4.4, 4.35, 4.1)),
    GrassBlade=(None, 1.0, W),                    # colour runs along the blade
    Rock=('SiteRock', 1.0, (.62, .54, .46)),
    Trees=('SiteTrees', 1.0, W),
    Bark=('SiteBark', .9, (.95, .95, .93)),
    BarkBirch=('SiteBirch', .75, (.86, .86, .84)),
    # foliage: the sheet has a mean of .30, the colour of a spray lies between two tints
    LeafGold=('SiteLeaves', 1.0, (1.22, .80, .22)),
    LeafGreen=('SiteLeaves', 1.0, (.36, .44, .17)),
    LeafOlive=('SiteLeaves', 1.0, (.52, .50, .18)),
    LeafRust=('SiteLeaves', 1.0, (.86, .42, .16)),
)
LEAVES = dict(LeafGold=(.66, .60, .21), LeafGreen=(.64, .58, .20), LeafOlive=(.94, .68, .21), LeafRust=(.56, .46, .18))     # second tint
GRASS = ((.030, .042, .014), (.135, .165, .052))    # root, tip
GROUND2 = ('SiteGrass', 2.5)
TREE_GAIN = 0.80
LIGHT_MAX = 1.8           # light in the vertex colours: (c * c) * LIGHT_MAX
