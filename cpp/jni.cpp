// JNI bridge between GameView.java and the C++ engine (game.h/game.cpp).
// Thin forwarding layer; the C++ engine owns all UI/logic.

#include <jni.h>
#include "game.h"

namespace {
growlike::Game& game() {
    static growlike::Game instance;
    return instance;
}
} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_example_growlike_GameView_nativeSetRenderSize(JNIEnv*, jobject, jint w, jint h) {
    game().setRenderSize(w, h);
}

JNIEXPORT void JNICALL
Java_com_example_growlike_GameView_nativeUpdate(JNIEnv*, jobject, jfloat dt) {
    game().update(dt);
}

JNIEXPORT void JNICALL
Java_com_example_growlike_GameView_nativeRender(JNIEnv* env, jobject, jintArray pixels, jint width, jint height) {
    if (!pixels) return;
    if (env->GetArrayLength(pixels) < width * height) return;
    jint* data = env->GetIntArrayElements(pixels, nullptr);
    if (data) {
        game().render(reinterpret_cast<uint32_t*>(data), width, height);
        env->ReleaseIntArrayElements(pixels, data, 0);
    }
}

JNIEXPORT void JNICALL
Java_com_example_growlike_GameView_nativeTap(JNIEnv*, jobject, jfloat x, jfloat y) {
    game().tap(x, y);
}

JNIEXPORT void JNICALL
Java_com_example_growlike_GameView_nativeOnPause(JNIEnv*, jobject) {
    // pause network, etc.
}

JNIEXPORT void JNICALL
Java_com_example_growlike_GameView_nativeOnResume(JNIEnv*, jobject) {
    // resume network, etc.
}

// Optional: expose state for debugging
JNIEXPORT int JNICALL
Java_com_example_growlike_GameView_nativeGetState(JNIEnv*, jobject) {
    return static_cast<int>(game().screen());
}

} // extern "C"
