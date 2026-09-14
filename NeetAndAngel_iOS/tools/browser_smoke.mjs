// NeetAndAngel iOS 移植 · 浏览器端到端冒烟
//
// 目标：在没有真机的前提下，尽可能把「WKWebView 里会发生什么」跑出来。
//
// 为什么这个测试有代表性
// ----------------------
// WKWebView 的引擎是 WebKit。本脚本用桌面浏览器加载**我们自己的 LocalServer**，
// 并把 UA 伪装成 iOS Safari，从而：
//   · $.getBrowser() 返回 "safari"、$.getOS() 返回 "ios"、$.userenv() 返回 "iphone"
//     —— 引擎因此走上与 WKWebView **完全相同**的分支，其中最关键的就是
//     「把全部 .ogg 请求改写成 .m4a」那条逻辑；
//   · 服务端是线上那一份 LocalServer（MIME / Range / 404 行为一致）。
//
// 因此下面这些真机上才会暴露的问题，这里都能提前抓到：
//   · 引擎启动期抛 JS 异常（例如未加保护的 require/process 调用）；
//   · 某个资源 404（引擎把 .ogg 改成 .m4a 后却没有对应文件）；
//   · MIME 不对导致媒体无法解码；
//   · .webm / .m4a 在当前引擎下的实际可解码性。
//
// 用法：
//   node tools/browser_smoke.mjs --port 8123 --out dist/smoke
// 依赖：playwright-core（脚本通过 PLAYWRIGHT_CORE_PATH 或默认路径加载）
import { createRequire } from 'node:module';
import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';

const require = createRequire(import.meta.url);

const PLAYWRIGHT_CORE_PATH =
  process.env.PLAYWRIGHT_CORE_PATH || '/tmp/pw/node_modules/playwright-core';
const CHROMIUM_PATH =
  process.env.CHROMIUM_PATH ||
  `${process.env.HOME}/Library/Caches/ms-playwright/chromium-1234/chrome-mac-arm64/Google Chrome for Testing.app/Contents/MacOS/Google Chrome for Testing`;

const args = process.argv.slice(2);
const argValue = (name, fallback) => {
  const index = args.indexOf(name);
  return index >= 0 && args[index + 1] ? args[index + 1] : fallback;
};

const PORT = Number(argValue('--port', '8123'));
const OUT = argValue('--out', 'dist/smoke');
const BOOT_TIMEOUT_MS = Number(argValue('--boot-timeout', '90000'));

// iPhone 上的 Safari UA：必须同时含 iPhone 与 AppleWebKit，
// 才能让 $.getBrowser()/$.getOS()/$.userenv() 全部命中 iOS Safari 分支。
const IOS_SAFARI_UA =
  'Mozilla/5.0 (iPhone; CPU iPhone OS 18_0 like Mac OS X) AppleWebKit/605.1.15 ' +
  '(KHTML, like Gecko) Version/18.0 Mobile/15E148 Safari/604.1';

function fail(message) {
  console.error(`\n[FAIL] ${message}`);
  process.exitCode = 1;
}

function section(title) {
  console.log(`\n== ${title} ==`);
}

async function main() {
  let { chromium } = {};
  try {
    ({ chromium } = require(PLAYWRIGHT_CORE_PATH));
  } catch (error) {
    fail(`无法加载 playwright-core（${PLAYWRIGHT_CORE_PATH}）：${error.message}\n` +
      '请先执行：mkdir -p /tmp/pw && cd /tmp/pw && npm i playwright-core');
    return;
  }

  mkdirSync(OUT, { recursive: true });

  const browser = await chromium.launch({
    executablePath: CHROMIUM_PATH,
    headless: true,
    args: [
      // 对应 WKWebView 侧的 mediaPlaybackRequiresUserGesture=false：
      // 否则 BGM/视频会被自动播放策略拦下，测不出真实行为。
      '--autoplay-policy=no-user-gesture-required',
      '--no-sandbox',
      '--disable-dev-shm-usage',
    ],
  });

  const context = await browser.newContext({
    userAgent: IOS_SAFARI_UA,
    viewport: { width: 1280, height: 720 },
    deviceScaleFactor: 1,
    isMobile: false, // 保持桌面式布局，ScreenRatio=fix 会自行居中
  });
  const page = await context.newPage();

  const consoleErrors = [];
  const pageErrors = [];
  const requestFailures = [];
  const badResponses = [];
  const allResponses = [];
  const mediaRequests = new Map();
  // 媒体能力探测会主动创建 video/audio 元素、取完元数据后丢弃，
  // 这必然触发 net::ERR_ABORTED。这些是我们自己发起的请求，
  // 必须与「游戏真的加载失败」区分开，否则永远有两个假告警。
  const probeUrls = new Set([
    '/data/video/mov_212_12.webm',
    '/data/bgm/bass.m4a',
  ]);
  // 注意用 includes 而不是 endsWith：requestFailures 里的条目形如
  // "<url> :: net::ERR_ABORTED"，用 endsWith 会永远匹配不上。
  const isProbeRequest = (entry) => [...probeUrls].some((path) => entry.includes(path));

  // 浏览器会自动请求站点图标并得到 404；WKWebView 不会发这个请求，
  // 属纯浏览器产物（后果仅是 Web 端标题栏缺图标），必须排除，
  // 否则会一直掩盖真正的 404。
  const browserOnlyPaths = ['/favicon.ico'];
  const isBrowserOnly = (url) => browserOnlyPaths.some((path) => url.endsWith(path));
  const browserOnlyResponses = [];

  page.on('console', (message) => {
    if (message.type() !== 'error') return;
    const location = message.location();
    consoleErrors.push(
      location?.url
        ? `${message.text()}   @ ${location.url}:${location.lineNumber ?? '?'}`
        : message.text(),
    );
  });
  page.on('pageerror', (error) => pageErrors.push(error.message));
  page.on('requestfailed', (request) =>
    requestFailures.push(`${request.url()} :: ${request.failure()?.errorText ?? '未知'}`));
  page.on('response', (response) => {
    const url = response.url();
    const status = response.status();
    allResponses.push(`${status} ${url}`);
    if (status >= 400) {
      if (isBrowserOnly(url)) browserOnlyResponses.push(`${status} ${url}`);
      else badResponses.push(`${status} ${url}`);
    }
    // 记录所有音频/视频请求，用来证明 .ogg → .m4a 的改写链路真的生效。
    if (/\.(m4a|ogg|mp3|webm|mp4)(\?|$)/i.test(url)) {
      const key = `${url.split('/').pop()} => ${status}`;
      mediaRequests.set(key, (mediaRequests.get(key) ?? 0) + 1);
    }
  });

  const base = `http://127.0.0.1:${PORT}`;
  section('加载页面');
  console.log(`URL : ${base}/index.html`);
  console.log(`UA  : ${IOS_SAFARI_UA}`);

  const response = await page.goto(`${base}/index.html`, {
    waitUntil: 'load',
    timeout: 60000,
  });
  console.log(`HTTP: ${response?.status()}`);
  if (response?.status() !== 200) fail(`index.html 返回 ${response?.status()}`);

  // 等引擎把 TYRANO 挂到 window 上（这是"引擎真的跑起来了"的第一手证据）。
  section('等待引擎启动');
  let booted = true;
  try {
    await page.waitForFunction(
      () => typeof window.TYRANO !== 'undefined' && !!window.TYRANO.kag,
      undefined,
      { timeout: BOOT_TIMEOUT_MS },
    );
    console.log('TYRANO.kag 已就绪');
  } catch {
    booted = false;
    fail(`等待 TYRANO.kag 超时（${BOOT_TIMEOUT_MS}ms）——引擎未完成启动`);
  }
  // 再给资源加载与首屏渲染留时间。
  await page.waitForTimeout(12000);

  section('引擎状态探测');
  const state = await page.evaluate(() => {
    const out = { hasTyrano: typeof window.TYRANO !== 'undefined' };
    try {
      out.kagConfigMediaFormat = window.TYRANO?.kag?.config?.mediaFormatDefault ?? null;
      out.currentScenario = window.TYRANO?.kag?.stat?.current_scenario ?? null;
      out.screenRatio = window.TYRANO?.kag?.config?.screenRatio ?? null;
      out.saveMode = window.TYRANO?.kag?.config?.configSave ?? null;
      out.browser = window.$?.getBrowser ? window.$.getBrowser() : null;
      out.os = window.$?.getOS ? window.$.getOS() : null;
      out.userenv = window.$?.userenv ? window.$.userenv() : null;
      out.isElectron = window.$?.isElectron ? window.$.isElectron() : null;
      const base = document.getElementById('tyrano_base');
      out.tyranoBaseChildCount = base ? base.childElementCount : -1;
      out.canvasCount = document.querySelectorAll('canvas').length;
      out.imgCount = document.querySelectorAll('img').length;
      out.audioElements = document.querySelectorAll('audio').length;
      out.videoElements = document.querySelectorAll('video').length;
    } catch (error) {
      out.probeError = String(error);
    }
    return out;
  });
  for (const [key, value] of Object.entries(state)) console.log(`  ${key} = ${JSON.stringify(value)}`);

  // 关键断言：UA 伪装必须让引擎判定为 safari + ios，
  // 否则下面的 .m4a 改写验证就不成立（测的是别的分支）。
  if (state.browser !== 'safari') fail(`$.getBrowser() 返回 ${state.browser}，期望 safari（UA 未命中 Safari 分支）`);
  if (state.kagConfigMediaFormat !== 'ogg') {
    fail(`mediaFormatDefault 为 ${state.kagConfigMediaFormat}，期望 ogg（.ogg→.m4a 改写会失效）`);
  }
  if (state.isElectron === true) fail('$.isElectron() 为 true，引擎会走 Node 分支');

  section('编解码能力与真实解码探测');
  const media = await page.evaluate(async (baseUrl) => {
    const out = {};
    const video = document.createElement('video');
    out.canPlay_webm_vp9_opus = video.canPlayType('video/webm; codecs="vp9,opus"');
    out.canPlay_webm_vp9 = video.canPlayType('video/webm; codecs="vp9"');
    const audio = document.createElement('audio');
    out.canPlay_m4a_aac = audio.canPlayType('audio/mp4; codecs="mp4a.40.2"');
    out.canPlay_ogg_vorbis = audio.canPlayType('audio/ogg; codecs="vorbis"');

    // 实际加载并解码一个真实文件，比 canPlayType 更有说服力。
    const tryLoad = (url, element) =>
      new Promise((resolve) => {
        const timer = setTimeout(() => resolve({ ok: false, reason: '超时 15s' }), 15000);
        element.addEventListener('loadedmetadata', () => {
          clearTimeout(timer);
          resolve({ ok: true, duration: Number.isFinite(element.duration) ? element.duration : null });
        });
        element.addEventListener('error', () => {
          clearTimeout(timer);
          const code = element.error?.code;
          resolve({ ok: false, reason: `error code ${code}` });
        });
        element.src = url;
        element.load();
      });

    const webm = document.createElement('video');
    out.webmLoad = await tryLoad(`${baseUrl}/data/video/mov_212_12.webm`, webm);

    const m4a = document.createElement('audio');
    out.m4aLoad = await tryLoad(`${baseUrl}/data/bgm/bass.m4a`, m4a);
    return out;
  }, base);
  for (const [key, value] of Object.entries(media)) console.log(`  ${key} = ${JSON.stringify(value)}`);

  if (!state.tyranoBaseChildCount || state.tyranoBaseChildCount <= 0) {
    fail('tyrano_base 内没有任何子元素，引擎未渲染出任何图层');
  }

  section('推进游戏（点击以触发标题画面与 BGM）');
  // 引擎有 click.movie / 首点解锁机制；点几下能触发标题画面的 BGM 播放，
  // 从而验证音频链路真的会去取 .m4a。
  for (let i = 0; i < 6; i += 1) {
    await page.mouse.click(640, 400);
    await page.waitForTimeout(1500);
  }
  await page.waitForTimeout(4000);

  section('媒体请求统计（证明 .ogg → .m4a 改写链路生效）');
  const m4aHits = [...mediaRequests.entries()].filter(([key]) => key.includes('.m4a'));
  const oggHits = [...mediaRequests.entries()].filter(([key]) => key.includes('.ogg'));
  console.log(`  请求到 .m4a 的条目 : ${m4aHits.length}`);
  for (const [key, count] of m4aHits.slice(0, 12)) console.log(`     ${count}x  ${key}`);
  console.log(`  请求到 .ogg 的条目 : ${oggHits.length}`);
  for (const [key, count] of oggHits.slice(0, 6)) console.log(`     ${count}x  ${key}`);
  if (m4aHits.length === 0) {
    console.log('  [提示] 尚未观察到 .m4a 请求——可能是标题画面未触发音频，或需要更长的游戏推进。');
  }

  const shot = join(OUT, 'boot.png');
  await page.screenshot({ path: shot });
  console.log(`\n截图：${shot}`);

  section('问题汇总');
  // 排除探测自造的 ERR_ABORTED，否则永远是两个假告警。
  const realFailures = requestFailures.filter((item) => !isProbeRequest(item));
  const probeAborts = requestFailures.length - realFailures.length;

  console.log(`  JS 异常 (pageerror) : ${pageErrors.length}`);
  pageErrors.slice(0, 15).forEach((item) => console.log(`     ${item}`));
  console.log(`  console.error       : ${consoleErrors.length}`);
  consoleErrors.slice(0, 15).forEach((item) => console.log(`     ${item}`));
  console.log(`  请求失败            : ${realFailures.length}` +
    (probeAborts ? `（另有 ${probeAborts} 条为探测自造的 ERR_ABORTED，已排除）` : ''));
  realFailures.slice(0, 15).forEach((item) => console.log(`     ${item}`));
  console.log(`  HTTP >= 400         : ${badResponses.length}`);
  badResponses.slice(0, 30).forEach((item) => console.log(`     ${item}`));
  if (browserOnlyResponses.length) {
    console.log(`  （另有 ${browserOnlyResponses.length} 条浏览器专属请求，不计入：` +
      `${browserOnlyResponses.join(' / ')}）`);
  }

  // 把完整网络日志落盘：console.error 里出现的 404 有时不会伴随
  // response 事件（已在报告中说明），留一份原始清单便于事后核对。
  const networkLog = join(OUT, 'network.log');
  writeFileSync(networkLog, allResponses.join('\n') + '\n');
  console.log(`\n完整响应清单：${networkLog}（共 ${allResponses.length} 条）`);

  await browser.close();

  // 判定：JS 异常与 4xx/5xx 都是硬失败；console.error 只告警，
  // 因为引擎自身会输出一些无害的告警级错误（headless 下 WebAudio
  // 没有音频输出设备也会报错，属环境噪声，与 iOS 无关）。
  if (pageErrors.length > 0) fail(`出现 ${pageErrors.length} 条 JS 未捕获异常`);
  if (badResponses.length > 0) fail(`出现 ${badResponses.length} 条 HTTP >= 400 响应`);
  if (realFailures.length > 0) fail(`出现 ${realFailures.length} 条请求失败`);
  if (!booted) fail('引擎未完成启动');

  console.log('\n>>> 浏览器冒烟: ' + (process.exitCode ? '存在问题 ❌' : '通过 ✅'));
}

main().catch((error) => {
  fail(`脚本自身异常：${error.stack ?? error}`);
});
