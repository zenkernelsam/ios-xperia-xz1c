// NeetAndAngel iOS 移植 · 深度验证（进游戏 + 真实存档 + 刷新持久化）
//
// 为什么必须做这一轮
// ------------------
// 读引擎源码后确认了两件真机上会很要命的事：
//
//  1. `$.setStorageWeb` 里**压缩那行是注释掉的**：
//        //localStorage.setItem(key, LZString.compress(escape(val)));
//        localStorage.setItem(key, escape(val));
//     所以 webstorage 模式存的是**未压缩**内容；而 `escape()` 会把非 ASCII
//     字符膨胀成 `%uXXXX`（6 字节/字），日文文本与 base64 缩略图都会显著放大。
//
//  2. `array_save.data[num] = data; $.setStorage(projectID+"_tyrano_data", ...)`
//     —— **全部存档槽位共用同一个 localStorage key**。一旦超出配额，
//     `setItem` 抛异常后只 `console.error` 就 return，玩家侧表现为
//     「点了存档但没反应」，且**可能连带已有存档一起丢**。
//
// 因此「存档能不能用」不能靠推断，必须实测：真实存一次档、量出体积、
// 再刷新页面确认还在（刷新能过，就说明 origin 稳定 + 持久化可用，
// 这正对应真机上「固定端口 8123」那条设计）。
//
// 用法：
//   node tools/browser_gameplay.mjs --port 8123 --out dist/smoke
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
// 由截图量出的「重新開始」按钮中心点（1280x720 坐标系）。
const NEW_GAME = { x: 216, y: 424 };
const ADVANCE_CLICKS = Number(argValue('--advance', '20'));

const IOS_SAFARI_UA =
  'Mozilla/5.0 (iPhone; CPU iPhone OS 18_0 like Mac OS X) AppleWebKit/605.1.15 ' +
  '(KHTML, like Gecko) Version/18.0 Mobile/15E148 Safari/604.1';

let exitCode = 0;
function fail(message) {
  console.error(`\n[FAIL] ${message}`);
  exitCode = 1;
}
function section(title) {
  console.log(`\n== ${title} ==`);
}

// 在页面内量 localStorage：本地存储按 UTF-16 字符计，保守按 2 字节/字符估算，
// 同时报告字符数，便于与浏览器配额（通常按 UTF-16 单元计 5MB=5,242,880 单元）对照。
const MEASURE_JS = () => {
  const keys = [];
  let chars = 0;
  for (let i = 0; i < localStorage.length; i += 1) {
    const key = localStorage.key(i);
    const value = localStorage.getItem(key) ?? '';
    chars += value.length;
    keys.push({
      key,
      chars: value.length,
      approxBytes: value.length * 2,
      head: value.slice(0, 80),
    });
  }
  return { keyCount: localStorage.length, totalChars: chars, approxBytes: chars * 2, keys };
};

async function main() {
  let chromium;
  try {
    ({ chromium } = require(PLAYWRIGHT_CORE_PATH));
  } catch (error) {
    fail(`无法加载 playwright-core（${PLAYWRIGHT_CORE_PATH}）：${error.message}`);
    return;
  }
  mkdirSync(OUT, { recursive: true });

  const browser = await chromium.launch({
    executablePath: CHROMIUM_PATH,
    headless: true,
    args: ['--autoplay-policy=no-user-gesture-required', '--no-sandbox', '--disable-dev-shm-usage'],
  });
  const context = await browser.newContext({
    userAgent: IOS_SAFARI_UA,
    viewport: { width: 1280, height: 720 },
    deviceScaleFactor: 1,
  });
  const page = await context.newPage();

  const pageErrors = [];
  const badResponses = [];
  const requestFailures = [];
  const mediaSeen = new Map();

  page.on('pageerror', (error) => pageErrors.push(error.message));
  page.on('requestfailed', (request) =>
    requestFailures.push(`${request.url()} :: ${request.failure()?.errorText ?? '未知'}`));
  page.on('response', (response) => {
    const url = response.url();
    const status = response.status();
    // favicon 是浏览器专属请求（WKWebView 不会发），不计入。
    if (status >= 400 && !url.endsWith('/favicon.ico')) badResponses.push(`${status} ${url}`);
    if (/\.(m4a|ogg|webm|mp4)(\?|$)/i.test(url)) {
      const key = `${url.split('/').pop()} => ${status}`;
      mediaSeen.set(key, (mediaSeen.get(key) ?? 0) + 1);
    }
  });
  page.on('console', (message) => {
    if (message.type() === 'error') console.log(`   [console] ${message.text()}`);
  });

  const base = `http://127.0.0.1:${PORT}`;
  section('启动');
  await page.goto(`${base}/index.html`, { waitUntil: 'load', timeout: 60000 });
  await page.waitForFunction(() => !!window.TYRANO?.kag, undefined, { timeout: 90000 });
  await page.waitForTimeout(10000);
  await page.screenshot({ path: join(OUT, '01-title.png') });
  console.log('已到标题画面');

  const readState = () =>
    page.evaluate(() => ({
      scenario: window.TYRANO?.kag?.stat?.current_scenario ?? null,
      language: window.TYRANO?.kag?.variable?.sf?.Language ?? null,
      strongStop: window.TYRANO?.kag?.stat?.is_strong_stop ?? null,
      isWait: window.TYRANO?.kag?.stat?.is_wait ?? null,
    }));
  let state = await readState();

  // title.ks 里 `[if exp="sf.Language == undefined"]` 会在**全新档**（无系统存档）
  // 时先弹语言选择画面。四个 glink 的命中区是 x∈[450,750]，
  // y 分别为 300/370/440/510 —— 坐标取自源码而非肉眼估算。
  const LANG_SIMPLIFIED = { x: 600, y: 465 };

  // 注意：不能用 sf.Language == null 判断语言画面是否显示。
  // title.ks 第 14 行 `[eval exp="sf.Language = 0"]` 会**先把它默认成 0**
  // 再弹画面，所以读到的永远是 0（实测就这么漏判了一次）。
  // 改按画面上的文案识别，这才是真正会显示出来的东西。
  const bodyText = () => page.evaluate(() => document.body.innerText ?? '');
  const showsLanguageScreen = async () => (await bodyText()).includes('Language Settings');

  section('点击「重新開始」进入游戏');
  let started = false;
  for (let attempt = 1; attempt <= 5 && !started; attempt += 1) {
    await page.mouse.click(NEW_GAME.x, NEW_GAME.y);
    await page.waitForTimeout(4000);
    await page.screenshot({ path: join(OUT, `02-attempt-${attempt}.png`) });

    if (await showsLanguageScreen()) {
      console.log(`  [${attempt}] 检测到语言选择画面，点「简体中文」`);
      await page.mouse.click(LANG_SIMPLIFIED.x, LANG_SIMPLIFIED.y);
      await page.waitForTimeout(5000);
      // 选完语言通常会回到标题，下一轮再点「重新開始」；
      // 但也可能直接进游戏，所以这里也判定一次。
      const afterLang = await readState();
      console.log(`  [${attempt}] 选完语言 scenario=${afterLang.scenario}`);
      if (!(afterLang.scenario ?? '').includes('title')) {
        state = afterLang;
        started = true;
      }
      continue;
    }

    const now = await readState();
    console.log(`  [${attempt}] scenario=${now.scenario} strongStop=${now.strongStop} isWait=${now.isWait}`);
    if (!(now.scenario ?? '').includes('title')) {
      state = now;
      started = true;
    }
  }
  if (!started) {
    const snippet = (await bodyText()).slice(0, 200).replace(/\s+/g, ' ');
    fail(`尝试 5 轮后仍未进入游戏，画面文本：${snippet}`);
  } else {
    console.log(`  已进入游戏，当前剧本 ${state.scenario}`);
  }

  section(`推进剧情（${ADVANCE_CLICKS} 次点击）`);
  const scenarioHistory = new Set([state.scenario]);
  for (let i = 1; i <= ADVANCE_CLICKS; i += 1) {
    await page.mouse.click(640, 500);
    await page.waitForTimeout(900);
    if (i % 4 === 0) {
      state = await readState();
      if (state.scenario) scenarioHistory.add(state.scenario);
      console.log(
        `  第 ${i} 次后 scenario=${state.scenario} ` +
        `strongStop=${state.strongStop} isWait=${state.isWait}`,
      );
    }
  }
  await page.screenshot({ path: join(OUT, '04-gameplay.png') });
  console.log(`  经过过的剧本: ${[...scenarioHistory].join(', ')}`);
  if ([...scenarioHistory].every((item) => (item ?? '').includes('title'))) {
    fail('推进了多次点击但剧本始终停留在 title.ks——游戏未真正开始');
  }

  section('执行真实槽位存档（引擎的 doSave，含缩略图）');
  // doSave(num, cb)：num 是槽位下标，内部会把快照（含 base64 缩略图）
  // 写进 projectID+"_tyrano_data" 这**一个** localStorage key。
  const saveResult = await page.evaluate(
    () =>
      new Promise((resolve) => {
        const timer = setTimeout(() => resolve('超时'), 30000);
        try {
          window.TYRANO.kag.menu.doSave(0, () => {
            clearTimeout(timer);
            resolve('ok');
          });
        } catch (error) {
          clearTimeout(timer);
          resolve(`异常: ${error.message}`);
        }
      }),
  );
  console.log(`doSave(0) 结果: ${saveResult}`);
  if (saveResult !== 'ok') fail(`槽位存档未成功（${saveResult}）`);
  await page.waitForTimeout(2500);

  section('localStorage 占用实测');
  const afterSave = await page.evaluate(MEASURE_JS);
  console.log(`  key 数量      : ${afterSave.keyCount}`);
  console.log(`  总字符数      : ${afterSave.totalChars}`);
  console.log(`  估算字节(≈2x) : ${afterSave.approxBytes}  (${(afterSave.approxBytes / 1024 / 1024).toFixed(2)} MiB)`);
  for (const item of afterSave.keys) {
    console.log(`    ${String(item.chars).padStart(9)} 字符  ${item.key}`);
  }

  section('存档内容结构校验（确认缩略图等真的写进去了）');
  const slotCheck = await page.evaluate(() => {
    const key = 'bambiproject_tyrano_data';
    const raw = localStorage.getItem(key);
    if (!raw) return { found: false, key };
    try {
      const obj = JSON.parse(unescape(raw));
      const slot = obj?.data?.[0];
      return {
        found: true,
        key,
        rawChars: raw.length,
        version: obj?.version ?? null,
        slotKeys: Object.keys(slot ?? {}),
        // 引擎把缩略图放在 img_data 字段（不是 thumb），字段名需按实际结构取。
        thumbnailChars: typeof slot?.img_data === 'string' ? slot.img_data.length : 0,
        imgDataChars: typeof slot?.img_data === 'string' ? slot.img_data.length : 0,
        saveDate: slot?.save_date ?? null,
      };
    } catch (error) {
      return { found: true, key, parseError: String(error) };
    }
  });
  console.log('  ' + JSON.stringify(slotCheck, null, 2).replace(/\n/g, '\n  '));
  if (!slotCheck.found) fail('localStorage 里没有槽位数据 key，存档实际未写入');
  if (slotCheck.parseError) fail(`槽位数据无法解析：${slotCheck.parseError}`);
  if (!slotCheck.thumbnailChars) console.log('  [提示] 未发现缩略图字段（可能配置为不存缩略图）');

  section('刷新页面验证持久化（对应真机「固定端口保证 origin 稳定」）');
  await page.reload({ waitUntil: 'load', timeout: 60000 });
  await page.waitForFunction(() => !!window.TYRANO?.kag, undefined, { timeout: 90000 });
  await page.waitForTimeout(6000);
  const afterReload = await page.evaluate(MEASURE_JS);
  console.log(`  刷新后 key 数量 : ${afterReload.keyCount}`);
  console.log(`  刷新后总字符数  : ${afterReload.totalChars}`);
  const survived = afterReload.totalChars > 0 && afterReload.keyCount > 0;
  if (!survived) fail('刷新后 localStorage 为空——存档无法跨启动保留');
  else console.log('  存档数据在刷新后依然存在 ✅');
  await page.screenshot({ path: join(OUT, '05-after-reload.png') });

  section('容量外推（按实测单档体积线性外推）');
  // 关键：全部槽位共用一个 key，所以体积是按「每档」线性增长的。
  const dataKeyChars =
    afterReload.keys.find((item) => item.key.includes('_tyrano_data'))?.chars ?? 0;
  const fixedChars = afterReload.totalChars - dataKeyChars; // 系统存档等固定开销
  for (const slots of [1, 5, 10, 20]) {
    const chars = fixedChars + dataKeyChars * slots;
    const bytes = chars * 2;
    const pct = (chars / 5242880) * 100; // WebKit 常见配额 ≈5MiB（按 UTF-16 单元）
    console.log(
      `  ${String(slots).padStart(2)} 档: ${String(chars).padStart(9)} 字符 ` +
      `/ 约 ${(bytes / 1024 / 1024).toFixed(2)} MiB  (占 5MiB 配额的 ${pct.toFixed(1)}%)`,
    );
  }
  console.log(`  单档数据 key 体积: ${dataKeyChars} 字符`);

  section('媒体请求汇总');
  const m4a = [...mediaSeen.entries()].filter(([k]) => k.includes('.m4a'));
  const ogg = [...mediaSeen.entries()].filter(([k]) => k.includes('.ogg'));
  const webm = [...mediaSeen.entries()].filter(([k]) => k.includes('.webm'));
  console.log(`  .m4a 条目 ${m4a.length} / .ogg 条目 ${ogg.length} / .webm 条目 ${webm.length}`);
  for (const [key, count] of [...m4a, ...webm].slice(0, 15)) console.log(`     ${count}x  ${key}`);
  if (ogg.length > 0) fail(`出现了 ${ogg.length} 条 .ogg 请求——引擎未按 Safari 分支改写为 .m4a`);
  if (m4a.length === 0) fail('整个流程没有观察到任何 .m4a 请求');

  section('问题汇总');
  console.log(`  JS 异常    : ${pageErrors.length}`);
  pageErrors.slice(0, 10).forEach((item) => console.log(`     ${item}`));
  console.log(`  HTTP >= 400: ${badResponses.length}`);
  badResponses.slice(0, 20).forEach((item) => console.log(`     ${item}`));
  console.log(`  请求失败   : ${requestFailures.length}`);
  requestFailures.slice(0, 10).forEach((item) => console.log(`     ${item}`));

  if (pageErrors.length) fail(`出现 ${pageErrors.length} 条 JS 未捕获异常`);
  if (badResponses.length) fail(`出现 ${badResponses.length} 条 HTTP >= 400`);
  if (requestFailures.length) fail(`出现 ${requestFailures.length} 条请求失败`);

  writeFileSync(
    join(OUT, 'gameplay-summary.json'),
    JSON.stringify({ afterSave, afterReload, mediaSeen: [...mediaSeen] }, null, 2),
  );
  console.log(`\n明细已写入 ${join(OUT, 'gameplay-summary.json')}`);
  await browser.close();
  console.log('\n>>> 深度验证: ' + (exitCode ? '存在问题 ❌' : '通过 ✅'));
}

main()
  .catch((error) => fail(`脚本自身异常：${error.stack ?? error}`))
  .finally(() => {
    process.exitCode = exitCode;
  });
