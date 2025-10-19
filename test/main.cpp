#include "v8-external.h"
#include "v8-value.h"
#include <libplatform/libplatform.h>
#include <print>
#include <v8.h>

void Meow(v8::FunctionCallbackInfo<v8::Value> const &info) {
    info.GetReturnValue().Set(5);
}

int main() {
    v8::V8::InitializeICUDefaultLocation(nullptr);
    v8::V8::InitializeExternalStartupData(nullptr);

    std::unique_ptr<v8::Platform> platform = v8::platform::NewDefaultPlatform();
    v8::V8::InitializePlatform(platform.get());
    v8::V8::Initialize();

    v8::Isolate::CreateParams createParams;
    createParams.array_buffer_allocator = v8::ArrayBuffer::Allocator::NewDefaultAllocator();
    v8::Isolate *isolate = v8::Isolate::New(createParams);

    {
        v8::Isolate::Scope isolateScope(isolate);

        v8::HandleScope handleScope(isolate);

        v8::Local<v8::ObjectTemplate> testTemplate = v8::ObjectTemplate::New(isolate);

        testTemplate->Set(
            v8::String::NewFromUtf8(isolate, "meow").ToLocalChecked(),
            v8::FunctionTemplate::New(isolate, Meow)
        );

        v8::Local<v8::Context> context = v8::Context::New(isolate, nullptr, testTemplate);

        v8::Context::Scope contextScope(context);

        char const *Source = "'Hello, ' + 'V8 from C++!' + meow()";

        v8::Local<v8::String> source = v8::String::NewFromUtf8(isolate, Source, v8::NewStringType::kNormal).ToLocalChecked();

        v8::Local<v8::Script> script;
        if (!v8::Script::Compile(context, source).ToLocal(&script)) {
            std::println("Failed to compile script.");
            return 1;
        }

        v8::Local<v8::Value> result;
        if (!script->Run(context).ToLocal(&result)) {
            std::println("Failed to run script.");
            return 1;
        }

        v8::String::Utf8Value utf8(isolate, result);
        std::println("{}", *utf8);
    }

    isolate->Dispose();
    delete createParams.array_buffer_allocator;

    v8::V8::Dispose();

    return 0;
}
