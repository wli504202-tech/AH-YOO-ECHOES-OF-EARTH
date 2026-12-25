// ============================================================
// AH YOO~ : ECHOES OF EARTH — ahyoo-cloud Worker 更新版
// 使用方式：把整份貼到 Cloudflare Worker「ahyoo-cloud」取代舊程式碼後部署。
// 新增：/game/data 遊戲專用存檔端點（key: game:user:{sub}），
//       伺服器端防改數據：貨幣上限、單次增減幅度、符文等級<=7、
//       owned 白名單。網站 /data 與 outh 轉接行為完全不變。
// 未貼上此更新前，遊戲會自動退回把資料合併進 /data 的 echoesGame 欄位
// （保留網站播放清單等資料），但防改數據只有本地檢查+雲端覆蓋，
// 沒有伺服器端驗證。
// ============================================================
// 阿柚 AHYOO GAMER — 雲端同步 + 啟動器登入轉接 Worker
// 用途：Google 登入使用者的播放清單 / 設定 / 紀錄跨裝置同步
//       outh-account 一次性登入碼產生與交換（Ah yoo~ Game 啟動器）
// 需要 KV binding，變數名稱：CLOUD
// 注意：這是獨立的 Worker，不要跟回報 Worker（ahyoo-report）混用

const ALLOWED_ORIGIN = "https://ahyoo-gamer-v3.pages.dev";
const MAX_BYTES = 900000; // KV 單值上限保護（約 900KB）

function corsHeaders() {
  return {
    "Access-Control-Allow-Origin": ALLOWED_ORIGIN,
    "Access-Control-Allow-Methods": "GET, PUT, OPTIONS",
    "Access-Control-Allow-Headers": "Content-Type, Authorization",
    "Content-Type": "application/json; charset=utf-8",
  };
}

function json(obj, status = 200) {
  return new Response(JSON.stringify(obj), { status, headers: corsHeaders() });
}

// 用 Google access token 向 Google 驗證身分，拿到使用者唯一 ID（sub）
async function verifyGoogleUser(request) {
  const auth = request.headers.get("Authorization") || "";
  const token = auth.replace(/^Bearer\s+/i, "").trim();
  if (!token) return null;
  const resp = await fetch("https://www.googleapis.com/oauth2/v3/userinfo", {
    headers: { Authorization: "Bearer " + token },
  });
  if (!resp.ok) return null;
  const info = await resp.json();
  if (!info.sub) return null;
  return info; // { sub, name, email, picture }
}


const OUTH_APP_CLIENT_ID = "775151356322-7sjs9eue38mqko0f6j5ocbsnqq7pccb1.apps.googleusercontent.com";

function base64url(bytes) {
  let bin = "";
  bytes.forEach((b) => { bin += String.fromCharCode(b); });
  return btoa(bin).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}

async function sha256Base64url(text) {
  const digest = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text));
  return base64url(new Uint8Array(digest));
}

function validLoopbackRedirect(uri) {
  return /^http:\/\/(127\.0\.0\.1|localhost):\d+\/oauth2callback$/.test(uri || "");
}

async function handleOuthCode(request, env) {
  let body;
  try { body = await request.json(); } catch (e) { return json({ ok: false, error: "格式錯誤" }, 400); }
  if (body.clientId !== OUTH_APP_CLIENT_ID) return json({ ok: false, error: "client_id 不正確" }, 400);
  if (!validLoopbackRedirect(body.redirectUri)) return json({ ok: false, error: "redirect_uri 不合法" }, 400);
  if (!body.codeChallenge) return json({ ok: false, error: "缺少 code_challenge" }, 400);
  if (!body.profile || !body.profile.name) return json({ ok: false, error: "缺少帳號資料" }, 400);

  let profile = {
    sub: String(body.profile.sub || ""),
    email: String(body.profile.email || ""),
    name: String(body.profile.name || ""),
    picture: String(body.profile.picture || ""),
  };
  let accessToken = "";
  // 有 Google token 時向 Google 驗證並以 Google 資料為準
  if (body.googleAccessToken) {
    const resp = await fetch("https://www.googleapis.com/oauth2/v3/userinfo", {
      headers: { Authorization: "Bearer " + body.googleAccessToken },
    });
    if (resp.ok) {
      const info = await resp.json();
      profile = { sub: info.sub || profile.sub, email: info.email || profile.email,
                  name: body.source === "website" ? profile.name : (info.name || profile.name),
                  picture: profile.picture || info.picture || "" };
      accessToken = body.googleAccessToken;
    } else if (body.source === "google") {
      return json({ ok: false, error: "Google 驗證失敗" }, 401);
    }
  } else if (body.source === "google") {
    return json({ ok: false, error: "缺少 Google 驗證" }, 401);
  }

  const code = base64url(crypto.getRandomValues(new Uint8Array(32)));
  await env.CLOUD.put("outh:" + code, JSON.stringify({
    profile, source: body.source === "google" ? "google" : "website",
    clientId: body.clientId, redirectUri: body.redirectUri,
    codeChallenge: body.codeChallenge, accessToken,
    createdAt: Date.now(),
  }), { expirationTtl: 300 }); // 5 分鐘過期
  return json({ ok: true, code });
}

async function handleOuthExchange(request, env) {
  let body;
  try { body = await request.json(); } catch (e) {
    return json({ error: "invalid_request", error_description: "格式錯誤" }, 400);
  }
  if (body.clientId !== OUTH_APP_CLIENT_ID) {
    return json({ error: "invalid_client", error_description: "clientId 不正確" }, 400);
  }
  const key = "outh:" + (body.code || "");
  const raw = body.code ? await env.CLOUD.get(key) : null;
  if (!raw) {
    return json({ error: "invalid_grant", error_description: "登入碼已過期，請回到啟動器重新登入" }, 400);
  }
  const saved = JSON.parse(raw);
  if (body.redirectUri !== saved.redirectUri) {
    return json({ error: "invalid_grant", error_description: "redirectUri 不一致" }, 400);
  }
  const challenge = await sha256Base64url(body.codeVerifier || "");
  if (challenge !== saved.codeChallenge) {
    return json({ error: "invalid_grant", error_description: "PKCE 驗證失敗" }, 400);
  }
  await env.CLOUD.delete(key); // 一次性：用過立刻刪除
  return json({
    profile: saved.profile,
    source: saved.source,
    access_token: saved.accessToken || "",
    refresh_token: "",
    expires_in: 3600,
  });
}

// ---- ECHOES OF EARTH game save (/game/data) ----
const GAME_COIN_CAP = 10000000;
const GAME_DIAMOND_CAP = 100000;
const GAME_MAX_COIN_DELTA = 200000;    // per sync; legit play earns far less
const GAME_MAX_DIAMOND_DELTA = 5000;
const GAME_OWNED_WHITELIST = new Set([
  "cursor_stellar","cursor_azure","cursor_scarlet",
  "effect_violet","effect_gold","effect_teal",
  "symbol_star","symbol_moon","symbol_heart",
  "expansion_stellar","coin_pile",
  "cursor_star","note_moon","ring_gold","nameplate_astra","bg_nebula","fx_burst",
]);
const GAME_RUNES = new Set(["rune_coin","rune_diamond","rune_judge","rune_score"]);

function validateGameData(next, prev) {
  if (!next || typeof next !== "object") return "missing data";
  const coins = next.coins, diamonds = next.diamonds;
  if (!Number.isFinite(coins) || coins < 0 || coins > GAME_COIN_CAP)
    return "coins out of range";
  if (!Number.isFinite(diamonds) || diamonds < 0 || diamonds > GAME_DIAMOND_CAP)
    return "diamonds out of range";
  if (prev) {
    if (Math.abs(coins - (prev.coins || 0)) > GAME_MAX_COIN_DELTA)
      return "coins delta too large";
    if (Math.abs(diamonds - (prev.diamonds || 0)) > GAME_MAX_DIAMOND_DELTA)
      return "diamonds delta too large";
  }
  if (Array.isArray(next.owned)) {
    for (const id of next.owned)
      if (!GAME_OWNED_WHITELIST.has(id)) return "unknown owned item: " + id;
  }
  if (next.runeLevels && typeof next.runeLevels === "object") {
    for (const [id, lvl] of Object.entries(next.runeLevels)) {
      if (!GAME_RUNES.has(id)) return "unknown rune: " + id;
      if (!Number.isFinite(lvl) || lvl < 0 || lvl > 7) return "rune level out of range";
    }
  }
  if (next.inventory && typeof next.inventory === "object") {
    for (const v of Object.values(next.inventory))
      if (!Number.isFinite(v) || v < 0 || v > 999) return "inventory out of range";
  }
  return null;
}

async function handleGameData(request, env) {
  const user = await verifyGoogleUser(request);
  if (!user) return json({ ok: false, error: "Google 登入驗證失敗" }, 401);
  const key = "game:user:" + user.sub;
  if (request.method === "GET") {
    const raw = await env.CLOUD.get(key);
    if (!raw) return json({ ok: true, data: null });
    try {
      const saved = JSON.parse(raw);
      return json({ ok: true, data: saved.data, updatedAt: saved.updatedAt });
    } catch (e) { return json({ ok: true, data: null }); }
  }
  if (request.method === "PUT") {
    const text = await request.text();
    if (text.length > MAX_BYTES) return json({ ok: false, error: "資料太大" }, 413);
    let body;
    try { body = JSON.parse(text); } catch (e) {
      return json({ ok: false, error: "格式錯誤" }, 400);
    }
    const prevRaw = await env.CLOUD.get(key);
    let prev = null;
    if (prevRaw) { try { prev = JSON.parse(prevRaw).data; } catch (e) {} }
    const problem = validateGameData(body && body.data, prev);
    if (problem) return json({ ok: false, error: "rejected: " + problem }, 400);
    await env.CLOUD.put(key, JSON.stringify({
      data: body.data, updatedAt: Date.now(), email: user.email || "",
    }));
    return json({ ok: true });
  }
  return json({ ok: false, error: "method not allowed" }, 405);
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);

    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: corsHeaders() });
    }

    if (url.pathname === "/" && request.method === "GET") {
      return json({ ok: true, service: "ahyoo-cloud", message: "雲端同步後端運作中" });
    }

    if (!env.CLOUD) return json({ ok: false, error: "KV binding CLOUD 未設定" }, 500);
    if (url.pathname === "/outh/code" && request.method === "POST") return handleOuthCode(request, env);
    if (url.pathname === "/outh/exchange" && request.method === "POST") return handleOuthExchange(request, env);
    if (url.pathname === "/game/data") return handleGameData(request, env);
    if (url.pathname !== "/data") return json({ ok: false, error: "not found" }, 404);

    const user = await verifyGoogleUser(request);
    if (!user) return json({ ok: false, error: "Google 登入驗證失敗" }, 401);

    const key = "user:" + user.sub;

    if (request.method === "GET") {
      const raw = await env.CLOUD.get(key);
      if (!raw) return json({ ok: true, data: null });
      try {
        const saved = JSON.parse(raw);
        return json({ ok: true, data: saved.data, updatedAt: saved.updatedAt });
      } catch (e) {
        return json({ ok: true, data: null });
      }
    }

    if (request.method === "PUT") {
      const text = await request.text();
      if (text.length > MAX_BYTES) return json({ ok: false, error: "資料太大" }, 413);
      let body;
      try { body = JSON.parse(text); } catch (e) { return json({ ok: false, error: "格式錯誤" }, 400); }
      if (!body || typeof body.data !== "object") return json({ ok: false, error: "缺少 data" }, 400);
      await env.CLOUD.put(key, JSON.stringify({
        data: body.data,
        updatedAt: body.updatedAt || Date.now(),
        email: user.email || "",
      }));
      return json({ ok: true });
    }

    return json({ ok: false, error: "method not allowed" }, 405);
  },
};
