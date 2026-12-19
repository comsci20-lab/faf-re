package dev.draiget.scfare;

import android.app.Activity;
import android.os.Bundle;

/**
 * Share log from the app icon's menu (res/xml/shortcuts.xml), for a game that doesn't start: the share sheet without
 * a page of its own. It runs in a task of its own, as a static shortcut clears the task it starts in, which would end a
 * running game.
 */
public class ShareLogsActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Logs.share(this, this::finish);
    }
}
