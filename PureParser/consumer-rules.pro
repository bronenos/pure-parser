# Keep the public C API when consumers enable R8/ProGuard.
-keepclasseswithmembernames class * {
    native <methods>;
}
