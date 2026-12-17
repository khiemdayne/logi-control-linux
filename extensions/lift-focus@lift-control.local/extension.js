import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Shell from 'gi://Shell';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

const XML = `<node><interface name="org.liftcontrol.Focus">
<method name="GetActiveApp"><arg direction="out" type="s" name="appId"/></method>
<signal name="ActiveAppChanged"><arg type="s" name="appId"/></signal>
</interface></node>`;

export default class LiftFocus extends Extension {
    enable() {
        this._appId = '';
        this._tracker = Shell.WindowTracker.get_default();
        this._object = Gio.DBusExportedObject.wrapJSObject(XML, this);
        this._object.export(Gio.DBus.session, '/org/liftcontrol/Focus');
        this._owner = Gio.bus_own_name(Gio.BusType.SESSION, 'org.liftcontrol.Focus',
            Gio.BusNameOwnerFlags.NONE, null, () => this._update(), null);
        this._focus = global.display.connect('notify::focus-window', () => this._update());
        this._tracked = this._tracker.connect('tracked-windows-changed', () => this._update());
        this._update();
    }
    GetActiveApp() { return this._appId; }
    _update() {
        const window = global.display.focus_window;
        const candidate = window ? (this._tracker.get_window_app(window)?.get_id() ?? '') : '';
        const id = candidate.length <= 200 && candidate.trim() === candidate && /^[A-Za-z0-9_@+.-]+\.desktop$/.test(candidate) ? candidate : '';
        if (id !== this._appId) {
            this._appId = id;
            this._object?.emit_signal('ActiveAppChanged', new GLib.Variant('(s)', [id]));
        }
    }
    disable() {
        if (this._focus) global.display.disconnect(this._focus);
        if (this._tracked) this._tracker.disconnect(this._tracked);
        if (this._owner) Gio.bus_unown_name(this._owner);
        this._object?.unexport();
        this._object = this._tracker = null;
        this._focus = this._tracked = this._owner = 0;
        this._appId = '';
    }
}
