# eftsdk

> **Archived.** Extracted from private repos for reference. Written January 2023. No guarantee it compiles or runs on any current version of Windows.

In-process SDK for Escape from Tarkov. Resolves game classes through the Mono C API at runtime rather than hardcoding virtual table offsets. Includes a Unity transform traversal routine, System namespace replicas, and class definitions for the game's player, loot, and exfiltration systems.

### Mono Field Resolution

The game runs on Unity/Mono. Rather than maintaining a fixed offset table that breaks every patch, field offsets are resolved at runtime through the Mono C API:

```cpp
mono::MonoClass* klass = mono::mono_object_get_class(object);
void* field            = mono::mono_class_get_field_from_name(klass, "FieldName");
uint32_t offset        = mono::mono_field_get_offset(field);
```

`fn_mono_object_get_class`, `fn_mono_class_get_field_from_name`, and `fn_mono_field_get_offset` are resolved once via `GetProcAddress` from the mono module and cached statically. Subsequent calls go directly through the cached pointer.

### Type Checking

Unity managed types carry a `MonoClass*` in every object. The `IsA()` method walks the `supertypes` array on the class to check inheritance without calling any managed code:

```cpp
bool Object::IsA(mono::MonoClass* classObj) {
    mono::MonoClass* thisKlass = mono::mono_object_get_class(this);
    for (int i = thisKlass->idepth - 1; i > 0; i--) {
        if (thisKlass->supertypes[i] == classObj) return true;
    }
    return false;
}
```

This is used to distinguish `LootItem`, `LootableContainer`, and `Corpse` objects when walking the loot list, since all three share the same list.

### System Namespace Replicas

`System::Array<T>`, `System::String`, and `System::Collections::Generic::List<T>` replicate the memory layout of their managed counterparts. Arrays read item count at `+0x18` and items at `+0x20`. Lists read count at `+0x18`, then dereference the backing array at `+0x10` and read items at `+0x20` of that.

`System::String` reads a wide-char buffer up to the stored length and converts to `std::string`.

### Transform World Position

`UnityEngine::Transform::WorldTransform()` walks the transform hierarchy using SSE intrinsics to replicate Unity's internal `TransformHierarchy::GetPosition`. It reads the transform access struct at `+0x38`, gets the backing arrays for positions and parent indices, then applies quaternion math up the chain to produce a world-space position.

The math uses `_mm_shuffle_epi32` and `_mm_mul_ps` for the rotation composition. The result is equivalent to reading `Transform.position` in managed code.

### GameObjectManager

`UnityEngine::GameObjectManager` provides three iteration paths: tagged objects, active objects, and camera objects. `LocalGameWorld()` chains through the active object list to find the `GameWorld` instance and returns the `ClientLocalGameWorld` pointer.

### Initialization

`SDK::Initialize()` in `src/SDK/SDK.h` resolves four things:

1. `UnityPlayer.dll` base address
2. `GameObjectManager` at `UnityPlayer.dll + 0x17FFD28`
3. `AllCamerasManager` at `UnityPlayer.dll + 0x179F500`
4. The mono module base, resolved by scanning loaded modules for a mono export

All four are validated with `Memory::QueryValid` before use.

### Game Classes

`src/SDK/Game/Classes.h` covers:

- `_::ClientLocalGameWorld`: registered players, loot list, exfiltration controller, game time
- `EFT::Player`: local player flag, player body, profile, weapon animation, death state
- `EFT::PlayerBody` + `Diz::Skinning::Skeleton`: skeleton with `EHumanBones` enum for all joints
- `EFT::Interactive::ExfiltrationPoint`: name, status
- `EFT::Interactive::LootItem`, `LootableContainer`, `Corpse`: template IDs, player side
- `_::InfoClass`: nickname, group ID, entry point, faction
- `_::TOD_Sky` / `TOD_CycleParameters`: time of day

### Detection

This is an in-process DLL. Any anti-cheat scanning loaded modules or scanning mapped memory regions will find it. The Mono API calls (`mono_object_get_class`, `mono_field_get_offset`) are legitimate exports used by the engine itself, but calls originating from an unknown module are anomalous.
