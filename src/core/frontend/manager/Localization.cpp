#include "Localization.hpp"
#include "core/commands/ListCommand.hpp"

#include <unordered_map>

namespace YimMenu::Features
{
	static const std::vector<std::pair<int, const char*>> g_LanguageOptions = {
		{0, "简体中文"},
		{1, "English"},
	};

	static ListCommand _LanguageSelector{
		"language",
		"Language",
		"Choose the menu language",
		g_LanguageOptions,
		0};
}

namespace YimMenu
{
	namespace
	{
		const std::unordered_map<std::string_view, const char*>& GetZhDictionary()
		{
			static const std::unordered_map<std::string_view, const char*> kDict = {
				// ==================== Submenus (9) ====================
				{"Self", "自身"},
				{"Compact list", "紧凑列表"},
				{"Dusk palette", "紧凑菜单专属配色"},
				{"Use the dusk colors in the compact list. Turn this off to use your own theme colors.", "紧凑列表使用暮色配色。关闭后跟随自定义主题颜色。"},
				{"Keypad navigation", "小键盘导航"},
				{"In the panel and compact layouts, use 8/2/4/6 to move, 5 to select, 0 to go back and 7/1 to switch pages.", "双栏面板和紧凑列表可用数字小键盘 8、2、4、6 移动，5 确认，0 返回，7、1 翻页。"},
				{"No matches", "没有匹配的功能或页面"},
				{"Right-click any command to add a favorite.", "右键点击功能可添加到收藏夹。"},
				{"Right-click for more", "右键更多"},
				{"Vehicle", "载具"},
				{"Teleport", "传送"},
				{"Network", "网络"},
				{"Players", "玩家"},
				{"World", "世界"},
				{"Recovery", "资产与任务"},
				{"Settings", "设置"},
				{"Debug", "调试"},

				// ==================== Categories & Tabs ====================
				{"Main", "主要"},
				{"Weapons", "武器"},
				{"Outfit Editor", "服装编辑"},
				{"Spawn", "生成载具"},
				{"Mechanic", "随身技工"},
				{"Quick Delivery", "极速送车"},
				{"Personal Garages", "随身车库（单击秒送）"},
				{"Auto-Drive", "自动巡航"},
				{"Handling & Fun", "手感与实用增强"},
				{"New Vehicle", "刷出载具"},
				{"Personal Vehicle", "个人载具"},
				{"Vehicle Editor", "载具改装"},
				{"Saved Vehicles", "已存载具"},
				{"Saved", "已保存"},
				{"Presets", "常用地标"},
				{"My Properties", "我的产业（自动定位）"},
				{"Preset Landmarks", "精选地标库"},
				{"Session", "战局"},
				{"Spoofing", "伪装"},
				{"Saved Players", "已存玩家"},
				{"Random Events", "随机事件"},
				{"Info", "信息"},
				{"Troll", "恶搞"},
				{"Toxic", "强力干预"},
				{"Kick", "踢出"},
				{"Spawn Ped", "生成 NPC"},
				{"IPLs", "地图加载"},
				{"Businesses", "产业"},
				{"Casino", "赌场"},
				{"Stat Editor", "统计编辑"},
				{"Transactions", "交易"},
				{"Heists", "抢劫任务"},
				{"Daily Activities", "每日活动"},
				{"Apartment Heist", "公寓抢劫"},
				{"Cayo Perico Heist", "佩里科岛抢劫"},
				{"Diamond Casino Heist", "名钻赌场抢劫"},
				{"Doomsday Heist", "末日豪劫"},
				{"Kortz Center Heist", "科兹中心抢劫"},
				{"Hotkeys", "快捷键"},
				{"GUI", "界面"},
				{"Game", "游戏"},
				{"Customize", "外观自定义"},
				{"Lua Scripts", "Lua 脚本"},
				{"Misc", "杂项"},
				{"Globals", "全局"},
				{"Locals", "局部变量"},
				{"Scripts", "脚本"},
				{"Threads", "线程"},
				{"Start Script", "启动脚本"},

				// ==================== Groups ====================
				{"Movement", "移动"},
				{"Tools", "实用工具"},
				{"Special Ability", "特殊能力"},
				{"Wanted", "通缉等级"},
				{"Aimbot", "自动瞄准"},
				{"Ammu-Nation", "武装国度"},
				{"Custom Weapons", "自定义武器"},
				{"Join", "加入"},
				{"Bounty", "悬赏"},
				{"Enhancements", "增强功能"},
				{"Matchmaking (Client)", "匹配设置（客户端）"},
				{"Matchmaking (Server)", "匹配设置（服务端）"},
				{"Kill", "击杀"},
				{"Delete", "删除"},
				{"Bring", "拉取实体"},
				{"Weather", "天气"},
				{"Time", "时间"},
				{"Other", "其他"},
				{"General", "常规"},
				{"Slot Machines", "老虎机"},
				{"Lucky Wheel", "幸运转盘"},
				{"Blackjack", "二十一点"},
				{"Roulette", "轮盘"},
				{"Heist Cuts", "分红比例"},
				{"Heist Setups", "前置准备"},
				{"Loots", "战利品"},
				{"Primary Target", "主要目标"},
				{"Damage", "伤害"},
				{"Griefing", "干扰"},
				{"Kicks", "踢出方式"},
				{"UI", "界面风格"},
				{"Player ESP", "玩家透视"},
				{"Ped ESP", "NPC 透视"},
				{"Object ESP", "物体透视"},
				{"Overlay", "悬浮信息"},
				{"Chat", "聊天"},
				{"Editor", "编辑器"},
				{"From Clipboard", "从剪贴板导入"},
				{"New", "新建"},
				{"Notifications", "通知"},
				{"Packed", "压缩统计"},
				{"Packed Range", "批量压缩统计"},
				{"Regular", "常规统计"},
				{"Tracking", "追踪"},
				{"Triggerer", "触发器"},

				// ==================== Sleek UI Chrome & Settings ====================
				{"Active", "已开启"},
				{"Active Features", "已开启功能"},
				{"Favorites", "收藏夹"},
				{"Search", "搜索"},
				{"Search features... (Ctrl+K)", "搜索功能或页面... (Ctrl+K)"},
				{"Clear Search (Esc)", "清空搜索 (Esc)"},
				{"Disable All", "全部关闭"},
				{"Collapse Sidebar", "收起侧边栏"},
				{"Expand Sidebar", "展开侧边栏"},
				{"Switch to English", "切换为英文 (English)"},
				{"Switch to Chinese", "切换为简体中文"},
				{"INSERT  |  Ctrl+K Search", "INSERT 开关  |  Ctrl+K 搜索"},
				{"Jump to Page", "跳转到页面"},
				{"Commands", "相关功能"},
				{"Add to Favorites", "添加到收藏夹"},
				{"Remove from Favorites", "从收藏夹移除"},
				{"Bind Hotkey...", "绑定快捷键..."},
				{"Right-click for Favorites / Hotkey", "右键可收藏或绑定快捷键"},
				{"Close", "关闭"},
				{"Clear", "清除"},
				{"Press any button...", "请按下任意按键..."},
				{"No hotkey assigned", "未绑定快捷键"},
				{"Hold the button below and press your desired key combination", "按住下方按钮的同时按下想要绑定的按键组合"},
				{"Click any bound key to remove it, or press Clear", "点击已绑定的按键可单独移除，或点击清除全部移除"},
				{"No toggle features are currently active. Enabled options will appear here for quick one-click control.", "当前没有已开启的开关功能。开启后的选项会自动汇总在这里，方便一键查看和关闭。"},
				{"No favorite features yet. Right-click any toggle or action button, or click the star icon in Search, to pin it here for instant access.", "暂无收藏功能。右键任意开关或按钮，或在搜索结果中点击星标，即可固定到此处快速使用。"},
				{"Theme Presets", "主题配色预设"},
				{"Reset Defaults", "恢复默认"},
				{"Colors", "颜色"},
				{"Rounding", "圆角"},
				{"Layout", "布局"},
				{"Border", "边框"},
				{"Global", "全局参数"},
				{"Fonts", "字体"},
				{"Obsidian Cyan", "曜石青蓝"},
				{"Emerald Midnight", "暗夜翡翠"},
				{"Amethyst Dark", "深空紫晶"},
				{"Crimson Carbon", "绯红曜碳"},
				{"Classic Yim", "经典绿黑"},
				{"Language", "语言"},
				{"Choose the menu language", "选择菜单显示语言"},
				{"UI Style", "界面风格"},
				{"Choose the UI style", "选择界面布局风格"},
				{"Filter commands...", "搜索命令名称..."},
				{"Bound only", "仅看已绑定"},
				{"No bound hotkeys match the current filter.", "没有符合筛选条件的已绑定热键。"},
				{"No commands match the current filter.", "没有符合筛选条件的命令。"},
				{"Hold the button with the command name and enter a keystroke to change its hotkey", "按住命令名称按钮并按下组合键即可修改快捷键"},
				{"If a command has an existing hotkey, clicking a bound key or Clear will remove it", "若命令已有快捷键，点击对应键帽或清除按钮即可移除"},
				{"[All Players]", "[全部玩家]"},
				{"[Select a player]", "[请先选择玩家]"},

				// ==================== Self Commands ====================
				{"God Mode", "无敌模式"},
				{"Godmode", "无敌模式"},
				{"Invisibility", "隐身模式"},
				{"Locally Visible", "仅对自己可见"},
				{"Off The Radar", "雷达隐身"},
				{"No Ragdoll", "防摔倒"},
				{"No Idle Kick", "防挂机踢出"},
				{"Unlimited Oxygen", "无限氧气"},
				{"Format Money", "金额千位分隔"},
				{"Mobile Radio", "随身电台"},
				{"Keep Player Clean", "保持人物清洁"},
				{"Disable Critical Hits", "免疫暴击伤害"},
				{"Skip Cutscene", "跳过过场动画"},
				{"Skip Conversation", "跳过电话对话"},
				{"Suicide", "自杀"},
				{"Heal", "满血满甲"},
				{"Clear Damage", "清除血迹污渍"},
				{"Fill Inventory", "补满零食与护甲"},
				{"Open Wardrobe", "远程打开衣柜"},
				{"Clear Wanted", "消除通缉"},
				{"Never Wanted", "永不通缉"},
				{"Level", "通缉星级"},
				{"Wanted Slider", "通缉星级"},
				{"Set Wanted", "设置通缉星级"},
				{"Freeze Wanted", "锁定通缉星级"},
				{"Stand On Vehicles", "车顶站立防摔"},
				{"Disable Action Mode", "关闭战斗僵硬姿态"},
				{"Super Run", "超级奔跑"},
				{"Move Rate Override", "基础移速倍率"},
				{"Run/Sprint/Swim Multiplier", "奔跑/冲刺/游泳倍率"},
				{"Super Jump", "超级跳跃"},
				{"No Clip", "自由穿墙飞行"},
				{"Noclip Speed", "穿墙飞行速度"},
				{"Freecam", "自由视角"},
				{"Freecam Speed", "自由视角速度"},
				{"Infinite Combat Roll", "无限翻滚"},
				{"Infinite Special Ability", "无限特殊能力"},
				{"Enable in MP", "在线模式启用"},
				{"Enable Special Abilities in MP", "在线模式启用特殊能力"},
				{"Special Ability in MP", "在线特殊能力类型"},

				// ==================== Weapons Commands ====================
				{"Infinite Ammo", "无限弹药"},
				{"Infinite Clip", "无限弹夹（免换弹）"},
				{"Rapid Fire", "极速连射"},
				{"No Recoil", "无后坐力"},
				{"No Spread", "无扩散"},
				{"Explosive Ammo", "爆炸子弹"},
				{"Weapon Damage", "自定义武器伤害"},
				{"Weapon Damage Scale", "武器伤害倍率"},
				{"Melee Damage", "自定义近战伤害"},
				{"Melee Damage Scale", "近战伤害倍率"},
				{"Weapon Explosion Radius", "自定义爆炸半径"},
				{"Weapon Explosion RadiusScale", "爆炸半径倍率"},
				{"Explosion Type", "爆炸类型"},
				{"Explosion Damage Scale", "爆炸伤害倍率"},
				{"Explosion Camera Shake", "爆炸镜头震动"},
				{"Give All Weapons", "获取全部武器"},
				{"Give Max Ammo", "补满全部弹药"},
				{"Open Gun Locker", "远程打开武器柜"},
				{"Infinite Parachutes", "无限降落伞"},
				{"Aim For Head", "自动瞄准头部"},
				{"Target Drivers", "锁定载具内目标"},

				// ==================== Vehicle Commands ====================
				{"Vehicle God Mode", "载具无敌"},
				{"Keep Fixed", "持续自动修复"},
				{"Keep Vehicle Fixed", "持续自动修复"},
				{"Horn Boost", "鸣笛加速"},
				{"Modify Boost Behavior", "修改火箭推进模式"},
				{"Boost Behavior", "火箭推进模式"},
				{"Enter Last Vehicle", "进入上一辆载具"},
				{"Repair Vehicle", "修复当前载具"},
				{"Fix All Vehicles", "修复所有已损毁载具"},
				{"Call Mechanic", "呼叫技工"},
				{"Request Personal Vehicle", "请求个人载具"},
				{"Despawn Personal Vehicle", "收回个人载具"},
				{"Save Personal Vehicle", "保存为个人载具"},
				{"Speedometer", "速度表显示"},
				{"Seatbelt", "安全带（防甩飞）"},
				{"Lower Stance", "降低车身姿态"},
				{"Lower Vehicle Stance", "降低车身姿态"},
				{"Allow Hats In Vehicles", "车内保留帽子"},
				{"Remove LSC Restrictions", "解除改车王改装限制"},
				{"Enable All DLC Vehicles", "解锁全部网站 DLC 载具"},
				{"Allow MP Vehicles in SP", "单人模式允许线上载具"},
				{"Spawn Inside", "生成并直接坐入"},
				{"Spawn Maxed", "生成并满配改装"},
				{"Spawn Clone", "生成载具克隆体"},
				{"Instant Deliver PV", "秒叫个人载具到身边（无冷却）"},
				{"Deliver Inside Vehicle", "送达后自动坐入车内"},
				{"Auto-Drive to Waypoint", "自动巡航至导航点"},
				{"Stop Auto-Drive", "停止自动巡航"},
				{"Auto-Drive Mode", "巡航驾驶风格"},
				{"Cruise Speed (km/h)", "巡航速度 (km/h)"},
				{"Auto Flip", "翻车自动翻正"},
				{"Vehicle Jump", "载具跳跃（空格键）"},
				{"Jump Force", "跳跃力度"},
				{"Engine Power Multiplier", "引擎动力 / 极速倍率"},
				{"Power Multiplier", "动力倍率"},
				{"Rainbow Paint", "彩虹渐变车漆"},
				{"Rainbow Speed", "变色速度"},
				{"Clear Road", "一键清障（推开周围车辆）"},
				{"Auto Clear Road", "自动清障（行驶时推开路障车）"},

				// ==================== Teleport Commands ====================
				{"Teleport to Waypoint", "传送到导航点"},
				{"Auto Teleport to Waypoint", "标记导航点自动传送"},
				{"Teleport to Objective", "传送到任务目标点"},
				{"Teleport to Diamond Casino", "传送到名钻假日赌场"},
				{"Teleport to LSIA Airport", "传送到洛圣都国际机场"},
				{"Teleport to Fort Zancudo", "传送到桑库多军事基地"},
				{"Teleport to Los Santos Customs", "传送到洛圣都改车王"},
				{"Teleport to My Office", "传送到我的办公室"},
				{"Teleport to My Bunker", "传送到我的地堡"},
				{"Teleport to My Nightclub", "传送到我的夜总会"},
				{"Teleport to My Kosatka", "传送到我的虎鲸潜艇"},
				{"Teleport Distance", "方向微调传送距离"},
				{"Teleport Forward", "向前传送"},
				{"Teleport Backward", "向后传送"},
				{"Teleport Left", "向左传送"},
				{"Teleport Right", "向右传送"},
				{"Teleport Up", "向上传送"},
				{"Teleport Down", "向下传送"},

				// ==================== Network & Players Commands ====================
				{"Session Type", "战局类型"},
				{"Join Session Type", "战局类型"},
				{"Join Session", "加入战局"},
				{"Amount", "金额"},
				{"Bounty Amount", "悬赏金额"},
				{"Anonymous", "匿名"},
				{"Anonymous Bounty", "匿名悬赏"},
				{"Set Bounty", "设置悬赏"},
				{"Set Bounties", "全员设置悬赏"},
				{"Teleport Everyone", "全员传送到坐标"},
				{"Teleport Player To Coord", "传送玩家到坐标"},
				{"Send to Property", "送入房产"},
				{"Send All to Property", "全员送入房产"},
				{"Send to Property Index", "目标房产"},
				{"Send to Interior", "送入室内"},
				{"Send All to Interior", "全员送入室内"},
				{"Send to Interior Index", "目标室内"},
				{"Bring All", "拉取全部玩家"},
				{"Send Sext", "发送骚扰短信"},
				{"Send Sexts", "全员发送骚扰短信"},
				{"Harass Players", "骚扰玩家"},
				{"Spam Killfeed", "刷屏击杀提示"},
				{"Delete Vehicle", "删除玩家载具"},
				{"Delete Player Vehicles", "删除全员载具"},
				{"Kill All", "击杀全部玩家"},
				{"Permadeath", "无限死亡循环"},
				{"Permadeath All", "全员无限死亡"},
				{"Explode", "引爆玩家"},
				{"Explode All", "引爆全部玩家"},
				{"CEO Kick", "踢出 CEO/摩托帮"},
				{"CEO Kick All", "全员踢出 CEO/摩托帮"},
				{"Host Kick", "房主踢出"},
				{"Host Kick All", "房主踢出全员"},
				{"Script Host Kick", "脚本房主踢出"},
				{"Freemode State Kick", "自由模式状态踢出"},
				{"Null Function Kick", "空函数踢出"},
				{"Blackscreen", "无限黑屏加载"},
				{"Force Thunder", "全战局雷暴天气"},
				{"Notify on Player Join", "玩家加入通知"},
				{"Fast Join", "快速加入战局"},
				{"Disable Death Barriers", "禁用地图死亡边界"},
				{"Bypass Casino Restrictions", "绕过赌场地区限制"},
				{"Force Script Host", "强制抢占脚本房主"},
				{"Pause Game", "线上模式允许暂停"},
				{"Silence Phone Calls", "自动静音骚扰来电"},
				{"Join YimMenu-only Sessions", "仅匹配 YimMenu 玩家战局"},
				{"Spoof Region", "伪装匹配地区"},
				{"Spoof Matchmaking Region", "伪装匹配地区"},
				{"Matchmaking Region", "匹配地区"},
				{"Spoof Data Hash", "伪装数据校验哈希"},
				{"Dump Data Hash", "导出当前数据哈希"},
				{"Spectate", "观战玩家"},
				{"Teleport To", "传送到该玩家"},
				{"Teleport to Player", "传送到该玩家"},
				{"Give Weapons", "给予全武器"},
				{"Send Gooch", "派出古奇小偷"},
				{"Send Phantom Car", "派出幽灵车"},

				// ==================== World Commands ====================
				{"Kill All Peds", "击杀全部 NPC"},
				{"Kill All Enemies", "击杀全部敌人"},
				{"Delete All Peds", "删除全部 NPC"},
				{"Delete All Vehicles", "删除全部载具"},
				{"Delete All Objects", "删除全部物体"},
				{"Delete All Cameras", "删除全部监控探头"},
				{"Bring All Peds", "拉取全部 NPC"},
				{"Bring All Vehicles", "拉取全部载具"},
				{"Bring All Objects", "拉取全部物体"},
				{"Set Weather", "应用天气"},
				{"Force Weather", "锁定本地天气"},
				{"Hour", "小时"},
				{"Minute", "分钟"},
				{"Second", "秒"},
				{"Set", "应用"},
				{"Set Time", "设置时间"},
				{"Freeze", "锁定"},
				{"Freeze Time", "锁定时间"},
				{"Peds Ignore", "NPC 忽略玩家"},
				{"Riot Mode", "全城暴乱模式"},
				{"Cops Dispatch", "禁止刷出警察"},
				{"Enable Creator Dev Mode", "启用制作器开发者模式"},
				{"IPL", "地图区块 (IPL)"},
				{"Load IPL", "加载 IPL"},
				{"Unload IPL", "卸载 IPL"},
				{"Teleport to IPL", "传送到 IPL"},
				{"Ped Model", "NPC 模型名"},
				{"Object Model", "物体模型名"},
				{"Spawn Object", "生成物体"},

				// ==================== Recovery / Heists / Daily Commands ====================
				{"Free Shopping", "免费购物"},
				{"Play All Missions Solo", "单人游玩全部任务"},
				{"Unlock GTA+", "解锁 GTA+ 会员"},
				{"Override RP Multiplier", "自定义经验倍率"},
				{"RP Multiplier Input", "经验倍率数值"},
				{"Change Appearance For Free", "免费更改角色外貌"},
				{"No Change Appearance Cooldown", "移除改外貌冷却"},
				{"Allow Gender Change", "允许更改角色性别"},
				{"Business", "选择产业"},
				{"Claim Safe Earnings", "领取保险箱收益"},
				{"Claim All Safe Earnings", "一键领取全部保险箱收益"},
				{"CEO Special Cargo", "CEO 特种货物进货"},
				{"Large warehouse", "目标大仓"},
				{"Crates per order", "进货箱数"},
				{"Source Special Cargo", "一键接大仓进货任务"},
				{"Manipulate Rig Slot Machines", "必中老虎机大奖"},
				{"Select Heist", "选择抢劫任务"},
				{"Player 1", "玩家 1 分红"},
				{"Player 2", "玩家 2 分红"},
				{"Player 3", "玩家 3 分红"},
				{"Player 4", "玩家 4 分红"},
				{"Set Cuts", "应用分红比例"},
				{"Force Ready", "强制全员准备就绪"},
				{"Instant Finish", "一键立即完成抢劫"},
				{"Instant Finish (Act: III)", "立即完成末日第三幕"},
				{"Instant Finish (Pacific)", "立即完成太平洋标准银行"},
				{"Approach", "抢劫方式"},
				{"Difficulty", "难度"},
				{"Hard Mode", "困难模式"},
				{"Driver", "车手"},
				{"Gunman", "枪手"},
				{"Hacker", "黑客"},
				{"Setup", "一键完成前置"},
				{"Customize Secondary Loot", "自定义次要目标"},
				{"Apply Secondary Loot Only", "仅应用次要目标"},
				{"Scope Out", "侦查目标"},
				{"Points of Interest", "侦查兴趣点"},
				{"Secondary Targets", "侦查次要战利品"},
				{"Primary Target Value", "主要目标价值"},
				{"Set Primary Target Value", "设置主要目标价值"},
				{"Secondary Take Value", "次要战利品价值"},
				{"Set Secondary Take Value", "设置次要战利品价值"},
				{"Potential Take", "预计总收益"},
				{"Set Potential Take", "设置预计收益"},
				{"Actual Take", "实际收益"},
				{"Set Actual Take", "设置实际收益"},
				{"Cut Glass", "瞬间切割展柜玻璃"},
				{"Cut Sewer", "瞬间切开下水道栅栏"},
				{"Skip Hacking", "跳过黑客解密"},
				{"Skip Fingerprint Hack", "跳过指纹解锁"},
				{"Skip Data Crack", "跳过数据破解"},
				{"Skip Drilling", "跳过钻孔"},
				{"Skip Swiping", "跳过刷卡"},
				{"Skip Signal Nodes", "跳过信号节点破解"},
				{"Solo Mantrap", "单人通过金库通道"},
				{"Disable Cameras", "禁用室内监控"},
				{"Disable Laser Grid", "禁用激光安保网"},
				{"Take Primary Target", "拿取主要目标"},
				{"Take Secondary Target", "拿取次要战利品"},
				{"Auto-Enter PC Access Code", "自动输入电脑访问码"},
				{"Complete All Challenges", "一键完成每日/每周挑战"},
				{"Reset All Activities", "重置全部每日活动"},
				{"Set All Activities Completed", "全部活动设为已完成"},
				{"Collect G's Cache", "收集杰拉德包裹"},
				{"Teleport to G's Cache", "传送到杰拉德包裹"},
				{"Teleport to Stash House", "传送到藏匿屋"},
				{"Enter Stash House Safe Code", "自动输入藏匿屋密码"},
				{"Collect Shipwreck", "收集沉船宝箱"},
				{"Teleport to Shipwreck", "传送到沉船宝箱"},
				{"Collect Buried Stash", "收集埋藏秘宝"},
				{"Teleport to Buried Stash", "传送到埋藏秘宝"},
				{"Enable Buried Stashes in LS", "在洛圣都启用埋藏秘宝"},
				{"Collect Hidden Cache", "收集隐藏包裹"},
				{"Teleport to Hidden Cache", "传送到隐藏包裹"},
				{"Collect Treasure Chest", "收集藏宝箱"},
				{"Teleport to Treasure Chest", "传送到藏宝箱"},
				{"Enable Treasure Chests in LS", "在洛圣都启用藏宝箱"},
				{"Collect Golden Clover", "收集金色三叶草"},
				{"Teleport to Golden Clover", "传送到金色三叶草"},
				{"Spray LS Tag", "喷涂洛圣都涂鸦"},
				{"Teleport to LS Tag", "传送到涂鸦点"},
				{"Beat Time Trial", "完成时间挑战赛"},
				{"Teleport to Time Trial", "传送到时间挑战赛"},
				{"Complete Skydive", "完成跳伞挑战"},
				{"Teleport to Skydive", "传送到跳伞点"},
				{"Teleport to Dealer", "传送到街头毒贩"},
				{"Open Street Dealer Menu", "远程打开毒贩菜单"},
				{"Deliver Next Exotic Exports Vehicle", "直接交付下一辆外贸车"},
				{"Teleport to Exotic Exports Vehicle", "传送到外贸出口载具"},
				{"Teleport to Madrazo Hit", "传送到马德拉索暗杀"},
				{"Teleport to Madrazo Hit Target", "传送到暗杀目标"},
				{"Photograph Animal", "拍摄野生动物"},
				{"Spawn Animal", "生成指定动物"},
				{"Collect Product", "收集目标货物"},
				{"Teleport to Product", "传送到目标货物"},

				// ==================== Settings / ESP / Overlay / Chat ====================
				{"Draw Players", "开启玩家透视"},
				{"Draw Dead Players", "显示已死亡玩家"},
				{"Player Name", "玩家名称"},
				{"Show Player Name", "显示玩家名称"},
				{"Player Distance", "玩家距离"},
				{"Show Player Distance", "显示玩家距离"},
				{"Player Skeleton", "玩家骨骼"},
				{"Show Player Skeleton", "显示玩家骨骼"},
				{"Draw Peds", "开启 NPC 透视"},
				{"Hostile NPC ESP", "敌对 NPC 透视"},
				{"Draw Dead Peds", "显示已死亡 NPC"},
				{"Ped Hashes", "NPC 模型哈希"},
				{"Show Ped Model", "显示 NPC 模型"},
				{"Ped Net Info", "NPC 网络信息"},
				{"Show Ped Network Info", "显示 NPC 网络信息"},
				{"Ped Script Info", "NPC 脚本信息"},
				{"Show Ped Script Info", "显示 NPC 脚本信息"},
				{"Ped Distance", "NPC 距离"},
				{"Show Ped Distance", "显示 NPC 距离"},
				{"Ped Skeleton", "NPC 骨骼"},
				{"Show Ped Skeleton", "显示 NPC 骨骼"},
				{"Draw Special Objects", "开启特殊物体透视"},
				{"Object Net Info", "物体网络信息"},
				{"Show Object Network Info", "显示物体网络信息"},
				{"Object Script Info", "物体脚本信息"},
				{"Show Object Script Info", "显示物体脚本信息"},
				{"Object Distance", "物体距离"},
				{"Show Object Distance", "显示物体距离"},
				{"Overlay Enabled", "启用悬浮信息栏"},
				{"Overlay Show FPS", "悬浮栏显示帧率 (FPS)"},
				{"Clear Chat", "清空聊天记录"},

				// ==================== Common Command Descriptions ====================
				{"Blocks all incoming damage", "免疫所有外部伤害"},
				{"Blocks all incoming damage to your current vehicle", "使当前载具免疫所有伤害"},
				{"Be invisible", "使角色进入隐身状态"},
				{"Be locally visible while remaining invisible to other players", "其他玩家不可见，但自己本地可见"},
				{"Hides you from other players on the radar", "永久在雷达上隐藏你的位置图标"},
				{"Prevents your ped from ragdolling", "防止角色被撞倒或进入布娃娃状态"},
				{"Prevents you from being kicked while idling.", "防止因挂机超时被战局踢出"},
				{"Allows you to stay underwater without losing oxygen.", "在水下保持无限氧气"},
				{"Formats HUD money with commas.", "为右上角金钱显示添加千位分隔符"},
				{"Allows you to listen to any radio station on foot with Hotkey Q", "步行时也可按 Q 键收听任意车载电台"},
				{"Keeps the player clean from any blood, dirt, water.", "持续清除角色身上的血迹、泥土与水渍"},
				{"Prevent you from getting Critical Hits", "免疫敌人的暴击额外伤害"},
				{"Skips any currently playing cutscene", "立即跳过当前正在播放的过场动画"},
				{"Skips current conversation in the phone.", "立即跳过当前的电话对话"},
				{"Kills you", "立即使当前角色自杀"},
				{"Restores your health and armour.", "瞬间将生命值与护甲恢复至满值"},
				{"Clears all the dirt and blood on you.", "清除角色身上的污渍与血痕"},
				{"Fills all of your snacks and armours.", "一键补满全部零食与防弹衣"},
				{"Allows you to access your wardrobe remotely.", "无需回家即可随时打开衣柜换装"},
				{"Clears your wanted level", "立即消除当前所有通缉星级"},
				{"Never gain a wanted level", "永久不会触发警察通缉"},
				{"Freeze your wanted level to the desired level", "将通缉星级锁定为指定数值"},
				{"Sets your wanted level to the desired level", "立即将通缉星级设置为指定数值"},
				{"Run faster than normal", "大幅提升角色奔跑速度"},
				{"Jump higher than normal", "大幅提升角色跳跃高度"},
				{"Allows you to fly through the map", "开启自由飞行并穿过地图障碍"},
				{"Detaches your camera and allows you to go anywhere!", "分离镜头自由浏览地图任意角落"},
				{"Allows you to roll infinitely", "解除战斗翻滚的冷却限制"},
				{"Ensures that the special ability bar never runs out", "保持特殊能力能量条永不耗尽"},
				{"You will never run out of ammo", "射击时不会消耗弹药"},
				{"Have an endless clip in your gun", "武器弹夹永不耗尽，无需换弹"},
				{"Increases the fire rate of your weapons substantially", "大幅提升武器射击速率"},
				{"Stabilize aimed bursts on foot in Story Mode while keeping vertical aim control.", "故事模式下，步行瞄准连射时抑制准星上抬，仍可手动上下瞄准。"},
				{"Fire accurate shots on foot in Story Mode while aiming with a pistol, SMG, rifle or machine gun. Paused in cover or with Rapid Fire or Custom Weapon enabled.", "故事模式下，步行瞄准时让手枪、冲锋枪、步枪和机枪的子弹沿准星方向射出。进入掩体或开启极速连射、自定义武器时暂停。"},
				{"Teleports directly to the Diamond Casino entrance", "一键传送到名钻假日赌场大门"},
				{"Teleports to Los Santos International Airport", "一键传送到洛圣都国际机场入口"},
				{"Teleports to Fort Zancudo Military Base", "一键传送到桑库多军事基地"},
				{"Teleports to Los Santos Customs (Burton Center)", "一键传送到洛圣都改车王（伯顿中心）"},
				{"Automatically locates and teleports to your owned CEO Office", "自动定位你在地图上拥有的 CEO 办公室并传送"},
				{"Automatically locates and teleports to your owned Bunker", "自动定位你在地图上拥有的地堡并传送"},
				{"Automatically locates and teleports to your owned Nightclub", "自动定位你在地图上拥有的夜总会并传送"},
				{"Automatically locates and teleports to your active Kosatka submarine", "自动定位你当前活跃的虎鲸潜艇并传送"},
				{"Every bullet you shoot explodes.", "射出的每一发子弹都会触发爆炸"},
				{"Keeps your vehicle clean and fixed", "实时自动修复并清洁当前载具"},
				{"Makes the vehicle boost when you hold the horn", "按住喇叭键即可触发火箭推进加速"},
				{"Fixes any damage to your current vehicle", "立即修复当前载具的所有损伤"},
				{"Fixes all of your destroyed personal vehicles.", "一键修复全部已损毁的个人载具"},
				{"Enters the last vehicle you were in", "瞬间回到你上一辆驾驶的载具中"},
				{"Requests your current Personal Vehicle.", "立即请求当前活跃的个人载具"},
				{"Returns your current Personal Vehicle to storage.", "将当前个人载具收回至车库"},
				{"Shows a speedometer whenever you are in a vehicle", "驾驶载具时在屏幕显示当前车速"},
				{"Prevents you from falling out of vehicles.", "撞车时防止角色从前挡风玻璃甩飞"},
				{"AI automatically drives your current vehicle to the map waypoint", "AI 自动驾驶当前载具前往地图导航点，手动转向或刹车即刻接管"},
				{"Immediately stops Auto-Drive and returns vehicle control", "立即停止自动巡航并归还载具控制权"},
				{"Choose whether Auto-Drive obeys traffic laws or drives aggressively", "选择自动巡航是遵守交规还是高速狂飙"},
				{"Target cruising speed for Auto-Drive", "设置自动巡航的目标车速"},
				{"Automatically flips your vehicle upright when rolled over", "载具翻车或侧翻停稳后自动翻正回地面"},
				{"Press Space (Handbrake) to jump your vehicle into the air", "四轮着地时按空格键（手刹键）让载具原地起跳"},
				{"Upward impulse strength for Vehicle Jump", "调整载具跳跃的起跳高度/力度"},
				{"Increases your current vehicle's acceleration and top speed", "大幅提升当前载具的引擎扭矩加速与极速"},
				{"Engine torque and top speed boost multiplier", "设置引擎加速与极速的增强倍率"},
				{"Smoothly cycles custom RGB rainbow colors on your current vehicle", "为当前载具开启流畅的自定义 RGB 彩虹渐变车漆"},
				{"Color transition speed for Rainbow Paint", "调整彩虹车漆的渐变速度"},
				{"Pushes nearby blocking NPC vehicles out of your way", "一键将周围挡路的 NPC 车辆向两侧推开"},
				{"Continuously parts nearby traffic vehicles while driving", "驾驶过程中自动将前方靠近的交通车辆向两侧推开"},
				{"Instantly repairs, clears cooldown, and delivers your current personal vehicle anywhere", "自动修复损毁/扣押、清除冷却，随时随地将当前个人载具秒送到身边"},
				{"Automatically places you inside your personal vehicle upon delivery", "个人载具送达后自动将角色传送进驾驶座"},
				{"Teleports you to the waypoint", "立即传送到地图上标记的导航点"},
				{"Automatically teleports you to the waypoint", "在地图标记导航点后自动传送过去"},
				{"Teleports you to the Objective", "立即传送到当前任务目标位置"},
				{"Show frame rate in the info overlay", "在悬浮信息栏中实时显示帧率 (FPS)"},
				{"Allows you to buy everything for free.", "商店购物免除费用"},
				{"Force-unlocks GTA+ content. Use with caution", "强制解锁 GTA+ 会员专属内容（请谨慎使用）"},

#include "zh/Common.inc"
#include "zh/Commands.inc"
#include "zh/Options.inc"
#include "zh/Properties.inc"
#include "zh/Editors.inc"
#include "zh/Panels.inc"
#include "zh/Views.inc"
#include "zh/HudExtras.inc"
#include "zh/BusinessOverview.inc"
#include "zh/DeliveryRoute.inc"
#include "zh/DeviceESP.inc"
#include "zh/DestinationCatalog.inc"
#include "zh/DrivingExtras.inc"
#include "zh/MissionGuide.inc"
#include "zh/WeaponPresets.inc"
#include "zh/VehicleProfiles.inc"
#include "zh/PersonalExtras.inc"
#include "zh/Panel.inc"
			};
			return kDict;
		}
	}

	namespace
	{
		const char* LookupZh(std::string_view key)
		{
			const auto& dict = GetZhDictionary();
			if (auto it = dict.find(key); it != dict.end())
				return it->second;
			return nullptr;
		}
	}

	bool Localization::IsChinese()
	{
		return Features::_LanguageSelector.GetState() == 0;
	}

	std::string_view Localization::ChineseText()
	{
		static const std::string text = [] {
			std::string result;
			for (const auto& [key, translation] : GetZhDictionary())
				result += translation;
			return result;
		}();
		return text;
	}

	const char* Localization::ListOption(std::string_view command, const char* option)
	{
		// Language names stay recognizable even when the current language is unfamiliar.
		if (!option)
			return "";
		if (command == "language" || !IsChinese())
			return option;
		if (command == "weather" && std::string_view(option) == "Clear")
			return TR("Clear sky");
		if (command == "diamondcasinoheistprimarytarget" && std::string_view(option) == "Gold")
			return TR("Gold bars");
		return Tr(option);
	}

	void Localization::ToggleLanguage()
	{
		Features::_LanguageSelector.SetState(IsChinese() ? 1 : 0);
	}

	const char* Localization::Tr(std::string_view key)
	{
		if (key.empty())
			return "";
		if (!IsChinese())
			return key.data();

		if (const char* zh = LookupZh(key))
			return zh;

		return key.data();
	}

	std::string Localization::TrWithId(std::string_view rawLabel, std::string_view stableId)
	{
		if (rawLabel.starts_with("##"))
			return std::string(rawLabel);

		std::string_view visible = rawLabel;
		std::string_view suffix;
		if (auto pos = rawLabel.find("##"); pos != std::string_view::npos)
		{
			visible = rawLabel.substr(0, pos);
			suffix = rawLabel.substr(pos);
		}

		std::string out;
		if (IsChinese())
		{
			if (const char* zh = LookupZh(visible))
				out.assign(zh);
			else
				out.assign(visible);
		}
		else
		{
			out.assign(visible);
		}

		if (!suffix.empty())
		{
			out.append(suffix);
		}
		else if (!stableId.empty())
		{
			// ImGui hashes only the part after ###, independent of the displayed language.
			out.append("###");
			out.append(stableId);
		}
		return out;
	}
}
