// Tempus tracker — runs inside KWin (Plasma 6) and reports the active
// window's app id and caption to the Tempus app over DBus.

var SERVICE = "io.github.marvi.tempus";
var PATH = "/Tracker";
var IFACE = "io.github.marvi.tempus.Tracker";

var current = null;

function report() {
    var appId = current ? String(current.resourceClass) : "";
    var caption = current ? String(current.caption) : "";
    callDBus(SERVICE, PATH, IFACE, "NotifyActiveWindow", appId, caption);
}

function onCaptionChanged() {
    report();
}

function onActivated(window) {
    if (current) {
        try {
            current.captionChanged.disconnect(onCaptionChanged);
        } catch (e) {
            // window may already be destroyed
        }
    }
    current = window;
    if (current) {
        current.captionChanged.connect(onCaptionChanged);
    }
    report();
}

workspace.windowActivated.connect(onActivated);
onActivated(workspace.activeWindow);
