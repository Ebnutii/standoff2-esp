#include <jni.h>

extern "C" JNIEXPORT void JNICALL
Java_com_eni_so2esp_OverlayService_updateEsp(JNIEnv*, jobject, jint sw, jint sh);

extern "C" JNIEXPORT jint JNICALL
Java_com_eni_so2esp_OverlayService_getEntryCount(JNIEnv*, jobject);

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_eni_so2esp_OverlayService_getEntry(JNIEnv* env, jobject, jint i);
