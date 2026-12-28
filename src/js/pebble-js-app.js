// Runs in the Pebble phone app. Shows the settings page, which is built here and
// loads nothing from the internet, and passes the choices to the watch.
//
// This is one plain file because the SDK bundles several with webpack, whose
// packages it doesn't pin.

// The watch holds the real settings. This is its last known state.
var settings = { Font: 0, ReturnMinutes: 2 };
var openWhenAnswered = null;

try {
  settings = JSON.parse(localStorage.getItem('settings')) || settings;
} catch (e) {
  // Keep the defaults.
}

function remember(changes) {
  ['Font', 'ReturnMinutes'].forEach(function (key) {
    if (typeof changes[key] === 'number') {
      settings[key] = changes[key];
    }
  });
  localStorage.setItem('settings', JSON.stringify(settings));
}

function options(name, choices) {
  return choices.map(function (choice) {
    var checked = settings[name] === choice[0] ? ' checked' : '';
    return '<label><span>' + choice[1] + '</span><input type="radio" name="' + name +
      '" value="' + choice[0] + '"' + checked + '></label>';
  }).join('');
}

function page() {
  return '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width, initial-scale=1">' +
    '<title>DockView</title><style>' +
    'body{margin:0;padding:24px 16px;background:#000;color:#fff;' +
    'font:17px/1.4 -apple-system,Roboto,sans-serif}' +
    'form{max-width:480px;margin:auto}' +
    'fieldset{border:0;margin:0 0 28px;padding:0}' +
    'legend{padding:0 0 8px;color:#aaa}' +
    'label{display:flex;justify-content:space-between;align-items:center;' +
    'min-height:48px;padding:0 16px;background:#1c1c1e;border-bottom:1px solid #000}' +
    'input{-webkit-appearance:none;appearance:none;width:22px;height:22px;margin:0;' +
    'border:2px solid #888;border-radius:50%}' +
    'input:checked{border:7px solid #5f5}' +
    'button{width:100%;min-height:50px;border:0;border-radius:10px;background:#5f5;' +
    'color:#000;font:inherit;font-weight:600}' +
    '</style></head><body><form>' +
    '<fieldset><legend>Clock font</legend>' +
    options('Font', [[0, 'Block'], [1, 'Mono'], [2, 'Serif']]) + '</fieldset>' +
    '<fieldset><legend>While charging, reopen the clock after</legend>' +
    options('ReturnMinutes', [[1, '1 minute'], [2, '2 minutes'], [5, '5 minutes'],
      [10, '10 minutes'], [30, '30 minutes'], [0, 'Never']]) + '</fieldset>' +
    '<button>Save</button></form><script>' +
    'document.forms[0].onsubmit=function(e){e.preventDefault();var r={};' +
    '[].forEach.call(document.querySelectorAll("input:checked"),function(i){' +
    'r[i.name]=Number(i.value)});' +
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

Pebble.addEventListener('appmessage', function (event) {
  remember(event.payload);
  if (openWhenAnswered) {
    openWhenAnswered();
  }
});

Pebble.addEventListener('showConfiguration', function () {
  // The settings may have changed on the watch, so ask before showing them, but
  // open anyway if it doesn't answer.
  var timer;
  openWhenAnswered = function () {
    clearTimeout(timer);
    openWhenAnswered = null;
    Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(page()));
  };
  timer = setTimeout(openWhenAnswered, 1500);
  askWatch();
});

Pebble.addEventListener('webviewclosed', function (event) {
  if (!event || !event.response) {
    return;
  }
  var changes;
  try {
    changes = JSON.parse(decodeURIComponent(event.response));
  } catch (e) {
    return;  // Closed without saving.
  }
  if (!changes || typeof changes !== 'object') {
    return;
  }
  Pebble.sendAppMessage(changes, function () {
    remember(changes);
  }, function () {
    console.log('DockView: the watch did not get the settings');
  });
});
