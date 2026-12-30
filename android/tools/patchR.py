p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""#include <fcntl.h>""",
"""#include <fcntl.h>
#include <errno.h>""")
# warn/error states scroll the bar into view (it can be below the fold when zoomed)
rep("""static void set_state(const char *text, Color col) {
    str_copy(g_state_text, sizeof(g_state_text), text);
    g_state_col = col;
}""",
"""static void set_state(const char *text, Color col) {
    str_copy(g_state_text, sizeof(g_state_text), text);
    g_state_col = col;
    if ((col.r == C_WARN.r && col.g == C_WARN.g && col.b == C_WARN.b) ||
        (col.r == C_ERROR.r && col.g == C_ERROR.g && col.b == C_ERROR.b))
        g_scroll = g_maxscroll;
}""")
# log picker callbacks so failures are visible in logcat
rep("""    g_folder_result_ready = 1;
    g_dirty_force = 1;""",
"""    LOGI("folder picker result (uri %s)", uri ? "set" : "null");
    g_folder_result_ready = 1;
    g_dirty_force = 1;""")
# scoped storage: a picked shared-storage folder still needs All-files access for raw paths
rep("""static void browser_apply_path(const char *cur, int target) {
    char root[640];""",
"""static void browser_apply_path(const char *cur, int target) {
    if (access(cur, F_OK) != 0 && (errno == EACCES || errno == EPERM)) {
        const char *msg = "Android blocked that folder. Allow All files access, then pick it again.";
        if (target >= BR_WIZ_GAME && g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(msg, C_WARN);
        }
        log_line("Folder picker: access denied for %s, opening All files access settings", cur);
        LOGI("folder picker: access denied for %s, opening All files access settings", cur);
        all_files_settings_launch();
        return;
    }
    char root[640];""")
# shared JNI class lookup + both launchers
start = s.index("static int folder_picker_launch(void) {")
end = s.index("static void browser_open(int target, const char *start) {")
new_block = """static jclass folder_picker_class(JNIEnv *env, jobject activity) {
    jclass cls = (*env)->FindClass(env, "com/lbppc/FolderPickerActivity");
    if (!cls && (*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    if (!cls) {
        /* fall back to the activity's classloader */
        jclass act_cls = (*env)->GetObjectClass(env, activity);
        if (act_cls) {
            jmethodID get_loader = (*env)->GetMethodID(env, act_cls, "getClassLoader",
                                                       "()Ljava/lang/ClassLoader;");
            if (get_loader) {
                jobject loader = (*env)->CallObjectMethod(env, activity, get_loader);
                if (loader) {
                    jmethodID load = (*env)->GetMethodID(
                        env, (*env)->GetObjectClass(env, loader), "loadClass",
                        "(Ljava/lang/String;)Ljava/lang/Class;");
                    if (load) {
                        jstring name = (*env)->NewStringUTF(env, "com.lbppc.FolderPickerActivity");
                        cls = (jclass)(*env)->CallObjectMethod(env, loader, load, name);
                    }
                }
            }
        }
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    }
    return cls;
}
static int folder_picker_launch(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!env || !activity) return 0;
    jclass cls = folder_picker_class(env, activity);
    if (!cls) return 0;
    jmethodID open = (*env)->GetStaticMethodID(env, cls, "open", "(Landroid/app/Activity;)V");
    if (!open) {
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        return 0;
    }
    (*env)->CallStaticVoidMethod(env, cls, open, activity);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        return 0;
    }
    return 1;
}
static void all_files_settings_launch(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!env || !activity) return;
    jclass cls = folder_picker_class(env, activity);
    if (!cls) return;
    jmethodID open = (*env)->GetStaticMethodID(env, cls, "openAllFilesSettings",
                                               "(Landroid/app/Activity;)V");
    if (!open) {
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        return;
    }
    (*env)->CallStaticVoidMethod(env, cls, open, activity);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
}
"""
s = s[:start] + new_block + s[end:]
open(p, 'w', encoding='utf-8').write(s)
print('ok')
