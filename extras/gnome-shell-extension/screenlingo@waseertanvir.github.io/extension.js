// Exposes the focused window's application ID and frame rectangle, and the
// pointer position, on the session bus as org.screenlingo.WindowTracker1 at
// /org/screenlingo/WindowTracker (bus name org.gnome.Shell). GNOME on Wayland
// gives ordinary applications no other way to learn either.

import Gio from 'gi://Gio';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

const OBJECT_PATH = '/org/screenlingo/WindowTracker';

const INTERFACE_XML = `
<node>
  <interface name="org.screenlingo.WindowTracker1">
    <method name="GetActiveWindow">
      <arg type="b" direction="out" name="found"/>
      <arg type="s" direction="out" name="appId"/>
      <arg type="i" direction="out" name="x"/>
      <arg type="i" direction="out" name="y"/>
      <arg type="i" direction="out" name="width"/>
      <arg type="i" direction="out" name="height"/>
    </method>
    <method name="GetPointer">
      <arg type="i" direction="out" name="x"/>
      <arg type="i" direction="out" name="y"/>
    </method>
    <signal name="ActiveWindowChanged"/>
  </interface>
</node>`;

export default class ScreenLingoExtension extends Extension {
    enable() {
        this._service = Gio.DBusExportedObject.wrapJSObject(INTERFACE_XML, this);
        this._service.export(Gio.DBus.session, OBJECT_PATH);
        this._focusHandler = global.display.connect('notify::focus-window', () => this._onFocusChanged());
        this._watchedWindow = null;
        this._windowHandlers = [];
        this._onFocusChanged();
    }

    disable() {
        this._unwatchWindow();
        global.display.disconnect(this._focusHandler);
        this._focusHandler = null;
        this._service.unexport();
        this._service = null;
    }

    GetActiveWindow() {
        const window = global.display.focus_window;
        if (!window)
            return [false, '', 0, 0, 0, 0];
        const frame = window.get_frame_rect();
        const appId = window.get_gtk_application_id() ?? window.get_wm_class() ?? '';
        return [true, appId, frame.x, frame.y, frame.width, frame.height];
    }

    GetPointer() {
        const [x, y] = global.get_pointer();
        return [x, y];
    }

    _onFocusChanged() {
        this._unwatchWindow();
        const window = global.display.focus_window;
        if (window) {
            this._watchedWindow = window;
            this._windowHandlers = [
                window.connect('position-changed', () => this._emitChanged()),
                window.connect('size-changed', () => this._emitChanged()),
            ];
        }
        this._emitChanged();
    }

    _unwatchWindow() {
        for (const handler of this._windowHandlers)
            this._watchedWindow?.disconnect(handler);
        this._windowHandlers = [];
        this._watchedWindow = null;
    }

    _emitChanged() {
        this._service?.emit_signal('ActiveWindowChanged', null);
    }
}
