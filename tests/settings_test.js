// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

// Run with the companion script between the mock setup and test function call.
var handlers = {}, sent = [], timers = {}, activeTimers = {}, nextTimer = 1, html;
var localStorage = { getItem: function () { return null; }, setItem: function () {} };
var Pebble = {
  addEventListener: function (name, fn) { handlers[name] = fn; },
  openURL: function (url) { html = decodeURIComponent(url); },
  sendAppMessage: function (msg, ok, fail) { sent.push({msg: msg, fail: fail}); }
};
function setTimeout(fn, ms) {
  var id = nextTimer++;
  activeTimers[id] = { ms: ms, fn: fn };
  timers[ms] = fn;
  return id;
}
function clearTimeout(id) {
  if (activeTimers[id]) {
    var ms = activeTimers[id].ms;
    if (timers[ms] === activeTimers[id].fn) delete timers[ms];
    delete activeTimers[id];
  }
}
function check(value) { if (!value) throw new Error('Settings test failed'); }
function testSettings() {
  handlers.showConfiguration();
  timers[1500]();
  check(html.indexOf('cached values') >= 0);
  handlers.appmessage({payload: {Font: 2, ReturnMinutes: 0, WorkerRunning: 1}});
  handlers.webviewclosed({response: '{"Font":1,"ReturnMinutes":2}'});
  check(JSON.stringify(sent[1].msg) === '{"Font":1}');
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, WorkerRunning: 1}});
  check(!timers[5000] && settings.ReturnMinutes === 0);
  handlers.showConfiguration();
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, WorkerRunning: 0}});
  check(html.indexOf('Auto-start is off') >= 0);
  handlers.webviewclosed({response: '{"Font":1,"ReturnMinutes":5}'});
  check(JSON.stringify(sent[3].msg) === '{"ReturnMinutes":5}');
  sent[3].fail();
  check(html.indexOf('Save unconfirmed') >= 0);
  handlers.webviewclosed({response: '{"Font":1,"ReturnMinutes":0}'});
  check(sent.length === 4);
  handlers.showConfiguration();
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, WorkerRunning: 1}});
  handlers.webviewclosed({response: '{"Font":1,"ReturnMinutes":0,"ResetHistory":1}'});
  check(JSON.stringify(sent[5].msg) === '{"ResetHistory":1}');
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0}});
  check(!!timers[5000]);
  handlers.appmessage({payload: {ResetHistory: 1, Font: 1, ReturnMinutes: 0}});
  check(!timers[5000]);
  // Exercise the generated form, including unchecked switches omitted by :checked.
  function submit(light) {
    var doc = {forms: [{}], querySelectorAll: function () {
      var selected = [{name: 'Font', value: '1'}, {name: 'ReturnMinutes', value: '0'}];
      if (light) selected.push({name: 'LightMode', value: '1'});
      return selected;
    }};
    var location = {search: ''};
    var script = html.split('<script>')[1].split('</script>')[0];
    new Function('document', 'location', script)(doc, location);
    doc.forms[0].onsubmit({preventDefault: function () {}});
    handlers.webviewclosed({response: location.href.split('#')[1]});
  }
  handlers.showConfiguration();
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, WorkerRunning: 1}});
  check(html.indexOf('name="LightMode" value="1" checked') < 0);
  submit(true);
  check(JSON.stringify(sent[7].msg) === '{"LightMode":1}');
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, LightMode: 1}});
  check(!timers[5000]);
  handlers.showConfiguration();
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, LightMode: 1}});
  check(html.indexOf('name="LightMode" value="1" checked') >= 0);
  submit(false);
  check(JSON.stringify(sent[9].msg) === '{"LightMode":0}');
  handlers.appmessage({payload: {Font: 1, ReturnMinutes: 0, LightMode: 0}});
  check(!timers[5000] && settings.LightMode === 0);
  // Reopening the page before a save is confirmed must not open a second page.
  handlers.showConfiguration();
  timers[1500]();
  handlers.webviewclosed({response: '{"Font":2,"ReturnMinutes":0}'});
  var failLate = timers[5000];
  html = null;
  handlers.showConfiguration();
  failLate();
  check(html === null);
  timers[1500]();
  check(html.indexOf('Last save unconfirmed') >= 0 && !timers[5000]);
  html = null;
  failLate();
  sent[sent.length - 2].fail();
  check(html === null);
  // The next page no longer mentions it.
  handlers.showConfiguration();
  timers[1500]();
  check(html.indexOf('Last save unconfirmed') < 0);
  // Overlapping showConfiguration calls cancel the earlier timeout cleanly.
  html = null;
  handlers.showConfiguration();
  handlers.showConfiguration();
  check(Object.keys(activeTimers).length === 1);
  timers[1500]();
  check(html.indexOf('cached values') >= 0 && Object.keys(activeTimers).length === 0);
  return 'settings ok';
}
