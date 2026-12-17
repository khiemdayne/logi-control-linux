const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');
let id = 'firefox.desktop', exported = false, owned = false;
let nextId = 1;
const displayListeners = new Map(), trackerListeners = new Map(), emitted = [];
const tracker = {
    get_window_app() { return {get_id: () => id}; },
    connect(_, callback) { const key = nextId++; trackerListeners.set(key, callback); return key; },
    disconnect(key) { assert(trackerListeners.delete(key)); },
};
const context = {
    Extension: class {},
    Shell: {WindowTracker: {get_default: () => tracker}},
    GLib: {Variant: class {constructor(type, value) {this.type = type; this.value = value;}}},
    Gio: {
        DBus: {session: {}}, BusType: {SESSION: 1}, BusNameOwnerFlags: {NONE: 0},
        DBusExportedObject: {wrapJSObject() {return {
            export() {exported = true;}, unexport() {exported = false;},
            emit_signal(name, variant) {emitted.push([name, variant.value[0]]);},
        };}},
        bus_own_name(_a, _b, _c, _d, acquired) {owned = true; acquired(); return 1;},
        bus_unown_name() {owned = false;},
    },
    global: {display: {
        focus_window: {},
        connect(_, callback) {const key = nextId++; displayListeners.set(key, callback); return key;},
        disconnect(key) {assert(displayListeners.delete(key));},
    }},
};
const source = fs.readFileSync(process.argv[2], 'utf8').replace(/^import .*;\n/gm, '').replace('export default class LiftFocus', 'globalThis.LiftFocus = class LiftFocus');
vm.createContext(context);vm.runInContext(source, context);
const extension = new context.LiftFocus();extension.enable();
assert(exported && owned);assert.equal(extension.GetActiveApp(), 'firefox.desktop');
id = 'org.gnome.Terminal.desktop';for(const callback of displayListeners.values())callback();
assert.equal(extension.GetActiveApp(), id);assert.equal(emitted.at(-1)[1], id);
const count = emitted.length;for(const callback of displayListeners.values())callback();assert.equal(emitted.length, count);
id = "window:20";for(const callback of displayListeners.values())callback();assert.equal(extension.GetActiveApp(), "");
extension.disable();assert(!exported && !owned);assert.equal(displayListeners.size, 0);assert.equal(trackerListeners.size, 0);
