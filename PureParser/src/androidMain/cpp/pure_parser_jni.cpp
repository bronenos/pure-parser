#include <jni.h>

#include <new>
#include <string>

#include "pure_parser.h"

namespace {

pure_parser_t *parser_from_handle(jlong handle) {
    return reinterpret_cast<pure_parser_t *>(handle);
}

jstring make_output_jstring(JNIEnv *env, const pure_result_t &result) {
    if (result.output == nullptr || result.output_len == 0) {
        return env->NewStringUTF("");
    }

    const std::string output(result.output, result.output_len);
    return env->NewStringUTF(output.c_str());
}

jobject make_execute_result(JNIEnv *env, const pure_result_t &result) {
    jclass result_class = env->FindClass("dev/bronenos/pureparser/NativeExecuteResult");
    if (result_class == nullptr) {
        return nullptr;
    }

    jmethodID constructor = env->GetMethodID(result_class, "<init>", "(ILjava/lang/String;J)V");
    if (constructor == nullptr) {
        return nullptr;
    }

    jstring output = make_output_jstring(env, result);
    return env->NewObject(
        result_class,
        constructor,
        static_cast<jint>(result.status),
        output,
        static_cast<jlong>(result.error_offset));
}

} // namespace

extern "C" {

JNIEXPORT jlong JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeInit(
    JNIEnv *env,
    jclass /* clazz */,
    jstring element_token,
    jstring block_opener_token,
    jstring block_closer_token,
    jstring separator_token,
    jstring alias_token,
    jstring escape_token) {
    const char *element = env->GetStringUTFChars(element_token, nullptr);
    const char *block_opener = env->GetStringUTFChars(block_opener_token, nullptr);
    const char *block_closer = env->GetStringUTFChars(block_closer_token, nullptr);
    const char *separator = env->GetStringUTFChars(separator_token, nullptr);
    const char *alias = env->GetStringUTFChars(alias_token, nullptr);
    const char *escape = env->GetStringUTFChars(escape_token, nullptr);

    pure_parser_config_t config{};
    config.element_token = element;
    config.block_opener_token = block_opener;
    config.block_closer_token = block_closer;
    config.separator_token = separator;
    config.alias_token = alias;
    config.escape_token = escape;

    auto *parser = new (std::nothrow) pure_parser_t();
    if (parser != nullptr) {
        pure_parser_init(parser, &config);
    }

    env->ReleaseStringUTFChars(element_token, element);
    env->ReleaseStringUTFChars(block_opener_token, block_opener);
    env->ReleaseStringUTFChars(block_closer_token, block_closer);
    env->ReleaseStringUTFChars(separator_token, separator);
    env->ReleaseStringUTFChars(alias_token, alias);
    env->ReleaseStringUTFChars(escape_token, escape);

    return reinterpret_cast<jlong>(parser);
}

JNIEXPORT void JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeDestroy(
    JNIEnv * /* env */,
    jclass /* clazz */,
    jlong handle) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return;
    }

    pure_parser_destroy(parser);
    delete parser;
}

JNIEXPORT void JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeReset(
    JNIEnv * /* env */,
    jclass /* clazz */,
    jlong handle) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return;
    }

    pure_parser_reset(parser);
}

JNIEXPORT void JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeAssignVar(
    JNIEnv *env,
    jclass /* clazz */,
    jlong handle,
    jstring name,
    jstring value) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return;
    }

    const char *name_chars = env->GetStringUTFChars(name, nullptr);
    const char *value_chars = env->GetStringUTFChars(value, nullptr);
    pure_parser_assign_var(parser, name_chars, value_chars);
    env->ReleaseStringUTFChars(name, name_chars);
    env->ReleaseStringUTFChars(value, value_chars);
}

JNIEXPORT void JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeDiscardVar(
    JNIEnv *env,
    jclass /* clazz */,
    jlong handle,
    jstring name) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return;
    }

    const char *name_chars = env->GetStringUTFChars(name, nullptr);
    pure_parser_discard_var(parser, name_chars);
    env->ReleaseStringUTFChars(name, name_chars);
}

JNIEXPORT void JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeEnableAlias(
    JNIEnv *env,
    jclass /* clazz */,
    jlong handle,
    jstring name) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return;
    }

    const char *name_chars = env->GetStringUTFChars(name, nullptr);
    pure_parser_enable_alias(parser, name_chars);
    env->ReleaseStringUTFChars(name, name_chars);
}

JNIEXPORT void JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeDiscardAlias(
    JNIEnv *env,
    jclass /* clazz */,
    jlong handle,
    jstring name) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return;
    }

    const char *name_chars = env->GetStringUTFChars(name, nullptr);
    pure_parser_discard_alias(parser, name_chars);
    env->ReleaseStringUTFChars(name, name_chars);
}

JNIEXPORT jobject JNICALL
Java_dev_bronenos_pureparser_PureParserNative_nativeExecuteEx(
    JNIEnv *env,
    jclass /* clazz */,
    jlong handle,
    jstring formula,
    jboolean collapse_spaces,
    jboolean reset_on_finish) {
    auto *parser = parser_from_handle(handle);
    if (parser == nullptr) {
        return nullptr;
    }

    const char *formula_chars = env->GetStringUTFChars(formula, nullptr);

    pure_result_t result{};
    pure_parser_execute_ex(
        parser,
        formula_chars,
        collapse_spaces == JNI_TRUE,
        reset_on_finish == JNI_TRUE,
        &result);

    env->ReleaseStringUTFChars(formula, formula_chars);

    jobject execute_result = make_execute_result(env, result);
    pure_result_free(&result);
    return execute_result;
}

} // extern "C"
