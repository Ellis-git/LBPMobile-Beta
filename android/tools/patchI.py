p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""#include <android/log.h>""",
"""#include <android/log.h>
#include <jni.h>""")
rep("""/* ---- folder choice: the system file picker (SDL_ShowOpenFileDialog) ----
   Browse... on PC is the OS folder dialog; on Android that is DocumentsUI via SDL's file
   dialog. It picks a file, so the folder is the picked file's folder (pick eboot.bin in your
   game folder); the content URI is converted back to a filesystem path for local volumes. */""",
"""/* ---- folder choice: the Android system folder picker ----
   Browse... on PC is the OS folder dialog; on Android that is DocumentsUI's tree picker,
   reached through the transparent FolderPickerActivity trampoline (no UI of ours). The
   picked tree URI is converted back to a filesystem path for local volumes. */""")

start = s.index("static void SDLCALL folder_dialog_callback")
end_marker = "/* the setup wizard card (PC SetupWizard): game, update and DLC folders, checked as chosen */"
end = s.index(end_marker)
assert start < end
new_block = r"""static char g_folder_result[768];
static volatile int g_folder_result_ready = 0;
static int g_folder_target = BR_GAME;
/* Called from FolderPickerActivity on the UI thread with the picked tree URI (or null).
   Only stores the result; the launcher loop applies it on its own thread. */
JNIEXPORT void JNICALL Java_com_lbppc_FolderPickerActivity_onFolderPicked(JNIEnv *env, jclass clazz,
                                                                          jstring uri) {
    (void)clazz;
    g_folder_result[0] = 0;
    if (uri) {
        const char *str = (*env)->GetStringUTFChars(env, uri, NULL);
        if (str) {
            str_copy(g_folder_result, sizeof(g_folder_result), str);
            (*env)->ReleaseStringUTFChars(env, uri, str);
        }
    }
    g_folder_result_ready = 1;
    g_dirty_force = 1;
}
static int folder_picker_launch(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!env || !activity) return 0;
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
static void browser_open(int target, const char *start) {
    (void)start; /* the system picker starts at its own last location */
    g_folder_target = target;
    g_folder_result[0] = 0;
    g_folder_result_ready = 0;
    if (!folder_picker_launch()) {
        const char *msg = "The system folder picker isn't available.";
        if (g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(msg, C_WARN);
        }
        log_line("Folder picker launch failed");
        return;
    }
    log_line("Folder picker opened (target %d)", target);
}

"""
s = s[:start] + new_block + s[end:]

rep("""        if (!handled && g_running && !g_play_requested) {
            if (SDL_WaitEventTimeout(&e, 16)) {
                handle_event(&e);
                handled = 1;
            }
        }
        if (!g_running || g_play_requested) break;""",
"""        if (!handled && g_running && !g_play_requested) {
            if (SDL_WaitEventTimeout(&e, 16)) {
                handle_event(&e);
                handled = 1;
            }
        }
        if (g_folder_result_ready) {
            g_folder_result_ready = 0;
            g_dirty_force = 1;
            if (g_folder_result[0]) {
                char path[768];
                if (content_uri_to_path(g_folder_result, path, sizeof(path))) {
                    char folder[640];
                    str_copy(folder, sizeof(folder), path);
                    char *slash = strrchr(folder, '/');
                    if (slash && slash != folder) *slash = 0;
                    browser_apply_path(folder, g_folder_target);
                } else {
                    const char *msg = "That location can't be used as a folder.";
                    if (g_wizard_open) {
                        str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
                        g_wiz_override_col = C_WARN;
                        g_wiz_override_on = 1;
                    } else {
                        set_state(msg, C_WARN);
                    }
                    log_line("Folder picker: unusable location %s", g_folder_result);
                }
            }
        }
        if (!g_running || g_play_requested) break;""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
