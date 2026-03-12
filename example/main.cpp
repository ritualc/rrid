#include <Windows.h>

#include <fstream>
#include <sstream>

#include "../rrid.hpp"

static uint64_t game_assembly = 0;

static void dump_class(RridClass* klass, std::string& output, const std::string& base_indent = "") {
    // Header
    std::string header = klass->is_enum() ? "enum " : (klass->is_valuetype() ? "struct " : "class ") + klass->get_name();
    std::string namespaze = klass->get_namespace();
    output += base_indent.empty() ? namespaze.empty() ? header + "\n{\n" : "namespace " + namespaze + "\n{\n\t" + header + "\n\t{\n" :
        base_indent + header + "\n" + base_indent + "{\n";

    bool generic_class = klass->is_generic();
    bool first_field = true, first_method = true, first_nested_type = true;
    std::string indent = base_indent.empty() ? (namespaze.empty() ? "\t" : "\t\t") : base_indent + "\t";

    for (RridClass* nested_type : klass->get_nested_types()) {
        if (!nested_type) {
            continue;
        }

        if (first_nested_type) {
            output += indent + "// Nested Types\n";
            first_nested_type = false;
        }

        dump_class(nested_type, output, indent);
    }

    // Fields
    for (RridField* field : klass->get_fields()) {
        if (!field) {
            continue;
        }
    
        if (first_field) {
            output += indent + "// Fields\n";
            first_field = false;
        }
    
        uint32_t flags = field->get_flags();
    
        uint32_t access_flags = flags & RRID_FIELD_ACCESS_LEVEL_MASK;
        std::string access_level =
            (access_flags == RRID_FIELD_ACCESS_LEVEL_PRIVATE)            ? "private" :
            (access_flags == RRID_FIELD_ACCESS_LEVEL_PRIVATE_PROTECTED)  ? "private protected" :
            (access_flags == RRID_FIELD_ACCESS_LEVEL_INTERNAL)           ? "internal" :
            (access_flags == RRID_FIELD_ACCESS_LEVEL_PROTECTED)          ? "protected" :
            (access_flags == RRID_FIELD_ACCESS_LEVEL_PROTECTED_INTERNAL) ? "protected internal" :
            (access_flags == RRID_FIELD_ACCESS_LEVEL_PUBLIC)             ? "public" : "";
    
        bool static_field = (flags & RRID_FIELD_ATTRIBUTE_STATIC) != 0;
    
        std::string attr;
        if (static_field)                          attr += "static ";
        if (flags & RRID_FIELD_ATTRIBUTE_READONLY) attr += "readonly ";
        if (flags & RRID_FIELD_ATTRIBUTE_CONST)    attr += "const ";
    
        output += indent + access_level + " " + attr + field->get_type() + " " + field->get_name() + ";";
    
        if (!static_field && !generic_class) {
            char buf[32];
            sprintf_s(buf, " // Offset: 0x%llX", field->get_offset());
            output += buf;
        }
    
        output += "\n";
    }
    
    if (!first_field) {
        output += "\n";
    }
    
    // Methods
    for (RridMethod* method : klass->get_methods()) {
        if (!method) {
            continue;
        }
    
        if (first_method) {
            output += indent + "// Methods\n";
            first_method = false;
        }
    
        std::string params = "(";
        size_t param_count = method->get_param_count();
        for (size_t i = 0; i < param_count; i++) {
            const auto& p = method->get_param(i);
    
            params += p.first;
            
            // Don't add an empty space for unnamed parameters
            if (!p.second.empty()) {
                params += " " + p.second;
            }
    
            if (i + 1 < param_count) {
                params += ", ";
            }
        }
    
        uint32_t flags = method->get_flags();
    
        uint32_t access_flags = flags & RRID_METHOD_ACCESS_LEVEL_MASK;
        std::string access_level =
            (access_flags == RRID_METHOD_ACCESS_LEVEL_PRIVATE)            ? "private " :
            (access_flags == RRID_METHOD_ACCESS_LEVEL_PRIVATE_PROTECTED)  ? "private protected " :
            (access_flags == RRID_METHOD_ACCESS_LEVEL_INTERNAL)           ? "internal " :
            (access_flags == RRID_METHOD_ACCESS_LEVEL_PROTECTED)          ? "protected " :
            (access_flags == RRID_METHOD_ACCESS_LEVEL_PROTECTED_INTERNAL) ? "protected internal " :
            (access_flags == RRID_METHOD_ACCESS_LEVEL_PUBLIC)             ? "public " : "";
    
        bool abstract_method = (flags & RRID_METHOD_ATTRIBUTE_ABSTRACT) != 0;
    
        std::string modifiers;
        if (flags & RRID_METHOD_ATTRIBUTE_STATIC)       modifiers += "static ";
        if (abstract_method)                            modifiers += "abstract ";
        if (flags & RRID_METHOD_ATTRIBUTE_FINAL)        modifiers += "sealed ";
        if (flags & RRID_METHOD_ATTRIBUTE_VIRTUAL)      modifiers += (flags & RRID_METHOD_ATTRIBUTE_NEW_SLOT) != 0 ? "virtual " : "override ";
        if (flags & RRID_METHOD_ATTRIBUTE_PINVOKE_IMPL) modifiers += "extern ";
    
        output += indent + access_level + modifiers + method->get_return_type() + " " + method->get_name() + params + ");";
    
        void* address = method->get_address();
        if (address && !abstract_method) {
            char buf[32];
            sprintf_s(buf, " // RVA: 0x%llX", (uint64_t)address - game_assembly);
            output += buf;
        }
    
        output += "\n";
    }
    
    // Footer
    output += base_indent.empty() ? namespaze.empty() ? "}\n\n" : "\t}\n}\n\n" : base_indent + "}\n\n";
}

DWORD WINAPI main_thread(LPVOID param) {
    // Wait for core modules to load
    while (!(game_assembly = (uint64_t)GetModuleHandle(L"GameAssembly.dll")) || !GetModuleHandle(L"UnityPlayer.dll")) {
        Sleep(100);
    }

    if (!rrid::init()) {
        MessageBox(0, L"Failed to inintalize RRID", L"Failure", MB_ICONERROR);
        return 1;
    }

    std::string output;
    for (RridImage* image : rrid::get_images()) {
        if (!image) {
            continue;
        }

        output += "// DLL: " + image->get_name() + "\n";
        for (RridClass* klass : image->get_classes()) {
            if (!klass) {
                continue;
            }
     
            dump_class(klass, output);
        }
    }

    std::ofstream file("dump.cs");
    if (!file) {
        MessageBox(0, L"Failed to create 'dump.cs' file", L"Failure", MB_ICONERROR);
        return 1;
    }

    file.write(output.data(), output.size());
    file.close();

    return MessageBox(0, L"Saved output to dump.cs", L"Success", MB_ICONASTERISK) - 1;
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH && GetModuleHandle(L"RecRoom.exe")) {
        if (HANDLE thread = CreateThread(nullptr, 0, main_thread, nullptr, 0, nullptr)) {
            CloseHandle(thread);
        }
    }

    return TRUE;
}