#pragma once
#include <Arduino.h>

// 水泵网关监控暗色 SPA 前端 HTML（存储于 Flash PROGMEM，不占用 RAM）
static const char INDEX_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>水泵控制节点</title>
    <style>
        :root {
            --bg-color: #0b0f19;
            --card-bg: rgba(22, 30, 49, 0.7);
            --border-color: rgba(255, 255, 255, 0.08);
            --text-main: #f1f5f9;
            --text-muted: #64748b;
            --accent-blue: #38bdf8;
            --accent-cyan: #06b6d4;
            --accent-green: #10b981;
            --accent-orange: #f97316;
            --water-alert: #22d3ee;
            --dry-normal: #64748b;
            --nav-bg: rgba(17, 24, 39, 0.95);
        }

        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
        }

        body {
            background-color: var(--bg-color);
            color: var(--text-main);
            min-height: 100vh;
            display: flex;
            flex-direction: column;
            align-items: center;
        }

        /* 顶部导航栏 */
        header {
            width: 100%;
            background: var(--nav-bg);
            border-bottom: 1px solid var(--border-color);
            padding: 0.85rem 1.5rem;
            position: sticky;
            top: 0;
            z-index: 100;
            backdrop-filter: blur(8px);
        }

        .header-main {
            max-width: 900px;
            margin: 0 auto;
            display: flex;
            justify-content: space-between;
            align-items: center;
            width: 100%;
        }

        .logo {
            font-size: 1.15rem;
            font-weight: 700;
            letter-spacing: 0.5px;
            background: linear-gradient(135deg, var(--accent-blue), var(--accent-cyan));
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
        }

        .status-dots {
            display: flex;
            gap: 0.75rem;
            align-items: center;
            font-size: 0.8rem;
            color: var(--text-muted);
            background: rgba(0, 0, 0, 0.3);
            padding: 0.3rem 0.65rem;
            border-radius: 20px;
            border: 1px solid var(--border-color);
        }

        .status-indicator {
            display: flex;
            align-items: center;
            gap: 0.35rem;
        }

        .dot {
            width: 8px;
            height: 8px;
            border-radius: 50%;
            display: inline-block;
            background: #64748B;
            transition: all 0.3s ease;
        }

        .dot.on {
            background: #10B981;
            box-shadow: 0 0 8px #10B981;
        }

        .dot.off {
            background: #EF4444;
            box-shadow: 0 0 4px #EF4444;
        }

        /* 顶部 Tab 导航风格 */
        .nav-tabs {
            display: flex;
            background-color: var(--card-bg);
            border: 1px solid var(--border-color);
            border-radius: 12px;
            padding: 0.3rem;
            margin-bottom: 0.5rem;
            gap: 0.3rem;
        }

        .tab-item {
            flex: 1;
            text-align: center;
            padding: 0.65rem 0.5rem;
            font-size: 0.88rem;
            font-weight: 600;
            color: var(--text-muted);
            border-radius: 8px;
            cursor: pointer;
            transition: all 0.2s ease;
            user-select: none;
        }

        .tab-item:hover {
            color: var(--text-main);
        }

        .tab-item.active {
            background: linear-gradient(135deg, rgba(56, 189, 248, 0.18), rgba(6, 182, 212, 0.18));
            color: var(--accent-blue);
            border: 1px solid rgba(56, 189, 248, 0.35);
        }

        .footer {
            text-align: center;
            font-size: 0.78rem;
            color: var(--text-muted);
            margin-top: 1rem;
            border-top: 1px solid var(--border-color);
            padding-top: 1rem;
            line-height: 1.8;
        }

        /* 主容器 */
        .container {
            width: 100%;
            max-width: 900px;
            padding: 1.5rem 1rem;
            display: flex;
            flex-direction: column;
            gap: 1.5rem;
        }

        /* TAB 切换 */
        .tab-content {
            display: none;
        }

        .tab-content.active {
            display: block;
        }

        .card {
            background: var(--card-bg);
            backdrop-filter: blur(16px);
            border: 1px solid var(--border-color);
            border-radius: 16px;
            padding: 1.5rem;
            box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4);
            margin-bottom: 1.5rem;
        }

        .card-title {
            font-size: 1.15rem;
            font-weight: 600;
            margin-bottom: 1.25rem;
            border-bottom: 1px solid var(--border-color);
            padding-bottom: 0.5rem;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }

        .grid-3 {
            display: grid;
            grid-template-columns: repeat(auto-fill, minmax(250px, 1fr));
            gap: 1rem;
        }

        .grid-4 {
            display: grid;
            grid-template-columns: repeat(auto-fill, minmax(200px, 1fr));
            gap: 1rem;
        }

        /* 卡片内子项 */
        .status-item {
            background: rgba(10, 15, 28, 0.6);
            border: 1px solid var(--border-color);
            border-radius: 12px;
            padding: 1rem;
            display: flex;
            flex-direction: column;
            gap: 0.5rem;
            transition: all 0.3s;
            position: relative;
        }

        .status-item.active-run {
            border-color: var(--accent-green);
            box-shadow: inset 0 0 12px rgba(16, 185, 129, 0.1);
        }

        .status-item.water-detected {
            border-color: var(--accent-cyan);
            box-shadow: inset 0 0 12px rgba(6, 182, 212, 0.15);
        }

        .status-item.manual-testing {
            border-color: var(--accent-orange);
            box-shadow: inset 0 0 12px rgba(249, 115, 22, 0.15);
        }

        .item-header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 0.25rem;
        }

        .item-title {
            font-weight: 600;
            color: var(--accent-blue);
        }

        .badge-list {
            display: flex;
            gap: 0.3rem;
        }

        .badge {
            font-size: 0.72rem;
            padding: 0.15rem 0.45rem;
            border-radius: 9999px;
            font-weight: 700;
        }

        .badge.gray {
            background: rgba(100, 116, 139, 0.15);
            color: var(--text-muted);
        }

        .badge.blue {
            background: rgba(56, 189, 248, 0.15);
            color: var(--accent-blue);
        }

        .badge.green {
            background: rgba(16, 185, 129, 0.15);
            color: var(--accent-green);
        }

        .badge.orange {
            background: rgba(249, 115, 22, 0.15);
            color: var(--accent-orange);
        }

        .item-meta {
            font-size: 0.78rem;
            color: var(--text-muted);
            line-height: 1.5;
        }

        .item-meta span {
            color: var(--text-main);
            font-weight: 500;
        }

        /* WiFi/MQTT 状态徽章 */
        .status-badge {
            font-size: 0.72rem;
            padding: 0.15rem 0.45rem;
            border-radius: 9999px;
            font-weight: 700;
        }

        .status-badge.dry {
            background: rgba(100, 116, 139, 0.15);
            color: var(--dry-normal);
        }

        .status-badge.water {
            background: rgba(6, 182, 212, 0.15);
            color: var(--water-alert);
        }

        /* 信号强度条 */
        .info-bar {
            display: flex;
            justify-content: space-between;
            align-items: center;
            flex-wrap: wrap;
            gap: 1rem;
            font-size: 0.9rem;
        }

        .signal-indicator {
            display: flex;
            align-items: center;
            gap: 0.5rem;
        }

        .signal-bar {
            display: inline-flex;
            gap: 2px;
            align-items: flex-end;
            height: 14px;
        }

        .signal-bar span {
            display: inline-block;
            width: 3px;
            background-color: rgba(255,255,255,0.2);
            border-radius: 1px;
        }

        .signal-bar span.active {
            background-color: var(--accent-green);
        }

        #sbar1 { height: 4px; }
        #sbar2 { height: 7px; }
        #sbar3 { height: 10px; }
        #sbar4 { height: 14px; }

        /* 表单 */
        .form-group {
            display: flex;
            flex-direction: column;
            gap: 0.5rem;
            margin-bottom: 1.25rem;
        }

        label {
            font-size: 0.88rem;
            font-weight: 500;
            color: var(--text-muted);
        }

        input {
            background: rgba(10, 15, 28, 0.8);
            border: 1px solid var(--border-color);
            color: var(--text-main);
            padding: 0.75rem;
            border-radius: 8px;
            font-size: 0.95rem;
            outline: none;
            width: 100%;
        }

        input:focus {
            border-color: var(--accent-blue);
        }

        .btn {
            background: linear-gradient(135deg, var(--accent-blue), var(--accent-cyan));
            color: #fff;
            border: none;
            padding: 0.8rem 1.5rem;
            border-radius: 8px;
            font-size: 0.95rem;
            font-weight: 600;
            cursor: pointer;
            transition: opacity 0.2s;
            box-shadow: 0 4px 12px rgba(56, 189, 248, 0.25);
            display: inline-flex;
            justify-content: center;
            align-items: center;
        }

        .btn:hover {
            opacity: 0.9;
        }

        .btn-pump-test {
            width: 100%;
            margin-top: 0.5rem;
            padding: 0.55rem 0.75rem;
            font-size: 0.85rem;
            font-weight: 600;
            border-radius: 8px;
            border: 1px solid rgba(56, 189, 248, 0.4);
            background: rgba(56, 189, 248, 0.14);
            color: var(--accent-blue);
            cursor: pointer;
            transition: all 0.2s;
        }

        .btn-pump-test:hover:not(:disabled) {
            background: rgba(56, 189, 248, 0.24);
        }

        .btn-pump-test.running {
            background: linear-gradient(135deg, #f97316, #ef4444);
            color: #fff;
            border-color: transparent;
            box-shadow: 0 4px 12px rgba(249, 115, 22, 0.3);
        }

        .btn-pump-test.running:hover:not(:disabled) {
            opacity: 0.92;
        }

        .btn-pump-test:disabled {
            opacity: 0.6;
            cursor: wait;
        }

        #toast {
            position: fixed;
            bottom: 2rem;
            left: 50%;
            transform: translateX(-50%) translateY(200px);
            opacity: 0;
            visibility: hidden;
            background: rgba(16, 185, 129, 0.95);
            color: white;
            padding: 0.75rem 1.75rem;
            border-radius: 50px;
            font-weight: 600;
            box-shadow: 0 8px 24px rgba(16, 185, 129, 0.3);
            transition: transform 0.3s cubic-bezier(0.175, 0.885, 0.32, 1.275), opacity 0.2s, visibility 0.2s;
            pointer-events: none;
            z-index: 1000;
            font-size: 0.9rem;
        }

        #toast.show {
            transform: translateX(-50%) translateY(0);
            opacity: 1;
            visibility: visible;
        }

        .wifi-list {
            margin-top: 0.5rem;
            max-height: 150px;
            overflow-y: auto;
            border: 1px solid var(--border-color);
            border-radius: 8px;
            background: rgba(0, 0, 0, 0.2);
            display: none;
        }
        .wifi-list.show {
            display: block;
        }
        .wifi-item {
            padding: 0.6rem 1rem;
            border-bottom: 1px solid var(--border-color);
            cursor: pointer;
            display: flex;
            justify-content: space-between;
            font-size: 0.88rem;
            transition: background 0.2s;
        }
        .wifi-item:last-child {
            border-bottom: none;
        }
        .wifi-item:hover {
            background: rgba(255, 255, 255, 0.05);
        }
        .wifi-signal {
            color: var(--accent-blue);
        }
    </style>
</head>
<body>

    <header>
        <div class="header-main">
            <div class="logo">💧 水泵控制节点</div>
            <div class="status-dots">
                <span class="status-indicator"><span class="dot" id="dot-wifi"></span>WiFi</span>
                <span class="status-indicator"><span class="dot" id="dot-mqtt"></span>MQTT</span>
            </div>
        </div>
    </header>

    <div class="container">
        <!-- 顶部导航 Tabs -->
        <nav class="nav-tabs">
            <div class="tab-item active" data-tab="tab-monitor" onclick="switchTab(this)">实时状态</div>
            <div class="tab-item" data-tab="tab-params" onclick="switchTab(this)">参数配置</div>
            <div class="tab-item" data-tab="tab-wifi" onclick="switchTab(this)">网络配置</div>
        </nav>
        <!-- 时间监控 TAB -->
        <div id="tab-monitor" class="tab-content active">
            <!-- 继电器/水泵通道列表 -->
            <div class="card">
                <div class="grid-3" id="relay-grid">
                    <!-- JS 动态渲染 -->
                </div>
            </div>
        </div>

        <!-- 参数配置 TAB -->
        <div id="tab-params" class="tab-content">
            <div class="card">
                <div class="card-title">参数配置</div>
                <form id="params-form" onsubmit="saveParams(event)">
                    <!-- 通道 1 -->
                    <div style="margin-bottom: 1.5rem; border-bottom: 1px solid var(--border-color); padding-bottom: 1rem;">
                        <h4 style="font-size: 1rem; font-weight: 600; color: var(--accent-blue); margin-bottom: 0.75rem;">通道 #1</h4>
                        <div class="form-group">
                            <label for="dur_0">预计流量时间 (分钟)</label>
                            <input type="number" id="dur_0" name="dur_0" step="any" placeholder="请输入预计流量时间" required>
                        </div>
                        <div class="form-group">
                            <label for="pump_0">水泵动作时长 (秒)</label>
                            <input type="number" id="pump_0" name="pump_0" placeholder="请输入动作时长" required>
                        </div>
                    </div>
                    
                    <!-- 通道 2 -->
                    <div style="margin-bottom: 1.5rem; border-bottom: 1px solid var(--border-color); padding-bottom: 1rem;">
                        <h4 style="font-size: 1rem; font-weight: 600; color: var(--accent-blue); margin-bottom: 0.75rem;">通道 #2</h4>
                        <div class="form-group">
                            <label for="dur_1">预计流量时间 (分钟)</label>
                            <input type="number" id="dur_1" name="dur_1" step="any" placeholder="请输入预计流量时间" required>
                        </div>
                        <div class="form-group">
                            <label for="pump_1">水泵动作时长 (秒)</label>
                            <input type="number" id="pump_1" name="pump_1" placeholder="请输入动作时长" required>
                        </div>
                    </div>

                    <!-- 通道 3 -->
                    <div style="margin-bottom: 1.5rem; border-bottom: 1px solid var(--border-color); padding-bottom: 1rem;">
                        <h4 style="font-size: 1rem; font-weight: 600; color: var(--accent-blue); margin-bottom: 0.75rem;">通道 #3</h4>
                        <div class="form-group">
                            <label for="dur_2">预计流量时间 (分钟)</label>
                            <input type="number" id="dur_2" name="dur_2" step="any" placeholder="请输入预计流量时间" required>
                        </div>
                        <div class="form-group">
                            <label for="pump_2">水泵动作时长 (秒)</label>
                            <input type="number" id="pump_2" name="pump_2" placeholder="请输入动作时长" required>
                        </div>
                    </div>

                    <button type="submit" class="btn" style="width: 100%;">保存参数</button>
                </form>
            </div>
        </div>

        <!-- 网络配置 TAB -->
        <div id="tab-wifi" class="tab-content">
            <!-- 信号强度与连接信息 -->
            <div class="card" style="padding: 1rem 1.5rem; margin-bottom: 1.25rem;">
                <div class="info-bar">
                    <div>
                        站点名称: <span id="info-station" style="font-weight: 600; color: var(--accent-cyan);">home</span><br>
                        STA SSID: <span id="info-ssid" style="font-weight: 600; color: var(--accent-blue);">未连接</span><br>
                        IP 地址: <span id="info-ip" style="font-weight: 600; color: var(--text-main);"></span>
                    </div>
                    <div class="signal-indicator">
                        <span>信号强度:</span>
                        <span id="signal-dbm" style="font-weight: 500;">-- dBm</span>
                        <div class="signal-bar" id="signal-bars">
                            <span id="sbar1"></span>
                            <span id="sbar2"></span>
                            <span id="sbar3"></span>
                            <span id="sbar4"></span>
                        </div>
                    </div>
                </div>
            </div>

            <!-- WiFi & MQTT 物理状态卡片 -->
            <div class="card" style="padding: 1rem 1.5rem; margin-bottom: 1.25rem; display: flex; flex-direction: column; gap: 0.75rem; align-items: flex-start; font-size: 0.95rem;">
                <div style="display: flex; align-items: center; gap: 0.5rem;">
                    <span style="color: var(--text-muted);">WiFi:</span>
                    <span id="wifi-status" class="status-badge dry">检测中...</span>
                </div>
                <div style="display: flex; align-items: center; gap: 0.5rem;">
                    <span style="color: var(--text-muted);">MQTT:</span>
                    <span id="mqtt-status" class="status-badge dry">检测中...</span>
                </div>
            </div>
            
            <div class="card">
                <div class="card-title">WiFi</div>
                <form id="wifi-form" onsubmit="saveWifi(event)">
                    <div class="form-group">
                        <label for="ssid">WiFi SSID</label>
                        <div style="display: flex; gap: 0.5rem;">
                            <input type="text" id="ssid" name="ssid" placeholder="请输入 WiFi SSID" style="flex: 1;" required>
                            <button type="button" class="btn" style="width: auto; padding: 0.5rem 1rem; font-size: 0.85rem;" onclick="scanWifi(this)">扫描</button>
                        </div>
                        <div id="wifi-list" class="wifi-list"></div>
                    </div>
                    <div class="form-group">
                        <label for="password">WiFi Password</label>
                        <input type="password" id="password" name="password" placeholder="请输入密码">
                    </div>

                    <div style="margin: 1.5rem 0 1rem 0; border-top: 1px solid var(--border-color); padding-top: 1rem;">
                        <h4 style="font-size: 1rem; font-weight: 600; color: var(--accent-blue); margin-bottom: 0.75rem;">网关与 MQTT 配置</h4>
                    </div>

                    <div class="form-group">
                        <label for="name">设备站点标识</label>
                        <input type="text" id="name" name="name" placeholder="例如: home" required>
                    </div>
                    <div class="form-group">
                        <label for="broker">MQTT Broker 地址</label>
                        <input type="text" id="broker" name="broker" placeholder="例如: voicevon.vicp.io" required>
                    </div>
                    <div class="form-group">
                        <label for="port">MQTT 端口</label>
                        <input type="number" id="port" name="port" min="1" max="65535" placeholder="默认: 1883" required>
                    </div>
                    <div class="form-group">
                        <label for="user">MQTT 用户名</label>
                        <input type="text" id="user" name="user" placeholder="可选，无则留空">
                    </div>
                    <div class="form-group">
                        <label for="pass_mqtt">MQTT 密码</label>
                        <input type="password" id="pass_mqtt" name="pass_mqtt" placeholder="可选，无则留空">
                    </div>

                    <button type="submit" class="btn" style="width: 100%;">保存并应用配置</button>
                </form>
            </div>
        </div>

        <div class="footer">
            <p>版本: Version 2.0</p>
            <p>版权所有: 山东卷积分公司</p>
        </div>
    </div>

    <div id="toast">保存成功，已应用并于后台重连！</div>

    <script>
        // 切换 Tab
        function switchTab(el) {
            document.querySelectorAll('.tab-item').forEach(link => link.classList.remove('active'));
            el.classList.add('active');
            
            const targetId = el.getAttribute('data-tab');
            document.querySelectorAll('.tab-content').forEach(tab => tab.classList.remove('active'));
            const targetEl = document.getElementById(targetId);
            if (targetEl) targetEl.classList.add('active');

            if (targetId === 'tab-wifi') {
                fetchWifi();
            } else if (targetId === 'tab-params') {
                fetchParams();
            }
        }

        async function fetchParams() {
            try {
                const res = await fetch('/api/paramconfig');
                const data = await res.json();
                document.getElementById('dur_0').value = data.dur_0 !== undefined ? data.dur_0 : '';
                document.getElementById('pump_0').value = data.pump_0 !== undefined ? data.pump_0 : '';
                document.getElementById('dur_1').value = data.dur_1 !== undefined ? data.dur_1 : '';
                document.getElementById('pump_1').value = data.pump_1 !== undefined ? data.pump_1 : '';
                document.getElementById('dur_2').value = data.dur_2 !== undefined ? data.dur_2 : '';
                document.getElementById('pump_2').value = data.pump_2 !== undefined ? data.pump_2 : '';
            } catch (err) {
                console.error("Fetch parameter credentials error:", err);
            }
        }

        async function saveParams(e) {
            e.preventDefault();
            const form = document.getElementById('params-form');
            const params = new URLSearchParams(new FormData(form));
            try {
                const res = await fetch('/api/paramconfig', { method: 'POST', body: params });
                if (res.ok) {
                    showToast();
                } else {
                    alert("保存参数失败！");
                }
            } catch (err) {
                alert("请求错误：" + err);
            }
        }

        async function fetchWifi() {
            try {
                const res = await fetch('/api/sysconfig');
                const data = await res.json();
                document.getElementById('ssid').value = data.ssid || '';
                document.getElementById('password').value = data.pass || '';
                document.getElementById('name').value = data.name || 'home';
                document.getElementById('broker').value = data.broker || 'voicevon.vicp.io';
                document.getElementById('port').value = data.port || 1883;
                document.getElementById('user').value = data.user || '';
                document.getElementById('pass_mqtt').value = data.pass_mqtt || '';
            } catch (err) {
                console.error("Fetch system credentials error:", err);
            }
        }

        // 保存配置
        async function saveWifi(e) {
            e.preventDefault();
            const form = document.getElementById('wifi-form');
            const params = new URLSearchParams(new FormData(form));
            try {
                const res = await fetch('/api/sysconfig', { method: 'POST', body: params });
                if (res.ok) {
                    showToast();
                } else {
                    alert("保存配置失败！");
                }
            } catch (err) {
                alert("请求错误：" + err);
            }
        }

        let toastTimer = null;
        function showToast(msg = '保存成功，已应用并于后台重连！', isError = false) {
            const t = document.getElementById('toast');
            t.textContent = msg;
            t.style.background = isError ? 'rgba(239, 68, 68, 0.95)' : 'rgba(16, 185, 129, 0.95)';
            t.classList.add('show');
            if (toastTimer) clearTimeout(toastTimer);
            toastTimer = setTimeout(() => t.classList.remove('show'), 3000);
        }

        const pumpTestPending = [false, false, false];
        const pumpTestRunning = [false, false, false];

        async function togglePumpTest(idx) {
            if (pumpTestPending[idx]) return;
            const action = pumpTestRunning[idx] ? 'stop' : 'start';
            const btn = document.getElementById(`ch-test-btn-${idx}`);
            pumpTestPending[idx] = true;
            if (btn) {
                btn.disabled = true;
                btn.textContent = '操作中...';
            }

            try {
                const params = new URLSearchParams({ ch: String(idx), action });
                const res = await fetch('/api/pump_test', { method: 'POST', body: params });
                if (res.ok) {
                    const result = await res.json();
                    pumpTestRunning[idx] = !!result.manual_test;
                    showToast(result.manual_test ? `通道 #${idx + 1} 已开启水泵 (15秒)` : `通道 #${idx + 1} 已停止水泵测试`);
                } else {
                    showToast(`通道 #${idx + 1} 操作失败`, true);
                }
            } catch (err) {
                showToast(`通道 #${idx + 1} 请求失败`, true);
            } finally {
                pumpTestPending[idx] = false;
                await updateDashboard();
            }
        }

        // 扫描附近 WiFi
        async function scanWifi(btn) {
            const orig = btn.textContent;
            btn.textContent = "扫描中...";
            btn.disabled = true;
            const list = document.getElementById('wifi-list');
            list.innerHTML = '<div style="padding: 0.75rem 1rem; font-size: 0.85rem; color: var(--text-muted); text-align: center;">扫描附近 WiFi 热点中...</div>';
            list.classList.add('show');
            
            try {
                const res = await fetch('/api/scan');
                const data = await res.json();
                list.innerHTML = '';
                if (data.networks && data.networks.length > 0) {
                    data.networks.forEach(net => {
                        const div = document.createElement('div');
                        div.className = 'wifi-item';
                        const ssidSpan = document.createElement('span');
                        ssidSpan.textContent = net.ssid;
                        const rssiSpan = document.createElement('span');
                        rssiSpan.className = 'wifi-signal';
                        rssiSpan.textContent = `${net.rssi} dBm`;
                        div.appendChild(ssidSpan);
                        div.appendChild(rssiSpan);
                        div.onclick = () => {
                            document.getElementById('ssid').value = net.ssid;
                            list.classList.remove('show');
                        };
                        list.appendChild(div);
                    });
                } else {
                    list.innerHTML = '<div style="padding: 0.75rem 1rem; font-size: 0.85rem; color: var(--text-muted); text-align: center;">未找到可用的 WiFi 网络</div>';
                }
            } catch (err) {
                list.innerHTML = '<div style="padding: 0.75rem 1rem; font-size: 0.85rem; color: #ef4444; text-align: center;">扫描失败</div>';
            } finally {
                btn.textContent = orig;
                btn.disabled = false;
            }
        }

        // 渲染信号条
        function updateSignalStrength(rssi) {
            const dbmSpan = document.getElementById('signal-dbm');
            const bars = [
                document.getElementById('sbar1'),
                document.getElementById('sbar2'),
                document.getElementById('sbar3'),
                document.getElementById('sbar4')
            ];
            
            bars.forEach(b => b.classList.remove('active'));

            if (rssi === 0 || rssi < -100) {
                dbmSpan.textContent = "无信号";
                return;
            }

            dbmSpan.textContent = rssi + " dBm";
            
            bars[0].classList.add('active'); // 至少有 1 格
            if (rssi > -85) bars[1].classList.add('active');
            if (rssi > -70) bars[2].classList.add('active');
            if (rssi > -55) bars[3].classList.add('active');
        }

        // 核心轮询更新函数
        async function updateDashboard() {
            try {
                const res = await fetch('/api/data');
                const data = await res.json();

                // 更新顶部常驻状态指示灯
                const dotWifi = document.getElementById('dot-wifi');
                const dotMqtt = document.getElementById('dot-mqtt');
                if (dotWifi) dotWifi.className = 'dot ' + (data.wifi_connected ? 'on' : 'off');
                if (dotMqtt) dotMqtt.className = 'dot ' + (data.mqtt_connected ? 'on' : 'off');

                // 更新 Wi-Fi 和 MQTT 状态显示
                const wifiBadge = document.getElementById('wifi-status');
                const mqttBadge = document.getElementById('mqtt-status');
                if (wifiBadge) {
                    wifiBadge.textContent = data.wifi_connected ? '已连接' : '未连接';
                    wifiBadge.className = data.wifi_connected ? 'status-badge water' : 'status-badge dry';
                }
                if (mqttBadge) {
                    mqttBadge.textContent = data.mqtt_connected ? '已连接' : '未连接';
                    mqttBadge.className = data.mqtt_connected ? 'status-badge water' : 'status-badge dry';
                }

                // 1. 更新顶部连接信息与信号强度
                document.getElementById('info-ssid').textContent = data.ssid || "未连接";
                document.getElementById('info-station').textContent = data.station || "home";
                if (data.ip) {
                    document.getElementById('info-ip').textContent = data.ip;
                } else {
                    document.getElementById('info-ip').textContent = "未获取";
                }
                updateSignalStrength(data.rssi);

                // 如果当前激活的不是监控页，则直接返回，不渲染下方组件列表
                if (!document.getElementById('tab-monitor').classList.contains('active')) {
                    return;
                }

                // 2. 更新 3 个 Relay/水泵控制通道（就地更新 DOM，避免每秒重建丢失按钮点击）
                const stNames = { 0: '空管', 1: '有液', 2: '等待', 3: '故障' };
                const relayGrid = document.getElementById('relay-grid');
                if (relayGrid.children.length !== data.relays.length) {
                    relayGrid.innerHTML = '';
                    data.relays.forEach((r, idx) => {
                        const chDiv = document.createElement('div');
                        chDiv.id = `relay-card-${idx}`;
                        chDiv.className = 'status-item';
                        chDiv.innerHTML = `
                            <div class="item-header">
                                <span class="item-title" id="ch-title-${idx}">通道 #${r.id}</span>
                                <div class="badge-list">
                                    <span class="badge gray" id="ch-badge-active-${idx}">空闲</span>
                                    <span class="badge gray" id="ch-badge-pump-${idx}">水泵关</span>
                                    <span class="badge orange" id="ch-badge-test-${idx}" style="display: none;">测试中</span>
                                </div>
                            </div>
                            <div class="item-meta">
                                <div>当前阶段: <span id="ch-stage-${idx}">Stage ${r.stage}</span></div>
                                <div>累计开启: <span id="ch-count-${idx}">${r.on_count} 次</span></div>
                                <div>热脉冲态: <span id="ch-state-${idx}">--</span></div>
                                <div>温度/衰减: <span id="ch-temp-${idx}">-- / --</span></div>
                            </div>
                            <button type="button" class="btn-pump-test" id="ch-test-btn-${idx}">开启水泵 (15秒)</button>
                        `;
                        relayGrid.appendChild(chDiv);
                        document.getElementById(`ch-test-btn-${idx}`).onclick = () => togglePumpTest(idx);
                    });
                }

                data.relays.forEach((r, idx) => {
                    const s = (data.sensors && data.sensors[idx]) ? data.sensors[idx] : {};
                    const tStr = (s.temp_c === null || s.temp_c === undefined) ? '--' : `${Number(s.temp_c).toFixed(2)} ℃`;
                    const rStr = (s.cool_ratio === null || s.cool_ratio === undefined) ? '--' : `${(Number(s.cool_ratio) * 100).toFixed(1)}%`;
                    const stStr = stNames[s.state] || '--';
                    const stColor = s.state === 1 ? 'var(--accent-cyan)' : (s.state === 3 ? '#ff5252' : '#94a3b8');
                    const isTesting = !!r.manual_test;

                    const chDiv = document.getElementById(`relay-card-${idx}`);
                    chDiv.className = `status-item${r.active ? ' active-run' : ''}${isTesting ? ' manual-testing' : ''}`;

                    document.getElementById(`ch-title-${idx}`).textContent = `通道 #${r.id} ${s.heating ? '🔥' : ''}`;

                    const badgeActive = document.getElementById(`ch-badge-active-${idx}`);
                    badgeActive.className = `badge ${r.active ? 'green' : 'gray'}`;
                    badgeActive.textContent = r.active ? '采样中' : '空闲';

                    const badgePump = document.getElementById(`ch-badge-pump-${idx}`);
                    badgePump.className = `badge ${r.pump_on ? 'orange' : 'gray'}`;
                    badgePump.textContent = r.pump_on ? '水泵开' : '水泵关';

                    const badgeTest = document.getElementById(`ch-badge-test-${idx}`);
                    badgeTest.style.display = isTesting ? 'inline-block' : 'none';

                    document.getElementById(`ch-stage-${idx}`).textContent = `Stage ${r.stage}`;
                    document.getElementById(`ch-count-${idx}`).textContent = `${r.on_count} 次`;

                    const stateEl = document.getElementById(`ch-state-${idx}`);
                    stateEl.style.color = stColor;
                    stateEl.textContent = stStr;

                    document.getElementById(`ch-temp-${idx}`).textContent = `${tStr} / ${rStr}`;

                    const btn = document.getElementById(`ch-test-btn-${idx}`);
                    if (!pumpTestPending[idx]) {
                        pumpTestRunning[idx] = isTesting;
                        btn.disabled = false;
                        if (isTesting) {
                            btn.className = 'btn-pump-test running';
                            btn.textContent = `停止测试 (剩余 ${r.test_remain_sec}s)`;
                        } else {
                            btn.className = 'btn-pump-test';
                            btn.textContent = '开启水泵 (15秒)';
                        }
                    }
                });

                // 传感器卡片已移除，此处不再进行渲染

            } catch (err) {
                console.error("Fetch dashboard data error:", err);
            }
        }

        // 定时轮询 (1 秒刷新)
        setInterval(updateDashboard, 1000);
        updateDashboard();
    </script>
</body>
</html>
)rawhtml";
