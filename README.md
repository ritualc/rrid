# Rec Room Runtime IL2CPP Dumper

A single-header runtime IL2CPP dumper that extracts the following metadata:
- Images
- Classes
- Fields
- Methods
- Namespaces
- Nested Types

## Features

- Single header, no dependencies
- Resolves IL2CPP API functions at runtime via pattern scanning
- Spoofs return addresses using [ret_addr_spoofer](https://github.com/lennyRBLX/ret_addr_spoofer) to bypass return address checks
- Supports direct lookups and full iteration for images, classes, fields, and methods

## Usage

```cpp
// Initialize RRID, only needs to be called once
if (!rrid::init()) {
    MessageBox(0, L"Failed to initialize RRID", L"Failure", MB_ICONERROR);
    return false;
}    

// Direct lookup
RridImage*  image  = rrid::get_image("Assembly-CSharp.dll");
RridClass*  klass  = image->get_class("RangedWeaponTrap", "");
RridField*  field  = klass->get_field("reloadTime");
RridMethod* method = klass->get_method("OnEnable", 0);

// Iteration
for (RridImage* image : rrid::get_images()) {
    if (!image) continue;

    for (RridClass* klass : image->get_classes()) {
        if (!klass) continue;

        for (RridField* field : klass->get_fields()) { ... }
        for (RridMethod* method : klass->get_methods()) { ... }
    }
}
```

## Example

The project in the `example` directory contains basic code that iterates through every image, class, field, and method and writes the output to `dump.cs`, including namespaces, nested types, access modifiers, field offsets, and method RVAs.

## Notes

This is a quick proof-of-concept, a lot can still be added and the dumper can be improved.
It can also be modified to work with any IL2CPP game where the API functions are accessible.
