#!/usr/bin/env -S GI_TYPELIB_PATH=${PWD}/build/sit:${GI_TYPELIB_PATH} LD_PRELOAD=${LD_PRELOAD}:${PWD}/build/sit/libsit-4.so gjs

imports.gi.versions['Sit'] = '4.0';

const GObject = imports.gi.GObject;
const Sit = imports.gi.Sit;

const DemoWidget = GObject.registerClass({
  GTypeName: 'DemoWidget',
  }, class DemoWidget extends Sit.Widget {

  _init(params = {}) {
       super._init(params);

       let layout_manager = new Sit.GridLayout ();
       this.set_layout_manager (layout_manager);
       this.label1 = new Sit.Label({ label: "Red",
                                     hexpand: true,
                                     vexpand: true });
       this.label1.set_parent (this);
       let child1 = layout_manager.get_layout_child (this.label1);
       child1.set_row (0);
       child1.set_column (0);

       this.label2 = new Sit.Label({ label: "Green",
                                     hexpand: true,
                                     vexpand: true });
       this.label2.set_parent (this);
       let child2 = layout_manager.get_layout_child (this.label2);
       child2.set_row (0);
       child2.set_column (1);
    }
});

// Create a new application
let app = new Sit.Application({ application_id: 'org.sinty.sit.exampleapp' });

// When the application is launched…
app.connect('activate', () => {
    // … create a new window …
    let win = new Sit.ApplicationWindow({ application: app });
    // … with a button in it …
    let widget = new DemoWidget();
    win.set_child(widget);
    win.present();
});

// Run the application
app.run([]);

