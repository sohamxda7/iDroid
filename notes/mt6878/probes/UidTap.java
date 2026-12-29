// SPDX-License-Identifier: GPL-3.0-or-later
// UidTap UID: touches through Android, for windows of the app with that user id only: the input dispatcher refuses the
// touch where another app's window (a notification's banner, say) is on top. Commands on stdin, one a line, in pixels:
// "tap X Y" and "swipe X1 Y1 X2 Y2 SECONDS"; each is answered with the CLOCK_MONOTONIC ms of its first touch, or
// "refused". Unlike a touch sent to iOS alone it brings Android's own answer to a finger: refresh rate, CPU boost.
// adb shell CLASSPATH=/data/local/tmp/idroid-probes/uidtap.jar app_process / UidTap UID
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.InputEvent;
import android.view.MotionEvent;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.lang.reflect.Method;

public class UidTap {
    static final int WAIT_FOR_RESULT = 1;
    static Object manager;
    static Method inject;
    static int uid;

    static boolean touch(long down, int action, float x, float y) throws Exception {
        MotionEvent e = MotionEvent.obtain(down, SystemClock.uptimeMillis(), action, x, y, action == MotionEvent.ACTION_UP ? 0f : 1f, 1f, 0, 1f, 1f, 0, 0);
        e.setSource(InputDevice.SOURCE_TOUCHSCREEN);
        try {
            return (Boolean) inject.invoke(manager, e, WAIT_FOR_RESULT, uid);
        } catch (java.lang.reflect.InvocationTargetException refused) {
            System.err.println("UidTap: " + refused.getCause());
            return false;
        } finally {
            e.recycle();
        }
    }

    public static void main(String[] args) throws Exception {
        uid = Integer.parseInt(args[0]);
        if (uid < 10000) throw new IllegalArgumentException("not an app's user id: " + uid);
        Class<?> c = Class.forName("android.hardware.input.InputManagerGlobal");
        manager = c.getMethod("getInstance").invoke(null);
        inject = c.getMethod("injectInputEvent", InputEvent.class, int.class, int.class);
        BufferedReader in = new BufferedReader(new InputStreamReader(System.in));
        for (String line; (line = in.readLine()) != null; ) {
            String[] w = line.trim().split(" +");
            boolean swipe = w[0].equals("swipe") && w.length == 6;
            if (!swipe && !(w[0].equals("tap") && w.length == 3)) throw new IllegalArgumentException(line);
            float x1 = Float.parseFloat(w[1]), y1 = Float.parseFloat(w[2]), x = x1, y = y1;
            double at = System.nanoTime() / 1e6;
            long down = SystemClock.uptimeMillis();
            boolean ok = touch(down, MotionEvent.ACTION_DOWN, x, y);
            if (ok && swipe) {
                float x2 = Float.parseFloat(w[3]), y2 = Float.parseFloat(w[4]);
                long ms = (long) (Float.parseFloat(w[5]) * 1000), n = Math.max(2, ms / 8);
                for (long k = 1; ok && k <= n; k++) {
                    SystemClock.sleep(Math.max(0, down + ms * k / n - SystemClock.uptimeMillis()));
                    ok = touch(down, MotionEvent.ACTION_MOVE, x = x1 + (x2 - x1) * k / n, y = y1 + (y2 - y1) * k / n);
                }
            } else if (ok) {
                SystemClock.sleep(80);
            }
            if (ok) ok = touch(down, MotionEvent.ACTION_UP, x, y);
            System.out.println(ok ? String.format(java.util.Locale.ROOT, "%.3f", at) : "refused");
        }
    }
}
