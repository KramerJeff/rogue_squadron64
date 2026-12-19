#include <android/log.h>
#include <jni.h>
#include <stdio.h>

#include <SDL.h>
#include <SDL_system.h>

#include "jni_bridge.h"

static void call_activity(const char *name, const char *signature, const char *message) {
    JNIEnv *env = SDL_AndroidGetJNIEnv();
    jobject activity;
    jclass cls;
    jmethodID method;

    if (env == NULL) {
        __android_log_print(ANDROID_LOG_ERROR, "rs64", "no JNI environment for GameActivity.%s", name);
        return;
    }
    activity = (jobject)SDL_AndroidGetActivity();
    if (activity == NULL) {
        __android_log_print(ANDROID_LOG_ERROR, "rs64", "no activity for GameActivity.%s", name);
        return;
    }
    cls = (*env)->GetObjectClass(env, activity);
    method = (*env)->GetMethodID(env, cls, name, signature);
    if (method == NULL) {
        (*env)->ExceptionClear(env);
        __android_log_print(ANDROID_LOG_ERROR, "rs64", "the activity has no %s%s", name, signature);
    } else if (message != NULL) {
        jstring text = (*env)->NewStringUTF(env, message);
        (*env)->CallVoidMethod(env, activity, method, text);
        (*env)->DeleteLocalRef(env, text);
    } else {
        (*env)->CallVoidMethod(env, activity, method);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
    }
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, activity);
}

void rs64_android_request_relaunch(void) {
    fprintf(stderr, "rs64: the library's image lands on the arena; relaunching\n");
    call_activity("relaunch", "()V", NULL);
}

void rs64_android_fatal(const char *message) {
    fprintf(stderr, "rs64: %s\n", message);
    call_activity("fatal", "(Ljava/lang/String;)V", message);
}

void rs64_android_rom_rejected(const char *message) {
    call_activity("romRejected", "(Ljava/lang/String;)V", message);
}
