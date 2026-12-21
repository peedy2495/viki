// SPDX-License-Identifier: MIT
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Meta from 'gi://Meta';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

const xml = `<node><interface name="io.github.peedy2495.Viki.Focus">
    <method name="Current"><arg type="s" direction="out"/></method>
</interface></node>`;

export default class VikiFocus extends Extension {
    enable() {
        // Rotate on every transition, including A → B → A between two polls.
        const rotate = () => { this._generation = GLib.uuid_string_random(); };
        rotate();
        this._watchers = [
            [global.display, 'notify::focus-window'],
            [Main.overview, 'showing'],
            [Main.overview, 'hiding'],
            [Main.sessionMode, 'updated'],
        ].map(([source, signal]) => [source, source.connect(signal, rotate)]);
        this._bridge = Gio.DBusExportedObject.wrapJSObject(xml, this);
        this._bridge.export(Gio.DBus.session, '/io/github/peedy2495/Viki/Focus');
    }

    Current() {
        const window = global.display.focus_window;
        if (!window || Main.sessionMode.isLocked || Main.sessionMode.isGreeter ||
            Main.overview.visible || Main.modalCount > 0 || window.minimized ||
            ![Meta.WindowType.NORMAL, Meta.WindowType.DIALOG,
                Meta.WindowType.MODAL_DIALOG].includes(window.get_window_type()))
            return '';
        return this._generation;
    }

    disable() {
        this._bridge.unexport();
        this._bridge = null;
        for (const [source, id] of this._watchers)
            source.disconnect(id);
        this._watchers = null;
        this._generation = null;
    }
}
