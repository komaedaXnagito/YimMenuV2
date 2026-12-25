-- YimMenuV2 | 亲力亲为洗车行
-- F8 直接尝试启动洗钱任务脚本。是否正式接单以游戏下发的任务目标为准。
if not natives.are_natives_loaded() then natives.load_natives() end

local title = "亲力亲为洗车行"
local work = "fm_content_car_wash_work"
local detailing = "fm_content_car_wash_detailing"
local freemodeStack = 92500 -- eStackSizes::MULTIPLAYER_FREEMODE
local busy = false

local count = SCRIPT.GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH

local function inFreemode()
    return network.is_session_started() and count("freemode") > 0
        and not NETWORK.NETWORK_IS_IN_TRANSITION() and not NETWORK.NETWORK_IS_ACTIVITY_SESSION()
        and not STREAMING.IS_PLAYER_SWITCH_IN_PROGRESS()
end

-- run_as_script resolves only the first thread of a given name. Don't infer
-- participation when that lookup is ambiguous or the thread just disappeared.
local function inspect(name)
    local state = { count = count(name) }
    if state.count == 1 then
        scripts.run_as_script(name, function()
            state.id = SCRIPT.GET_ID_OF_THIS_THREAD()
            state.joined = NETWORK.NETWORK_IS_PLAYER_A_PARTICIPANT(PLAYER.PLAYER_ID())
        end)
    end
    return state
end

local function describe(state)
    if state.count == 0 then return "未运行" end
    if state.joined == true then return "运行中，角色已参与" end
    if state.joined == false then return "运行中，角色未参与" end
    return "运行中，参与状态未知"
end

local function status()
    local job, wash = inspect(work), inspect(detailing)
    local text = "洗钱脚本：" .. describe(job) .. "。普通洗车脚本：" .. describe(wash) .. "。"
    log.info(text .. (" work=%d/%s detailing=%d/%s"):format(job.count, tostring(job.id), wash.count, tostring(wash.id)))
    return job, wash, text
end

local function checkReady()
    if not inFreemode() then error("请在在线模式的自由模式下接单。", 0) end
    local job, wash, text = status()
    if job.count > 0 then
        error(text .. "未重复启动。若没有任务目标，请通过拉夫或店内电脑接单。", 0)
    end
    if wash.count > 0 and wash.joined ~= false then
        error(text .. "请先确认普通洗车任务已结束。", 0)
    end
    local player = PLAYER.PLAYER_ID()
    if not PLAYER.IS_PLAYER_PLAYING(player) or not PLAYER.CAN_PLAYER_START_MISSION(player)
        or CUTSCENE.IS_CUTSCENE_ACTIVE() or HUD.IS_PAUSE_MENU_ACTIVE() or HUD.IS_WARNING_MESSAGE_ACTIVE()
        or HUD.IS_MP_TEXT_CHAT_TYPING() or HUD.IS_SOCIAL_CLUB_ACTIVE() then
        error("当前无法接单，请等角色恢复自由活动后重试。", 0)
    end
end

local function launch()
    local deadline = util.time() + 5000
    while not SCRIPT.HAS_SCRIPT_LOADED(work) do
        if not inFreemode() then error("战局已切换，已取消启动。", 0) end
        if util.time() >= deadline then error("洗钱任务脚本加载超时。", 0) end
        script.yield()
    end
    checkReady()
    return BUILTIN.START_NEW_SCRIPT(work, freemodeStack)
end

local function request()
    checkReady()
    if not SCRIPT.DOES_SCRIPT_EXIST(work) then
        error("当前游戏版本没有对应的洗钱任务脚本。", 0)
    end

    SCRIPT.REQUEST_SCRIPT(work)
    local ok, thread = pcall(launch)
    SCRIPT.SET_SCRIPT_AS_NO_LONGER_NEEDED(work)
    if not ok then error(thread, 0) end
    if not thread or thread <= 0 then error("游戏未启动洗钱任务脚本。", 0) end
    log.info("已启动本地洗钱脚本，等待角色参与，thread=" .. thread)

    local deadline = util.time() + 12000
    local joinedSince
    repeat
        script.yield(250)
        if not inFreemode() then error("已离开自由模式，停止检查。", 0) end
        if not SCRIPT.IS_THREAD_ACTIVE(thread) then
            error("任务脚本已退出，未确认接单。请通过拉夫或店内电脑接单。", 0)
        end
        local job = inspect(work)
        if job.id == thread and job.joined then
            joinedSince = joinedSince or util.time()
            if util.time() - joinedSince >= 1500 then
                log.info("角色已参与洗钱脚本，无法确认游戏是否下发任务目标。")
                notify.info(title, "角色已参与洗钱脚本。若未出现任务目标，请通过拉夫或店内电脑接单。")
                return
            end
        else
            joinedSince = nil
        end
    until util.time() >= deadline
    status()
    error("脚本已启动，但未确认角色加入任务。请检查游戏内的任务提示。", 0)
end

local function start()
    if busy then return end
    busy = true
    local ok, message = pcall(request)
    busy = false
    if not ok then
        log.warn(tostring(message))
        notify.warn(title, tostring(message), 8000)
    end
end

menu.set_menu_name(title)
local group = menu.get_submenu():add_category("洗钱任务"):add_group("直接启动", 2)
local quick = group:add_button("hands_on_quick_job", "启动洗钱任务",
    "直接尝试启动洗钱任务脚本。请以游戏下发的任务目标为准。", start)
group:add_button("hands_on_status", "检查状态", "查看洗钱和普通洗车脚本的运行情况及角色参与状态。", function()
    if not inFreemode() then return notify.info(title, "请在自由模式下检查。") end
    local _, _, text = status()
    notify.info(title, text, 8000)
end)
local shortcut = group:add_checkbox("hands_on_f8", "F8 快速接单", "关闭菜单后按 F8 直接启动。", true)

event.register_handler(menu_event.WndProc, function(_, message, key)
    -- WM_KEYUP / VK_F8. Queue the command so all game calls run on the script thread.
    if message == 0x0101 and key == 0x77 and not busy and not menu.is_open() and shortcut:get_value() then
        quick:call()
    end
end)
