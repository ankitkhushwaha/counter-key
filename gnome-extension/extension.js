/* extension.js
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */


const { St, Clutter, GLib, Gio, GObject } = imports.gi;
import {Extension, gettext as _} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as PanelMenu from 'resource:///org/gnome/shell/ui/panelMenu.js';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';

import * as Main from 'resource:///org/gnome/shell/ui/main.js';

const FILEPATH = "/sys/bus/platform/devices/counter__platform/counter";
const TIMEINT = 1;

const Indicator = GObject.registerClass(
class Indicator extends PanelMenu.Button {
    _init() {
        super._init(0.0, _('My Shiny Indicator'));

        this.varLabel = new St.Label({
            text: '0',
            y_align: Clutter.ActorAlign.CENTER,
            style: 'font-size: 14px; font-weight: bold; color: white; background-color: rgba(0,0,0,0.7); padding: 4px; border-radius: 4px; min-width: 40px; text-align: center;'
        });
        this.add_child(this.varLabel);

        this._updateVar();

        this._timeout = GLib.timeout_add_seconds(GLib.PRIORITY_DEFAULT, TIMEINT, () => {
            this._updateVar();
            return GLib.SOURCE_CONTINUE;
        });
    }

    _updateVar() {
        try {
            let f = Gio.file_new_for_path(FILEPATH);
            let [, content] = f.load_contents(null);
            let value = imports.byteArray.toString(content).trim();
            if (value) {
                this.varLabel.text = value;
            }
        } catch (e) {
            log(`Error reading ${FILEPATH}: ${e}`);
        }
    }

    destroy() {
        if (this._timeout) {
            GLib.source_remove(this._timeout);
            this._timeout = null;
        }
        super.destroy();
    }
});

export default class IndicatorExampleExtension extends Extension {
    enable() {
        this._indicator = new Indicator();
        Main.panel.addToStatusArea(this.uuid, this._indicator);
    }

    disable() {
        this._indicator.destroy();
        this._indicator = null;
    }
}
