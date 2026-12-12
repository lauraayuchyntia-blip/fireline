APP_ABI := arm64-v8a armeabi-v7a
APP_PLATFORM := android-21
APP_STL := c++_shared

# Only PNG is needed. Turning the rest off keeps the build short and the APK small.
SUPPORT_JPG := false
SUPPORT_WEBP := false
SUPPORT_AVIF := false
SUPPORT_JXL := false
SUPPORT_TIF := false
