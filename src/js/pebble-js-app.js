// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

// Runs in the Pebble phone app. Shows the settings page, which is built here and
// loads nothing from the internet, and passes the choices to the watch.
//
// This is one plain file because the SDK bundles several with webpack, whose
// packages it doesn't pin.

// The watch holds the real settings. This is its last known state.
var fields = ['Font', 'ReturnMinutes', 'LightMode'];
var settings = { Font: 0, ReturnMinutes: 2, LightMode: 0 };
var openWhenAnswered = null;
var displayed = null;
var pending = null;
var configTimer;
var verificationTimer;

try {
  settings = JSON.parse(localStorage.getItem('settings')) || settings;
} catch (e) {
  // Keep the defaults.
}

// Existing installations may have cached only the font and return time.
if (settings.LightMode !== 1) settings.LightMode = 0;

function remember(changes) {
  fields.forEach(function (key) {
    if (typeof changes[key] === 'number') {
      settings[key] = changes[key];
    }
  });
  try {
    localStorage.setItem('settings', JSON.stringify(settings));
  } catch (e) {
    // Storage may be unavailable in restricted webviews.
  }
}

// Each font's name drawn in that font, 140 units tall, so that the page needs no
// font files. Mono and Serif come from tools/font_names.py. Block has no letters,
// so its name is drawn here with strokes like those of its digits.
var FONT_NAMES = {
  Block: {
    width: 446,
    stroke: 20,
    path: 'M10 -10V-130H60L74 -116V-84L60 -70H10M60 -70L74 -56V-24L60 -10H10' +
      'M110 -10V-130M146 -10V-80H210V-10ZM310 -80H246V-10H310M346 -10V-130' +
      'M410 -80L350 -44L410 -10'
  },
  Mono: {
    width: 449,
    path: 'M7 0L7 -140L29 -140L57 -76L84 -140L106 -140L106 0L84 0L84 -98L62 -46L50 -46L29 ' +
      '-97L29 0L7 0M168 2Q154 2 143 -4Q131 -11 125 -24Q118 -36 118 -52Q118 -68 125 -80Q131 ' +
      '-92 143 -100Q154 -107 168 -107Q182 -107 193 -100Q205 -92 211 -80Q218 -68 218 ' +
      '-52Q218 -36 211 -24Q205 -11 193 -4Q182 2 168 2M168 -18Q175 -18 181 -22Q186 -27 189 ' +
      '-34Q193 -42 193 -52Q193 -63 189 -70Q186 -78 181 -82Q175 -86 168 -86Q161 -86 156 ' +
      '-82Q150 -78 147 -70Q144 -63 144 -52Q144 -42 147 -34Q150 -27 155 -22Q161 -18 168 ' +
      '-18M237 0L237 -104L262 -104L262 -90Q266 -95 270 -99Q275 -103 280 -105Q286 -107 292 ' +
      '-107Q301 -107 309 -102Q317 -98 321 -88Q326 -79 326 -63L326 0L301 0L301 -63Q301 -71 ' +
      '299 -77Q297 -82 293 -85Q290 -87 285 -87Q281 -87 277 -85Q273 -84 269 -81Q266 -77 264 ' +
      '-72Q262 -68 262 -62L262 0L237 0M392 2Q378 2 367 -4Q356 -11 349 -24Q343 -36 343 ' +
      '-52Q343 -68 349 -80Q356 -92 367 -100Q378 -107 392 -107Q407 -107 418 -100Q429 -92 ' +
      '436 -80Q442 -68 442 -52Q442 -36 436 -24Q429 -11 418 -4Q407 2 392 2M392 -18Q400 -18 ' +
      '405 -22Q411 -27 414 -34Q417 -42 417 -52Q417 -63 414 -70Q411 -78 405 -82Q400 -86 392 ' +
      '-86Q386 -86 380 -82Q375 -78 371 -70Q368 -63 368 -52Q368 -42 371 -34Q374 -27 380 ' +
      '-22Q385 -18 392 -18'
  },
  Serif: {
    width: 477,
    path: 'M53 2Q39 2 30 0Q22 -3 16 -7Q11 -11 9 -16Q7 -21 7 -25Q7 -32 10 -36Q13 -40 17 -42Q22 ' +
      '-44 28 -44Q28 -33 32 -25Q35 -17 42 -14Q48 -10 56 -10Q67 -10 74 -16Q80 -22 80 -31Q80 ' +
      '-38 76 -42Q73 -47 65 -51Q58 -55 47 -60Q34 -65 25 -72Q17 -78 14 -86Q10 -94 10 ' +
      '-104Q10 -116 16 -124Q23 -133 34 -137Q45 -142 59 -142Q73 -142 82 -138Q91 -135 96 ' +
      '-130Q101 -124 101 -118Q101 -112 95 -107Q90 -103 77 -103Q77 -109 75 -115Q73 -122 68 ' +
      '-126Q63 -130 56 -130Q47 -130 41 -125Q36 -121 36 -112Q36 -106 38 -102Q41 -97 48 ' +
      '-93Q55 -88 68 -83Q82 -77 90 -71Q98 -65 102 -57Q106 -50 106 -40Q106 -27 99 -18Q93 -8 ' +
      '81 -3Q69 2 53 2M174 2Q148 2 135 -12Q123 -26 123 -52Q123 -80 135 -94Q148 -108 171 ' +
      '-108Q193 -108 205 -96Q217 -84 217 -60L217 -50L153 -50Q153 -31 160 -22Q167 -13 180 ' +
      '-13Q190 -13 197 -17Q203 -22 207 -29Q209 -28 211 -26Q213 -24 213 -20Q213 -15 209 ' +
      '-10Q205 -5 196 -1Q188 2 174 2M187 -63Q187 -78 184 -86Q180 -95 172 -95Q164 -95 159 ' +
      '-87Q154 -78 153 -63L187 -63M230 0L230 -10L230 -10Q235 -10 238 -11Q241 -12 243 ' +
      '-15Q245 -18 245 -25L245 -81Q245 -87 243 -90Q242 -93 239 -94Q235 -95 231 -95L231 ' +
      '-95L231 -105L270 -105L274 -86L275 -86Q278 -93 281 -98Q285 -103 290 -105Q296 -107 ' +
      '304 -107Q315 -107 320 -103Q325 -98 325 -90Q325 -81 319 -77Q313 -73 301 -73Q301 -78 ' +
      '300 -82Q299 -85 297 -87Q295 -89 292 -89Q287 -89 284 -85Q281 -82 279 -77Q277 -72 276 ' +
      '-65Q275 -59 275 -54L275 -24Q275 -18 277 -15Q279 -12 282 -11Q285 -10 289 -10L295 ' +
      '-10L295 0L230 0M332 0L332 -10L334 -10Q338 -10 341 -12Q344 -13 346 -16Q348 -19 348 ' +
      '-24L348 -82Q348 -87 346 -90Q344 -93 341 -94Q338 -95 334 -95L332 -95L332 -105L378 ' +
      '-105L378 -24Q378 -19 379 -16Q381 -13 385 -12Q388 -10 392 -10L394 -10L394 0L332 ' +
      '0M362 -123Q355 -123 350 -126Q345 -130 345 -137Q345 -144 350 -148Q355 -151 362 ' +
      '-151Q369 -151 374 -148Q379 -144 379 -137Q379 -130 374 -126Q369 -123 362 -123M401 ' +
      '0L401 -10L405 -10Q408 -10 411 -11Q415 -12 417 -15Q419 -18 419 -23L419 -92L402 ' +
      '-92L402 -105L419 -105L419 -112Q419 -131 429 -141Q438 -151 459 -151Q472 -151 479 ' +
      '-149Q485 -146 488 -143Q491 -140 491 -136Q491 -133 489 -130Q487 -126 482 -125Q477 ' +
      '-123 469 -123Q469 -126 468 -130Q468 -134 466 -137Q464 -140 460 -140Q454 -140 452 ' +
      '-134Q449 -129 449 -116L449 -105L476 -105L476 -92L449 -92L449 -23Q449 -18 451 ' +
      '-15Q453 -12 457 -11Q460 -10 463 -10L472 -10L472 0L401 0'
  }
};

function fontName(name) {
  var font = FONT_NAMES[name];
  var paint = font.stroke ? 'fill="none" stroke="#fff" stroke-linecap="round" ' +
    'stroke-linejoin="round" stroke-width="' + font.stroke + '"' : 'fill="#fff"';
  return '<svg role="img" aria-label="' + name + '" height="24" width="' +
    font.width * 24 / 160 + '" viewBox="0 -150 ' + font.width + ' 160"><path ' + paint +
    ' d="' + font.path + '"/></svg>';
}

function options(name, choices) {
  return choices.map(function (choice) {
    var checked = settings[name] === choice[0] ? ' checked' : '';
    return '<label><span>' + choice[1] + '</span><input type="radio" name="' + name +
      '" value="' + choice[0] + '"' + checked + '></label>';
  }).join('');
}

function page(status) {
  return '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width, initial-scale=1">' +
    '<title>DockView</title><style>' +
    'body{margin:0;padding:24px 16px;background:#000;color:#fff;' +
    'font:17px/1.4 -apple-system,Roboto,sans-serif}' +
    'form{max-width:480px;margin:auto}' +
    'fieldset{border:0;margin:0 0 28px;padding:0}' +
    'legend{padding:0 0 8px;color:#aaa}' +
    'svg{display:block}' +
    'label{display:flex;justify-content:space-between;align-items:center;' +
    'min-height:48px;padding:0 16px;background:#1c1c1e;border-bottom:1px solid #000}' +
    'input{-webkit-appearance:none;appearance:none;width:22px;height:22px;margin:0;' +
    'border:2px solid #888;border-radius:50%}' +
    'input:checked{border:7px solid #5f5}' +
    'input[role=switch]{width:46px;height:26px;border:0;border-radius:14px;' +
    'background:radial-gradient(circle at 13px 50%,white 9px,transparent 10px),#666}' +
    'input[role=switch]:checked{background:radial-gradient(circle at 33px 50%,#111 9px,transparent 10px),#5f5}' +
    'small{display:block;color:#bbb;margin:8px 0 0}' +
    'button{width:100%;min-height:50px;border:0;border-radius:10px;background:#5f5;' +
    'color:#000;font:inherit;font-weight:600}' +
    '</style></head><body><form>' +
    '<p role="status">' + status + '</p>' +
    '<fieldset><legend>Watch display</legend>' +
    '<label>Light mode<input type="checkbox" role="switch" name="LightMode" value="1"' +
    (settings.LightMode === 1 ? ' checked' : '') + '></label>' +
    '<small>Black digits on white. Backlight settings stay the same.</small></fieldset>' +
    '<fieldset><legend>Clock font</legend>' +
    options('Font', [[0, fontName('Block')], [1, fontName('Mono')],
      [2, fontName('Serif')]]) + '</fieldset>' +
    '<fieldset><legend>While charging, reopen the clock after</legend>' +
    options('ReturnMinutes', [[1, '1 minute'], [2, '2 minutes'], [5, '5 minutes'],
      [10, '10 minutes'], [30, '30 minutes'], [0, 'Never']]) + '</fieldset>' +
    '<label>Clear learned charging times<input type="checkbox" name="ResetHistory" value="1"></label>' +
    '<button>Save</button></form><script>' +
    'document.forms[0].onsubmit=function(e){e.preventDefault();var r={LightMode:0};' +
    '[].forEach.call(document.querySelectorAll("input:checked"),function(i){' +
    'r[i.name]=Number(i.value)});' +
    'if(r.ResetHistory&&!confirm("Clear all learned charging times?"))return;' +
    // The emulator passes return_to; phones use the pebblejs address.
    'var m=/[?&]return_to=([^&]*)/.exec(location.search);' +
    'location.href=(m?decodeURIComponent(m[1]):"pebblejs://close#")+' +
    'encodeURIComponent(JSON.stringify(r))};' +
    '</script></body></html>';
}

function askWatch() {
  Pebble.sendAppMessage({ RequestSettings: 1 });
}

Pebble.addEventListener('ready', askWatch);

function showPage(status) {
  if (pending) {
    // The page was reopened before the last save was confirmed. Say so here,
    // because opening a second page later would discard what is being edited.
    clearTimeout(verificationTimer);
    pending = null;
    status = 'Last save unconfirmed. Check your choices. ' + status;
  }
  // Compare against the actual form, even if a newer reply arrives later.
  displayed = { Font: settings.Font, ReturnMinutes: settings.ReturnMinutes, LightMode: settings.LightMode };
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(page(status)));
}

function failedSave(changes) {
  // If the page is about to open again, it reports this instead.
  if (pending !== changes || openWhenAnswered) return;
  clearTimeout(verificationTimer);
  pending = null;
  showPage('Save unconfirmed. Open DockView on the watch and check your choices.');
}

Pebble.addEventListener('appmessage', function (event) {
  var reply = event.payload;
  remember(reply);
  if (pending && Object.keys(pending).every(function (key) {
    return reply[key] === pending[key];
  })) {
    clearTimeout(verificationTimer);
    pending = null;
  }
  if (openWhenAnswered) {
    openWhenAnswered(reply.WorkerRunning ? 'Auto-start is on.' :
      'Auto-start is off. Open DockView and allow the background worker.');
  }
});

Pebble.addEventListener('showConfiguration', function () {
  clearTimeout(configTimer);
  openWhenAnswered = function (status) {
    clearTimeout(configTimer);
    openWhenAnswered = null;
    showPage(status);
  };
  configTimer = setTimeout(function () {
    openWhenAnswered('Watch unavailable. Showing cached values. Only changes will be sent.');
  }, 1500);
  askWatch();
});

Pebble.addEventListener('webviewclosed', function (event) {
  if (!event || !event.response || !displayed) return;
  var form;
  try {
    form = JSON.parse(decodeURIComponent(event.response));
  } catch (e) {
    return;
  }
  if (!form || typeof form !== 'object') return;
  var changes = {};
  fields.forEach(function (key) {
    if (typeof form[key] === 'number' && form[key] !== displayed[key]) {
      changes[key] = form[key];
    }
  });
  if (form.ResetHistory === 1) changes.ResetHistory = 1;
  displayed = null;
  if (!Object.keys(changes).length) return;
  pending = changes;
  // Transport delivery alone doesn't confirm persistence. Wait for readback.
  verificationTimer = setTimeout(function () { failedSave(changes); }, 5000);
  Pebble.sendAppMessage(changes, function () {}, function () { failedSave(changes); });
});
