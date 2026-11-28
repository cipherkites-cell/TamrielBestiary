// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielBestiary
{
    enum class CreatureCategory : std::uint8_t
    {
        Dragons = 0,
        Undead,
        Beasts,
        Constructs,
        Daedra,
        FaeAndCursed,
        ModdedSpecies,
        Count
    };

    inline constexpr std::size_t kCategoryCount       = static_cast<std::size_t>(CreatureCategory::Count);
    inline constexpr std::size_t kCuratedSpeciesCount = 28;

    struct SampledResistProfile
    {
        bool  hasLiveSample = false;
        float resistFire    = 0.0f;
        float resistFrost   = 0.0f;
        float resistShock   = 0.0f;
        float resistMagic   = 0.0f;
        float resistPoison  = 0.0f;
        float resistDisease = 0.0f;
        float armorRating   = 0.0f;
        float maxHealth     = 0.0f;
        std::int32_t highestLevel = 0;
    };

    struct CuratedSpeciesDef
    {
        std::uint8_t     index;
        const char*      key;
        const char*      name;
        const char*      latinTag;
        CreatureCategory category;
        const char*      habitat;
        const char*      threatRating;
        const char*      weaknessHint;
        const char*      alchemyPrep;
        const char*      trophies;
        const char*      loreEntry;
        const char*      tacticsEntry;
        const char*      masterLore;
        // Baseline lore resistances (automatically overwritten with REAL live ActorValue readings upon encounter!)
        float            baseFire;
        float            baseFrost;
        float            baseShock;
        float            baseMagic;
        float            basePoison;
        float            baseDisease;
    };

    struct SpeciesProgress
    {
        bool                 discovered     = false;
        std::int32_t         kills          = 0;
        float                firstSeenDay   = -1.0f;
        SampledResistProfile sampled{};
    };

    struct ModdedSpeciesEntry
    {
        std::string          key;       // "Plugin.esp|0x001234" or race editor/name key
        std::string          name;
        std::string          sourcePlugin;
        CreatureCategory     category   = CreatureCategory::ModdedSpecies;
        std::int32_t         kills      = 0;
        float                firstSeenDay = 0.0f;
        SampledResistProfile sampled{};
    };

    struct LiveTargetHudSnapshot
    {
        bool                 visible        = false;
        std::string          displayName;
        std::string          speciesName;
        CreatureCategory     category       = CreatureCategory::Beasts;
        std::uint8_t         masteryTier    = 0;  // 0..4
        std::int32_t         kills          = 0;
        bool                 isModded       = false;
        bool                 discovered     = false;
        std::int32_t         targetLevel    = 0;
        float                resistFire     = 0.0f;
        float                resistFrost    = 0.0f;
        float                resistShock    = 0.0f;
        float                resistMagic    = 0.0f;
        float                resistPoison   = 0.0f;
        float                armorRating    = 0.0f;
        std::string          huntersEdgeText;
        std::string          quickTip;
    };

    struct BestiaryEntryView
    {
        std::string          entryId;
        std::string          name;
        std::string          subtitle;
        CreatureCategory     category       = CreatureCategory::Beasts;
        bool                 isModded       = false;
        bool                 discovered     = false;
        std::uint8_t         masteryTier    = 0;
        std::int32_t         kills          = 0;
        std::int32_t         nextTierKills  = 1;
        float                firstSeenDay   = -1.0f;
        std::string          habitat;
        std::string          threatRating;
        std::string          weaknessHint;
        std::string          alchemyPrep;
        std::string          trophies;
        std::string          loreEntry;
        std::string          tacticsEntry;
        std::string          masterLore;
        SampledResistProfile resists{};
    };

    struct UISnapshot
    {
        float        currentGameDay        = 0.0f;
        std::int32_t curatedDiscovered     = 0;
        std::int32_t moddedDiscovered      = 0;
        std::int32_t grandmasterCount      = 0;
        std::int32_t totalMonstersSlain    = 0;
        std::string  hunterRankTitle;
        std::string  activeCombatEdgeText;
        bool         renownModLoaded       = false;
        bool         estatesModLoaded      = false;
        bool         exchangeModLoaded     = false;

        std::vector<BestiaryEntryView> entries;
    };

    inline constexpr const char* GetCategoryName(CreatureCategory a_cat) noexcept
    {
        switch (a_cat) {
        case CreatureCategory::Dragons:       return "龙与巨蛇";
        case CreatureCategory::Undead:        return "不死与食尸者";
        case CreatureCategory::Beasts:        return "野兽与掠食者";
        case CreatureCategory::Constructs:    return "锻莫与造物";
        case CreatureCategory::Daedra:        return "迪德拉与元素";
        case CreatureCategory::FaeAndCursed:  return "精怪、树精与受咒者";
        case CreatureCategory::ModdedSpecies: return "模组与未载";
        default:                              return "生物";
        }
    }

    inline constexpr const char* GetCategoryPlateFile(CreatureCategory a_cat) noexcept
    {
        switch (a_cat) {
        case CreatureCategory::Dragons:       return "plate_dragon.jpg";
        case CreatureCategory::Undead:        return "plate_undead.jpg";
        case CreatureCategory::Beasts:        return "plate_beast.jpg";
        case CreatureCategory::Constructs:    return "plate_construct.jpg";
        case CreatureCategory::Daedra:        return "plate_daedra.jpg";
        case CreatureCategory::FaeAndCursed:  return "plate_fae.jpg";
        case CreatureCategory::ModdedSpecies: return "plate_modded.jpg";
        default:                              return "plate_modded.jpg";
        }
    }

    inline constexpr const char* GetMasteryTierName(std::uint8_t a_tier) noexcept
    {
        switch (a_tier) {
        case 0:  return "未研习";
        case 1:  return "一阶 · 已追踪";
        case 2:  return "二阶 · 已研习";
        case 3:  return "三阶 · 老练";
        case 4:  return "四阶 · 大师";
        default: return "未研习";
        }
    }

    inline constexpr std::array<CuratedSpeciesDef, kCuratedSpeciesCount> kCuratedBestiary = {{
        // 0..1 DRAGONS
        { 0, "dragon", "龙（都夫）", "阿卡托什的不朽子嗣", CreatureCategory::Dragons,
          "龙语墙、山巅、天际九领", "绝顶天灾",
          "相克元素（霜龙对火／火龙对霜）、龙破、法术护盾",
          "抗火／抗霜药剂、持续法力伤害毒药、破法者",
          "龙骨、龙鳞、龙魂",
          "远古有翼的半神自天际各处坟冢中复起。每条都夫皆以吼声作战，将烈焰或极寒霜气化为致命吐息。",
          "吐息时举盾护身或断开视线，趁其吸气之际以盾击或“无情之力”打断硬直。绕击侧翼，避开翼击与尾扫。",
          "大师札记：喷火都夫最惧霜寒；喷霜都夫在集中的火与电下崩解最快。",
          25.0f, 25.0f, 0.0f, 0.0f, 0.0f, 100.0f },

        { 1, "skeletal_dragon", "骷髅龙与不死巨蛇", "死灵术复生的都夫残骸", CreatureCategory::Dragons,
          "迷宫遗迹、灵魂石冢、古老墓穴", "传说级",
          "火焰法术、阳炎、银制武器与黎明守卫符文",
          "抗霜药剂、强化恢复系、驱退不死卷轴",
          "龙骨、骨粉、灵魂石碎片",
          "或被千年岁月剥去皮肉，或被死灵法师与理想之主束缚，不死之龙失却生者的翱翔之姿，却仍能驱使彻骨霜寒与不肯松口的骨颚。",
          "与其碎骨之咬保持距离，向肋腔倾泻火球或阳炎。护盾能完整吸收其霜吼冲击。",
          "大师札记：与生者都夫不同，骷髅龙保有完整的不死之身——毒药无效，却在恢复系阳炎下迅速焚烧。",
          -25.0f, 50.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        // 2..7 UNDEAD
        { 2, "draugr", "尸鬼", "古诺德坟冢亡者", CreatureCategory::Undead,
          "天际各地的诺德遗迹、坟冢与墓穴", "中等至高等",
          "火焰法术、银制武器、恢复系阳炎",
          "抗霜药剂、强化单手／弓术、驱退不死",
          "古诺德兵器、黑檀装备（死王）、金币、宝石",
          "曾是龙教的誓约仆从，尸鬼自石壁龛中睁着冰蓝双目苏醒。死王尚存吼声余响，足以卸下莽撞战士的兵器。",
          "留意其施放卸武或无情之力前的深吸——侧身躲入石柱之后，或举起次级护盾。火与银能迅速剖开干枯的皮肉。",
          "大师札记：在狭窄廊道中，务必先解决尸鬼灾厄与死王，否则其召来的霜元素与吼声会将你淹没。",
          -25.0f, 50.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 3, "dragon_priest", "龙祭司", "龙教的戴面具巫妖", CreatureCategory::Undead,
          "高山之巅、远古圣所、索瑟海姆坟冢", "绝顶首领",
          "电击（抽干法力）、火焰、法术吸收与护盾",
          "抗魔／抗电／抗火药剂、毒药免疫（无效！）",
          "独有龙祭司面具、附魔法杖、强效／巨型灵魂石",
          "古龙教最高的凡世主宰，以附魔面具维系不朽的巫妖之身。他们悬浮于石地之上，倾泻披身法术与大师级毁灭系。",
          "迅速贴近，或以电击法术抽干其庞大法力。切勿在龙祭司身上浪费毒药——倚仗法术吸收、护盾与不间断的重击硬直。",
          "大师札记：断开视线会迫使悬浮的龙祭司向你漂近，正好暴露在盾击连硬直的节奏里。",
          0.0f, 50.0f, 0.0f, 25.0f, 100.0f, 100.0f },

        { 4, "skeleton", "骷髅与骨行者", "被复生的骨匣仆役", CreatureCategory::Undead,
          "地下墓道、死灵法师巢穴、墓地", "低至中等",
          "钝击钉锤、火焰、阳炎法术、驱退不死",
          "无需准备（免疫毒药）",
          "骨粉、古旧刀剑、铁箭",
          "单个脆弱，成群伏击且由死灵法师驱策时却极为凶险。部分古老变体还会在高处壁龛使用重弓或霜系法术。",
          "以横扫或火焰披风击碎前排骷髅，随即直取操控它们的死灵法师，赶在散骨被重新唤起之前。",
          "大师札记：一次盾击即可干净打断骷髅弓手的齐射，且不费太多耐力。",
          0.0f, 25.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 5, "vampire", "吸血鬼与夜之主", "莫拉格·巴尔的子嗣", CreatureCategory::Undead,
          "暗洞墓穴、洞穴、堡垒、夜路", "高等至绝顶",
          "火焰法术（+50% 易伤）、阳炎法术、银制武器",
          "治病药剂（血色吸血鬼症！）、抗霜、大蒜面包",
          "吸血鬼灰烬、附魔王室护甲、黑色灵魂石",
          "身负血色吸血鬼症的贵族猎食者。吸血鬼大师以“吸血”持续抽取生命，同时唤起被杀的仆从包抄生者。",
          "随身常备治病药剂或鹰羽。以火焰穷追猛烧——吸血鬼之血令烈焰极效，而霜与毒几乎伤不到他们。",
          "大师札记：以盾击硬直或电击打断“吸血”，否则其回血速度会压过你的输出。",
          -50.0f, 50.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 6, "wisp", "幽魂之母与幽影", "苍白幽魂", CreatureCategory::Undead,
          "雪岭隘口、黑降、被遗忘的废墟", "高等",
          "火焰法术、附魔武器、抗霜",
          "抗霜药剂、恢复耐力、护盾法术",
          "幽魂裹布、微光尘、外质",
          "披着刺骨寒雾的苍白浮影，身后总随着发光幽魂。受伤时，幽魂之母会裂出数重幻影，抽取暖意与耐力。",
          "以施法的手辨认真身，用火弹将其锁在硬直中，别让霜寒披风抽干你的耐力。",
          "大师札记：先斩与她相连的幽魂，其霜击便大为削弱；踏入雪谷前，先看清那些浮动的白色光球。",
          -25.0f, 75.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 7, "ash_spawn", "灰烬魔", "索瑟海姆的心石亡魂", CreatureCategory::Undead,
          "索瑟海姆南部灰烬荒原、霜蛾堡", "高等",
          "霜系法术、电击、银制与物理冲击",
          "抗火药剂、强化霜系伤害",
          "灰烬堆、心石、甲壳与骨模装备",
          "红山火山灰与受咒心石交融而生，灰烬魔会从乌鸦岩四周看似无害的灰堆里骤然暴起。",
          "切勿用火——它们自火山余烬中锻成，抗火极强。以霜系法术与沉重硬直将其冻结、击碎。",
          "大师札记：留意地面细微的灰堆颤动；远程霜刺可当场止住它们的火焰披风冲锋。",
          50.0f, -25.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        // 8..16 BEASTS
        { 8, "troll", "巨魔与霜巨魔", "三目自愈的蛮兽", CreatureCategory::Beasts,
          "霍斯加高峰、山间洞穴、松林", "高等",
          "火焰（+50% 易伤，并中断再生！）",
          "附火刀剑、火焰披风、火把盾击、麻痹毒药",
          "巨魔脂肪（高价炼金材料）",
          "令攀登七千级台阶的朝圣者胆寒的三目山兽。若不加遏止，巨魔的皮肉在受伤数秒内便自行缝合。",
          "火是必需的：一次火把敲击或“火焰”法术即可点燃其皮，遏止急速再生并造成大量额外伤害。先诱出双爪猛击，再行反击。",
          "大师札记：霜巨魔完全抗霜——登霍斯加高峰时别带冰刃。",
          -50.0f, 50.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        { 9, "giant", "巨人", "游牧的苔原牧者", CreatureCategory::Beasts,
          "雪漫苔原、东境温泉、猛犸营地", "绝顶蛮兽",
          "麻痹毒药、迟缓毒药、霜系（抽耐力）、拉扯走位",
          "犬根＋小鬼凳调制的麻痹毒药、强化弓术",
          "巨人之趾（顶级炼金生财材料）、大型金箱",
          "身形巍峨，平日安静牧放，唯有在其猛犸旁受扰时才动怒。一记过头石棒重砸，足以把大意旅人送去玛瑟与瑟昆达之间。",
          "低等级时切勿正面换血。先上迟缓或麻痹毒，侧身避过其明显的竖直重砸，并借地形岩石截断冲锋。",
          "大师札记：巨人之趾配小麦与蔓根簇，可调出天际最值钱的药剂之一。",
          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        { 10, "mammoth", "猛犸", "苔原上的长牙巨兽", CreatureCategory::Beasts,
          "雪漫平原、苍原与东境苔原", "高等蛮兽",
          "火与电系法术、流血／伤害生命毒药",
          "伤害生命毒药、巨型灵魂石（可盛巨型灵魂！）",
          "猛犸象牙、猛犸鼻、巨型灵魂",
          "毛皮厚重的庞然巨兽，由巨人部族严加守护。其庞大生命与横扫的獠牙践踏，数秒间便能把轻甲猎手碾碎。",
          "借巨石阻滞其冲锋，并施以持续伤害生命毒。常备空巨型灵魂石——每头成年猛犸都盛着一枚完整的巨型灵魂。",
          "大师札记：以灵魂陷阱猎取猛犸，是为大师级附魔备齐巨型灵魂石最稳妥的办法。",
          0.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        { 11, "sabre_cat", "剑齿虎", "荒野中的伏击之牙", CreatureCategory::Beasts,
          "雪漫平原、裂谷、北方雪路", "中等",
          "火焰、重甲／盾击、恐惧效果",
          "恢复耐力、伤害生命毒药",
          "剑齿虎皮、剑齿虎眼、剑齿虎牙",
          "快得令人措手不及的伏击猎手，自路边巨石扑下，以碎骨的跃击令无盾的旅人踉跄。",
          "剑齿虎伏身欲扑的瞬间举盾——挡下这一跃，便为你打开一记重击的空档。",
          "大师札记：雪地剑齿虎打击更重且抗寒；火焰能迅速穿透其毛皮。",
          0.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        { 12, "bear", "洞穴熊与雪熊", "守卫领地的北方猛兽", CreatureCategory::Beasts,
          "佛克瑞斯林地、裂谷森林、雪洞", "中等至高等",
          "火焰、毒药、盾牌时机",
          "治病药剂（骨碎热！）、伤害生命毒药",
          "熊皮、熊爪",
          "吼声震耳、力大凶蛮，天际的熊以连串挥击猛冲，若未挡下还会带来骨碎热。",
          "对其双掌立起的重砸择机格挡或闪避；一记落空的重扑之后，足够你落下两次干净的重击。",
          "大师札记：雪熊抗霜极深——请用钢铁、毒或火。",
          0.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        { 13, "wolf", "狼与冰狼", "道路上的群猎者", CreatureCategory::Beasts,
          "天际各领路旁、森林与苔原", "低",
          "火焰、横扫近战",
          "治病药剂（石关节）、普通刀剑",
          "狼皮、冰狼皮",
          "单独一只少有威胁，狼群却沿着天际每条大道包抄，总想绕到分心的弓手与法师背后。",
          "稍退半步，让狼群从正面收拢而非绕到背后，再以水平横扫清空。",
          "大师札记：随身备治病药——狼咬常致石关节（近战伤害 -25%）。",
          0.0f, 15.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        { 14, "spider", "冰噬蜘蛛", "剧毒的地底蛛类", CreatureCategory::Beasts,
          "洞穴、诺德遗迹、莫萨尔沼泽", "低至中等",
          "火焰法术、盾牌格挡毒液",
          "抗毒药剂、火把／火焰",
          "冰噬毒液、蜘蛛卵",
          "巨大的地底蛛类，自洞顶无声垂落，先远程喷出腐蚀毒液，再扑咬上来。",
          "在布满蛛网的洞穴里记得抬头！侧身避开绿色毒液，以火焰烧之——毒攻对它们毫无用处。",
          "大师札记：取其毒液囊涂抹箭矢，对付活着的人形敌人格外好用。",
          -25.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f },

        { 15, "chaurus", "查鲁斯与查鲁斯猎手", "雪精灵的装甲虫族", CreatureCategory::Beasts,
          "锻莫深处、黑降、霜流灯塔", "高等",
          "火焰法术、破甲钉锤、抗毒",
          "抗毒药剂（极其重要！）、火焰披风",
          "查鲁斯甲壳、查鲁斯卵、猎手触角",
          "盲眼雪精灵豢养的凶戾甲虫。查鲁斯收割者与有翼猎手喷出的毒液层层叠加，足以将毫无准备者撕碎。",
          "进入任何雪精灵巢穴前先饮抗毒药剂。其厚重甲壳无视轻箭；以火焰法术或破甲战锤将其击碎。",
          "大师札记：留意茧囊周围急促的唧鸣——有翼猎手会在极近距离爆出。",
          -15.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f },

        { 16, "critters", "泥沼蟹、角鲸与雪鼠", "海岸与阴沟的食腐者", CreatureCategory::Beasts,
          "河岸、幽灵海浮冰、地窖", "低",
          "任意元素、快速武器",
          "治病药剂（雪鼠的共济失调）",
          "泥沼蟹甲壳、角鲸牙、雪鼠尾",
          "海岸与地底随处可见的小兽。单个不足为惧，巨型泥沼蟹却能出人意料地重击，雪鼠则带着共济失调。",
          "别让雪鼠轻易咬穿轻甲——清完地牢后记得查看状态栏有无共济失调。",
          "大师札记：泥沼蟹甲壳是顶级的治病炼金材料——河边见到就采。",
          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },

        // 17..19 CONSTRUCTS
        { 17, "dwemer_automaton", "锻莫蜘蛛与球体", "音律黄铜守卫", CreatureCategory::Constructs,
          "锻莫遗迹、马卡斯地下、黑降", "中等至高等",
          "电击法术、重型破甲武器",
          "抗电药剂、强化毁灭系（电击）",
          "锻莫支架、灵魂石、矮人油、实心金属",
          "锻莫消失千年之后，这些机关哨卫仍在早已空寂的深精灵城市中巡行。球体以惊人速度滚动，随即展开弩与剃刃。",
          "完全免疫毒与霜——别浪费炼金毒物！以电击法术轰裂其黄铜外壳，并挡住球体最初的高速冲撞。",
          "大师札记：每具锻莫造物都藏有灵魂石核心——搜刮遗迹便是无尽的附魔燃料。",
          0.0f, 100.0f, -25.0f, 25.0f, 100.0f, 100.0f },

        { 18, "dwemer_centurion", "锻莫百夫长", "蒸汽驱动的庞然巨像", CreatureCategory::Constructs,
          "锻莫深层圣所、黑降、姆祖夫特", "绝顶首领",
          "电击法术、沉重硬直／无情之力、借墙角拉扯",
          "抗魔／抗火（蒸汽吐息）、强化电击",
          "百夫长动力核心、巨型灵魂石、无瑕珠宝",
          "由咆哮蒸汽炉驱动的鎏金巨像。其滚烫蒸汽吐息无视护甲，两秒之内便能熔掉大意的英雄。",
          "每当它后仰喷汽，就贴住石柱或翻滚到其转身半径之后。电击法术与沉重的破甲打击可稳妥磨死它。",
          "大师札记：百夫长挤不过狭窄的锻莫拱门——靠地形站位即可废掉它最致命的挥砸。",
          0.0f, 100.0f, -20.0f, 25.0f, 100.0f, 100.0f },

        { 19, "gargoyle", "石像鬼", "沃基哈尔城堡的活化之石", CreatureCategory::Constructs,
          "吸血鬼巢穴、沃基哈尔城堡、黎明守卫废墟", "高等",
          "重型钝器、电击、连续硬直",
          "恢复生命（抵冲吸血爪）、强化护甲",
          "稀有宝石、刚玉／铁／金矿石",
          "雕凿的黑曜石像，在入侵者经过时轰然苏醒，以吸取生命的爪击，每一记都在抽走活力。",
          "在吸血鬼废墟中遇到可疑石像，先拔刀再靠近！以其开场的咆哮为破绽用盾击打断，赶在吸血爪为它续命前爆发击杀。",
          "大师札记：石像鬼死后会碎成宝石与矿脉——务必翻检碎石。",
          0.0f, 50.0f, 0.0f, 25.0f, 100.0f, 100.0f },

        // 20..23 DAEDRA & ATRONACHS
        { 20, "flame_atronach", "火焰元素", "湮灭的次级火焰迪德拉", CreatureCategory::Daedra,
          "召唤师堡垒、迪德拉神龛、湮灭召唤", "中等",
          "霜寒（+50% 易伤）、护盾、远程弓术",
          "抗火药剂、附霜箭矢",
          "火盐（顶级炼金与锻造材料）",
          "灵巧悬浮的火之元素，一边后跃舞动一边抛出爆裂火弹——死亡时还会轰然炸裂。",
          "以霜系法术将其干净冻结，并在其生命归零的刹那立刻后撤，避开致命的死亡新星。",
          "大师札记：“放逐迪德拉”附魔可将被召唤的元素即刻遣回湮灭。",
          100.0f, -50.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 21, "frost_atronach", "霜元素", "冷港的冰川巨躯", CreatureCategory::Daedra,
          "法师塔、古老墓穴、冬堡荒野", "高等",
          "火焰（+50% 易伤）、机动与侧移",
          "抗霜药剂、恢复耐力、火焰法术",
          "霜盐",
          "由嶙峋寒冰聚成的庞然巨躯，其砸地冲击波会令困于近身范围的敌人迟缓、踉跄。",
          "寒冷天候下若无耐力回复，切勿与霜元素硬拼。用火弹或附火钢铁迅速熔化其脆冰之躯。",
          "大师札记：诱出其迟缓的双拳过顶砸地，正好从容绕到它毫无遮护的水晶背部。",
          -50.0f, 100.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 22, "storm_atronach", "风暴元素", "悬浮石块的暴风之灵", CreatureCategory::Daedra,
          "高阶法师圣所、迪德拉神龛", "高等至绝顶",
          "实体钢铁、火／霜法术、抗电",
          "抗电药剂、恢复法力、法术吸收",
          "虚空盐",
          "紫色闪电束成的噼啪旋涡，裹着浮空巨石。其瞬中的“连锁闪电”瞬间抽干法力，并令施法者僵滞。",
          "开战前先饮抗电药剂——电击法术对它们几乎无效。以实体刀剑或火／霜法术贴近，并借掩体穿插。",
          "大师札记：从风暴元素身上取的虚空盐，是调制高阶抗魔药剂的要材。",
          0.0f, 0.0f, 100.0f, 0.0f, 100.0f, 100.0f },

        { 23, "dremora", "德雷莫拉与追寻者", "湮灭的智性仆从", CreatureCategory::Daedra,
          "梅鲁涅斯·大衮神龛、阿祖拉之星、伪经", "绝顶",
          "电与霜（拖慢重型巨剑）、放逐迪德拉",
          "抗火与抗魔药剂、强化格挡",
          "迪德拉之心（魔族锻造！）、黑书／法术书",
          "披着嶙峋黑檀血甲的纪律严明的迪德拉骑士，以及赫麦尤斯·莫拉的触手追寻者——它们在伪经中会裂出重重幻影。",
          "提防德雷莫拉·瓦尔基纳兹的巨剑重击——格挡或盾击其起手，并以霜系抽干其耐力。对付追寻者，用范围法术逼出真身。",
          "大师札记：梅鲁涅斯·大衮神龛的德雷莫拉会重生——那是天际最好的迪德拉之心来源。",
          25.0f, 0.0f, 0.0f, 20.0f, 100.0f, 100.0f },

        // 24..27 FAE, SPRIGGANS & CURSED
        { 24, "spriggan", "树精与大地之母", "荒野的凶猛守卫", CreatureCategory::FaeAndCursed,
          "佛克瑞斯林地、裂谷森林、古树之野", "高等",
          "火焰（+50% 易伤——可打断完全治疗！）",
          "火焰法术、火把敲击、抗毒",
          "树根（顶级炼金材料）",
          "古老的林地之灵，能驱使附近的熊与狼袭击闯入者，受伤时隐去身形，并迅速回满生命。",
          "一旦其生命跌破四成，立刻以火焰爆发击杀！若任由树精跪地泛起翠光，她数秒内便会回满整条生命。",
          "大师札记：火伤能剖开其树皮之肤，若她想遁形，也会被火光立刻照出。",
          -50.0f, 0.0f, 0.0f, 0.0f, 100.0f, 100.0f },

        { 25, "hagraven", "鸦鬼婆", "边塞的受咒女巫", CreatureCategory::FaeAndCursed,
          "弃誓者营垒、边塞山巅、沼泽棚屋", "高等",
          "电击（抽干火球法力）、潜行弓术、护盾",
          "抗火药剂、持续法力伤害毒药",
          "鸦鬼婆羽毛、鸦鬼婆爪",
          "曾为凡人的女巫，以人性换取扭曲的禽形之力。她们踞于高处不住连发火球，还为弃誓者荆心者加持。",
          "面对鸦鬼婆的火球弹幕，切勿在开阔通道久留。举盾急速逼近，或以法力伤害毒药远狙——断了法力，她的爪子并不难挡。",
          "大师札记：鸦鬼婆常守着荆心者与龙语墙；先除掉她们，弃誓者的防线便随之瓦解。",
          0.0f, 0.0f, 0.0f, 25.0f, 0.0f, 0.0f },

        { 26, "falmer", "雪精灵与暗影大师", "深地中被背弃的盲者", CreatureCategory::FaeAndCursed,
          "深层洞穴、锻莫遗迹、黑降", "高等",
          "潜行／消音（它们凭声狩猎！）、火与电",
          "抗毒（极其重要！）、消音靴／消音法术",
          "雪精灵耳、甲壳箭、发光蘑菇",
          "古雪精灵扭曲而盲目的后裔。虽无视觉，其锐利听觉却即刻察觉重甲的脚步，且每一柄刀刃都滴着致命毒液。",
          "消音为王：脚步无声，便可径直穿过雪精灵的巡逻！与暗影大师近身搏杀前先饮抗毒药，并提防持霜／电法杖的施法者。",
          "大师札记：在阴影中彻底静止不动，连高阶雪精灵好战者也会被骗过。",
          0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f },

        { 27, "cursed_beasts", "冰魂、狼人与瑞克林", "荒野与受咒的掠食者", CreatureCategory::FaeAndCursed,
          "北方冰原、佛克瑞斯林地、索瑟海姆", "中等至高等",
          "火焰（冰魂）、银制武器（狼人与熊人）",
          "抗霜、银制巨剑／黎明守卫战斧",
          "冰魂之牙、狼／熊皮、瑞克林长矛",
          "潜藏雪堆中、行踪飘忽的蛇形冰魂；在月下道路游荡的凶猛兽化者；以及掷矛的索瑟海姆瑞克林。",
          "银制武器能干净地斩开狼人与熊人；对付几乎隐形的冰魂，则以火焰披风或大范围火焰法术扫过它闪烁的轨迹。",
          "大师札记：暴雪中若听见清脆的水晶鸣响，冰魂早已滑行到你身侧。",
          -25.0f, 75.0f, 0.0f, 0.0f, 50.0f, 100.0f }
    }};
}
