#pragma once

#include "Utils.h"
#include "Helpers.h"

#include <String>
#include <map>

#include <xmmintrin.h>
#include <emmintrin.h>

#include <D3DX10math.h>
#pragma comment(lib, "d3dx10.lib")

// Mono C API -- resolved at runtime via GetProcAddress from the mono module.
namespace mono {
	inline uintptr_t MonoBaseAddress = 0x0;

	typedef struct _MonoClass MonoClass;
	struct _MonoClass {
		MonoClass* element_class;
		MonoClass* cast_class;
		MonoClass** supertypes;
		uint16_t     idepth;
		// ...
	};

	MonoClass* (*fn_mono_object_get_class)(void*)                             = 0;
	void*      (*fn_mono_class_get_field_from_name)(MonoClass*, const char*) = 0;
	uint32_t   (*fn_mono_field_get_offset)(void*)                            = 0;

	MonoClass* mono_object_get_class(void* classObj) {
		if (!fn_mono_object_get_class)
			fn_mono_object_get_class = decltype(fn_mono_object_get_class)(GetProcAddress((HMODULE)MonoBaseAddress, x("mono_object_get_class")));
		if (!fn_mono_object_get_class) return nullptr;
		return fn_mono_object_get_class(classObj);
	}

	void* mono_class_get_field_from_name(MonoClass* klass, const char* fieldName) {
		if (!fn_mono_class_get_field_from_name)
			fn_mono_class_get_field_from_name = decltype(fn_mono_class_get_field_from_name)(GetProcAddress((HMODULE)MonoBaseAddress, x("mono_class_get_field_from_name")));
		if (!fn_mono_class_get_field_from_name) return nullptr;
		return fn_mono_class_get_field_from_name(klass, fieldName);
	}

	uint32_t mono_field_get_offset(void* fieldObj) {
		if (!fn_mono_field_get_offset)
			fn_mono_field_get_offset = decltype(fn_mono_field_get_offset)(GetProcAddress((HMODULE)MonoBaseAddress, x("mono_field_get_offset")));
		if (!fn_mono_field_get_offset) return 0;
		return fn_mono_field_get_offset(fieldObj);
	}
}

namespace Memory {
	// Reads a null-terminated ASCII string from a raw pointer.
	class ASCII {
	public:
		ASCII() : String("") {}

		ASCII(uintptr_t ptr) : String("") {
			if (!ptr) return;
			for (int i = 0; i < 0xFF; i++) {
				char CurrentCharacter = *(char*)(ptr + i);
				if (CurrentCharacter == '\000') break;
				this->String.push_back(CurrentCharacter);
			}
		}

		std::string toString() { return this->String; }
		const char* c_str()   { return this->String.c_str(); }

	private:
		std::string String;
	};
}

// Replicated .NET / Mono runtime types.
namespace System {
	template <typename Type>
	class Array {
	public:
		Array() : Items(nullptr), ItemCount(0) {}

		Array(uintptr_t ptr) : Items(nullptr), ItemCount(0) {
			if (!ptr) return;
			this->ItemCount = *(int32_t*)(ptr + 0x18);
			if (!this->ItemCount) return;
			this->Items = new Type[this->ItemCount];
			memcpy((void*)this->Items, (void*)(ptr + 0x20), this->ItemCount * sizeof(Type));
		}

		~Array() {
			if (!this->ItemCount) return;
			this->ItemCount = 0;
			delete[] this->Items;
		}

		int32_t Size()     { return this->ItemCount; }
		Type At(int i)     { if (i > this->ItemCount || i < 0) return Type(); return this->Items[i]; }
		Type operator[](int i) { if (i > this->ItemCount || i < 0) return Type(); return this->Items[i]; }

		Array<Type>& operator=(const Array<Type>& arr) {
			this->~Array();
			this->ItemCount = arr.ItemCount;
			this->Items = new Type[this->ItemCount];
			for (int i = 0; i < arr.ItemCount; i++) this->Items[i] = arr.Items[i];
			return *this;
		}

	private:
		Type* Items;
		int32_t ItemCount;
	};

	class String {
	public:
		struct {
			char     pad_0000[0x10];
			uint32_t Length;
			wchar_t  String[0xFF];
		} InternalString;

		String() : RawString(L""), ConvertedString(""), InternalString(decltype(InternalString)()) {}

		String(uintptr_t ptr) : RawString(L""), ConvertedString(""), InternalString(decltype(InternalString)()) {
			if (!ptr) return;
			this->InternalString = *(decltype(InternalString)*)(ptr);
			this->RawString = std::wstring(InternalString.String, InternalString.Length);
			std::string TemporaryString(this->RawString.begin(), this->RawString.end());
			this->ConvertedString = TemporaryString;
		}

		std::string toString() { return this->ConvertedString; }
		const char* c_str()   { return this->ConvertedString.c_str(); }

	private:
		std::wstring RawString;
		std::string  ConvertedString;
	};

	namespace Collections { namespace Generic {
		template <typename Type>
		class List {
		public:
			List() : Items(nullptr), ItemCount(0) {}

			List(uintptr_t ptr) : Items(nullptr), ItemCount(0) {
				if (!ptr) return;
				this->ItemCount = *(int32_t*)(ptr + 0x18);
				if (!this->ItemCount) return;
				this->Items = new Type[this->ItemCount];
				uintptr_t ListBase = *(uintptr_t*)(ptr + 0x10);
				memcpy((void*)this->Items, (void*)(ListBase + 0x20), this->ItemCount * sizeof(Type));
			}

			~List() {
				if (!this->ItemCount) return;
				this->ItemCount = 0;
				delete[] this->Items;
			}

			int32_t Size()     { return this->ItemCount; }
			Type At(int i)     { if (i > this->ItemCount || i < 0) return Type(); return this->Items[i]; }
			Type operator[](int i) { if (i > this->ItemCount || i < 0) return Type(); return this->Items[i]; }

			List<Type>& operator=(const List<Type>& list) {
				this->~List();
				this->ItemCount = list.ItemCount;
				this->Items = new Type[this->ItemCount];
				for (int i = 0; i < list.ItemCount; i++) this->Items[i] = list.Items[i];
				return *this;
			}

		private:
			Type* Items;
			int32_t ItemCount;
		};
	}}

	typedef struct _MonoObject MonoObject;
	typedef struct _MonoClassField MonoClassField;
}

// Forward declarations for cross-referencing namespaces.
namespace _ {
	struct ClientLocalGameWorld;
	struct InfoClass;
	struct InventoryClass;
	namespace Profile { struct HealthClass; }
}

namespace Enum {
	struct PlayerSide {
	public:
		enum E : int32_t { Invalid, USEC, Bear, Scav = 4 };

		PlayerSide() : SideNum(0) {}
		PlayerSide(int32_t num) : SideNum(num) {}
		PlayerSide::E Get() { return (PlayerSide::E)this->SideNum; }

		std::string String() {
			switch (this->SideNum) {
			case PlayerSide::E::USEC: return x("USEC");
			case PlayerSide::E::Bear: return x("Bear");
			case PlayerSide::E::Scav: return x("Scav");
			default:                  return x("Invalid Side");
			}
		}

	private:
		int32_t SideNum;
	};

	struct ExfiltrationStatus {
	public:
		enum E : int8_t {
			Invalid,
			NotPresent,
			UncompleteRequirements,
			Countdown,
			RegularMode,
			Pending,
			AwaitsManualActivation
		};

		ExfiltrationStatus() : StatusByte(1) {}
		ExfiltrationStatus(int8_t byte) : StatusByte(byte) {}
		ExfiltrationStatus::E Get() { return (ExfiltrationStatus::E)this->StatusByte; }

		std::string String() {
			switch (this->StatusByte) {
			case E::NotPresent:              return x("Closed");
			case E::UncompleteRequirements:  return x("Has Incomplete Requirements");
			case E::Countdown:               return x("Has Countdown");
			case E::RegularMode:             return x("Open");
			case E::Pending:                 return x("Pending");
			case E::AwaitsManualActivation:  return x("Requires Manual Activation");
			default:                         return x("Invalid Exfil");
			}
		}

	private:
		int8_t StatusByte;
	};
}

namespace UnityEngine {
	struct Transform {
	public:
		Vector3 WorldPosition() {
			if (!this) return Vector3();
			return this->WorldTransform();
		}

	private:
		// Walks the Unity transform hierarchy using SIMD quaternion math.
		// Equivalent to Transform.position in managed code.
		Vector3 WorldTransform() {
			if (!this) return Vector3(0, 0, 0);

			void* InternalTransform = *(void**)((uintptr_t)this + 0x10);
			if (!InternalTransform) return Vector3();

			struct FTransformAccessReadOnly { uintptr_t* TransformData; int32_t Index; };
			struct FTransformData { uintptr_t* TransformArray; uintptr_t* TransformIndices; };
			struct FMatrix34 { Vector4 Vector0; Vector4 Vector1; Vector4 Vector2; };

			__m128 Result;
			const __m128 mulVector0 = { -2.000, 2.000, -2.000, 0.000 };
			const __m128 mulVector1 = { 2.000, -2.000, -2.000, 0.000 };
			const __m128 mulVector2 = { -2.000, -2.000, 2.000, 0.000 };

			struct FTransformAccessReadOnly TransformAccessReadOnly = *(struct FTransformAccessReadOnly*)((uintptr_t)InternalTransform + 0x38);
			struct FTransformData TransformData = *(struct FTransformData*)((uintptr_t)TransformAccessReadOnly.TransformData + 0x18);

			if (TransformData.TransformArray && TransformData.TransformIndices)
			{
				Result = *(__m128*)((uintptr_t)TransformData.TransformArray + 0x30 * TransformAccessReadOnly.Index);
				int32_t TransformIndex = *(int32_t*)((uintptr_t)TransformData.TransformIndices + 0x4 * TransformAccessReadOnly.Index);

				while (TransformIndex >= 0)
				{
					FMatrix34 Matrix34 = *(FMatrix34*)((uintptr_t)TransformData.TransformArray + 0x30 * TransformIndex);

					__m128 xxxx = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&Matrix34.Vector1), 0x00));
					__m128 yyyy = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&Matrix34.Vector1), 0x55));
					__m128 zwxy = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&Matrix34.Vector1), 0x8E));
					__m128 wzyw = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&Matrix34.Vector1), 0xDB));
					__m128 zzzz = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&Matrix34.Vector1), 0xAA));
					__m128 yxwy = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&Matrix34.Vector1), 0x71));
					__m128 tmp7 = _mm_mul_ps(*(__m128*)(&Matrix34.Vector2), Result);

					Result = _mm_add_ps(
						_mm_add_ps(
							_mm_add_ps(
								_mm_mul_ps(
									_mm_sub_ps(
										_mm_mul_ps(_mm_mul_ps(xxxx, mulVector1), zwxy),
										_mm_mul_ps(_mm_mul_ps(yyyy, mulVector2), wzyw)),
									_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0xAA))),
								_mm_mul_ps(
									_mm_sub_ps(
										_mm_mul_ps(_mm_mul_ps(zzzz, mulVector2), wzyw),
										_mm_mul_ps(_mm_mul_ps(xxxx, mulVector0), yxwy)),
									_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0x55)))),
							_mm_add_ps(
								_mm_mul_ps(
									_mm_sub_ps(
										_mm_mul_ps(_mm_mul_ps(yyyy, mulVector0), yxwy),
										_mm_mul_ps(_mm_mul_ps(zzzz, mulVector1), zwxy)),
									_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0x00))),
								tmp7)), _mm_load_ps(&Matrix34.Vector0.x));

					TransformIndex = *(int32_t*)((uintptr_t)TransformData.TransformIndices + 0x4ULL * TransformIndex);
				}
				return Vector3(Result.m128_f32[0], Result.m128_f32[1], Result.m128_f32[2]);
			}

			return Vector3();
		}
	};

	struct InternalCachedPtr {
		struct Transform* Transform() {
			if (!this) return nullptr;
			uintptr_t p1 = *(uintptr_t*)((uintptr_t)this + 0x30); if (!p1) return nullptr;
			uintptr_t p2 = *(uintptr_t*)(p1 + 0x30);              if (!p2) return nullptr;
			uintptr_t p3 = *(uintptr_t*)(p2 + 0x8);               if (!p3) return nullptr;
			return *(struct Transform**)(p3 + 0x28);
		}

		std::string get_Name() {
			if (!this) return std::string();
			uintptr_t p1 = *(uintptr_t*)((uintptr_t)this + 0x30); if (!p1) return std::string();
			return Memory::ASCII(*(uintptr_t*)(p1 + 0x60)).toString();
		}
	};

	struct Object {
	public:
		std::string object_get_Name() {
			if (!this) return std::string();
			uintptr_t* name = *(uintptr_t**)((uintptr_t)this + 0x60);
			if (!name) return std::string();
			return std::string((char*)name);
		}

		// Type check via MonoClass supertypes hierarchy (managed isinstance equivalent).
		bool IsA(mono::MonoClass* classObj) {
			if (!classObj) return false;
			mono::MonoClass* thisKlass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!thisKlass) return false;
			for (int i = thisKlass->idepth - 1; i > 0; i--) {
				mono::MonoClass* klass = thisKlass->supertypes[i];
				if (klass == classObj) return true;
			}
			return false;
		}
	};

	struct MonoBehaviour : Object {
	public:
		struct InternalCachedPtr* get_m_CachedPtr() {
			if (!this) return nullptr;
			return *(struct InternalCachedPtr**)((uintptr_t)this + 0x10);
		}
	};

	struct BaseObject {
	public:
		struct BaseObject* BLink() { if (!this) return nullptr; return *(struct BaseObject**)((uintptr_t)this); }
		struct BaseObject* FLink() { if (!this) return nullptr; return *(struct BaseObject**)((uintptr_t)this + 0x8); }
		struct Object*     GetThis() { if (!this) return nullptr; return *(struct Object**)((uintptr_t)this + 0x10); }
	};

	struct GameObjectManager {
	public:
		template <typename Type>
		Type GetTaggedObject(std::string Name) {
			if (!this) return nullptr;
			for (BaseObject* i = this->GetTaggedObjects(); i != (BaseObject*)this; i = i->FLink()) {
				Object* obj = i->GetThis(); if (!obj) continue;
				std::string n = obj->object_get_Name();
				if (n.size() && strstr(n.c_str(), Name.c_str())) return (Type)obj;
			}
			return nullptr;
		}

		template <typename Type>
		Type GetActiveObject(std::string Name) {
			if (!this) return nullptr;
			auto base = this->GetActiveObjects(); if (!base) return nullptr;
			auto obj  = base->GetThis();          if (!obj) return nullptr;
			while (this->GetLastActiveObject() != obj) {
				if (!obj) break;
				std::string n = obj->object_get_Name();
				if (n.size() && strstr(n.c_str(), Name.c_str())) return (Type)obj;
				base = base->FLink(); if (!base) break;
				obj = base->GetThis();
			}
			return nullptr;
		}

		template <typename Type>
		Type GetCameraObject(std::string Name) {
			if (!this) return nullptr;
			for (BaseObject* i = this->GetCameraObjects();; i = i->FLink()) {
				if (!i) break;
				Object* obj = i->GetThis(); if (!obj) break;
				std::string n = obj->object_get_Name();
				if (n.size() && strstr(n.c_str(), Name.c_str())) return (Type)obj;
				if (i == this->GetTaggedObjects()) break;
			}
			return nullptr;
		}

		struct _::ClientLocalGameWorld* LocalGameWorld() {
			if (!this) return nullptr;
			auto gw = this->GetGameWorld(); if (!gw) return nullptr;
			uintptr_t* p1 = *(uintptr_t**)((uintptr_t)gw + 0x30);  if (!p1) return nullptr;
			uintptr_t* p2 = *(uintptr_t**)((uintptr_t)p1 + 0x18);  if (!p2) return nullptr;
			return *(struct _::ClientLocalGameWorld**)((uintptr_t)p2 + 0x28);
		}

	private:
		struct BaseObject* GetTaggedObjects()    { if (!this) return nullptr; return *(struct BaseObject**)((uintptr_t)this + 0x10); }
		struct BaseObject* GetActiveObjects()    { if (!this) return nullptr; return *(struct BaseObject**)((uintptr_t)this + 0x28); }
		struct BaseObject* GetCameraObjects()    { if (!this) return nullptr; return *(struct BaseObject**)((uintptr_t)this + 0x18); }
		struct Object*     GetLastActiveObject() {
			if (!this) return nullptr;
			auto base = *(uintptr_t**)((uintptr_t)this + 0x10);
			return *(struct Object**)((uintptr_t)base + 0x20);
		}
		void* GetGameWorld() { if (!this) return nullptr; return this->GetActiveObject<void*>(x("GameWorld")); }
	};

	struct CameraEntity {
	public:
		Matrix4x4 get_ViewMatrix() {
			if (!this) return Matrix4x4();
			return *(Matrix4x4*)((uintptr_t)this + 0xDC);
		}

		Vector3 WorldToScreen(Vector3 WorldPosition) {
			if (!this) return Vector3();
			Matrix4x4 ViewMatrix = this->get_ViewMatrix();
			Vector3 Transform = { ViewMatrix.m03, ViewMatrix.m13, ViewMatrix.m23 };
			Vector3 Right     = { ViewMatrix.m00, ViewMatrix.m10, ViewMatrix.m20 };
			Vector3 Up        = { ViewMatrix.m01, ViewMatrix.m11, ViewMatrix.m21 };
			float w = Transform.dot(WorldPosition) + ViewMatrix.m33;
			if (w < 0.099f) return Vector3();
			float x = Right.dot(WorldPosition) + ViewMatrix.m30;
			float y = Up.dot(WorldPosition)    + ViewMatrix.m31;
			return Vector3(
				(Renderer::Get()->ScreenSize().first  / 2) * (1.f + x / w),
				(Renderer::Get()->ScreenSize().second / 2) * (1.f - y / w),
				w);
		}
	};

	struct CameraComponent : Object {
	public:
		struct CameraEntity* get_CameraEntity() {
			if (!this) return nullptr;
			uintptr_t p1 = *(uintptr_t*)((uintptr_t)this + 0x30); if (!p1) return nullptr;
			return *(struct CameraEntity**)(p1 + 0x18);
		}
	};

	struct AllCamerasManager {
	public:
		struct {
			uintptr_t* Cameras;
			uint64_t MinimumCount;
			uint64_t CurrentCount;
			uint64_t MaximumCount;
		} CameraArray;

		struct CameraComponent* FindCameraByName(std::string Name) {
			if (!this) return nullptr;
			CameraArray = *(decltype(CameraArray)*)((uintptr_t)this);
			if (CameraArray.CurrentCount) {
				for (int i = 0; i < (int)CameraArray.CurrentCount; i++) {
					uintptr_t CameraEntity = CameraArray.Cameras[i]; if (!CameraEntity) continue;
					bool IsActive = *(bool*)(CameraEntity + 0x39);    if (!IsActive) continue;
					struct CameraComponent* CameraObject = *(struct CameraComponent**)(CameraEntity + 0x30);
					if (!CameraObject) continue;
					std::string CameraName = CameraObject->object_get_Name().c_str();
					if (Name.size() && CameraName.size() && strstr(CameraName.c_str(), Name.c_str()))
						return CameraObject;
				}
			}
			return nullptr;
		}
	};
}

namespace Diz::Skinning {
	struct Skeleton : UnityEngine::MonoBehaviour {
	public:
		static mono::MonoClass* klass;

		System::Collections::Generic::List<UnityEngine::Transform*> get__values() {
			if (!this) return System::Collections::Generic::List<UnityEngine::Transform*>();
			if (!Skeleton::klass) Skeleton::klass = mono::mono_object_get_class((void*)this);
			if (!Skeleton::klass) return System::Collections::Generic::List<UnityEngine::Transform*>();

			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) {
				Field = mono::mono_class_get_field_from_name(Skeleton::klass, x("_values"));
				FieldOffset = mono::mono_field_get_offset(Field);
			}

			return System::Collections::Generic::List<UnityEngine::Transform*>(*(uintptr_t*)((uintptr_t)this + FieldOffset));
		}

		enum EHumanBones {
			Empty = 0, IKController, Mesh,
			Vest_0, Vest_1,
			backpack, backpack_0, backpack_1, backpack_2,
			razgruz, razgruz_0, razgruz_1, razgruz_2,
			Root_Joint, HumanPelvis,
			HumanLThigh1, HumanLThigh2, HumanLCalf, HumanLFoot, HumanLToe,
			HumanRThigh1, HumanRThigh2, HumanRCalf, HumanRFoot, HumanRToe,
			Bear_Feet, USEC_Feet, BEAR_feet_1,
			weapon_holster_pistol,
			HumanSpine1, HumanGear1, HumanGear2, HumanGear3, HumanGear4, HumanGear4_1, HumanGear5,
			HumanSpine2, HumanSpine3,
			IK_S_LForearm1, IK_S_LForearm2, IK_S_LForearm3,
			IK_S_LPalm,
			IK_S_LDigit11, IK_S_LDigit12, IK_S_LDigit13,
			IK_S_LDigit21, IK_S_LDigit22, IK_S_LDigit23,
			IK_S_LDigit31, IK_S_LDigit32, IK_S_LDigit33,
			IK_S_LDigit41, IK_S_LDigit42, IK_S_LDigit43,
			IK_S_LDigit51, IK_S_LDigit52, IK_S_LDigit53,
			XYZ, LCollarbone_anim, RCollarbone_anim, RCollarbone_anim_XYZ_1,
			Weapon_root_3rd_anim, Weapon_root_3rd_anim_XYZ_1,
			Bend_Goal_Left, Bend_Goal_Right, Bend_Goal_Right_XYZ_1,
			HumanRibcage,
			IK_LForearm1, IK_LForearm2, IK_LForearm3, IK_LPalm,
			IK_LDigit11, IK_LDigit12, IK_LDigit13,
			IK_LDigit21, IK_LDigit22, IK_LDigit23,
			IK_LDigit31, IK_LDigit32, IK_LDigit33,
			IK_LDigit41, IK_LDigit42, IK_LDigit43,
			IK_LDigit51, IK_LDigit52, IK_LDigit53,
			Camera_animated, CameraContainer, Cam,
			HumanLCollarbone, HumanLUpperarm,
			HumanLForearm1, HumanLForearm2, HumanLForearm3, HumanLPalm,
			HumanLDigit11, HumanLDigit12, HumanLDigit13,
			HumanLDigit21, HumanLDigit22, HumanLDigit23,
			HumanLDigit31, HumanLDigit32, HumanLDigit33,
			HumanLDigit41, HumanLDigit42, HumanLDigit43,
			HumanLDigit51, HumanLDigit52, HumanLDigit53,
			HumanRCollarbone, HumanRUpperarm,
			HumanRForearm1, HumanRForearm2, HumanRForearm3, HumanRPalm,
			HumanRDigit11, HumanRDigit12, HumanRDigit13,
			HumanRDigit21, HumanRDigit22, HumanRDigit23,
			HumanRDigit31, HumanRDigit32, HumanRDigit33,
			HumanRDigit41, HumanRDigit42, HumanRDigit43,
			HumanRDigit51, HumanRDigit52, HumanRDigit53,
			Weapon_root, HumanNeck, HumanHead, HumanBackpack,
			weapon_holster, weapon_holster1, Camera_animated_3rd
		};

	}; mono::MonoClass* Skeleton::klass = nullptr;
}

namespace EFT {
	struct GameWorld : UnityEngine::MonoBehaviour {
		static mono::MonoClass* klass;
	}; mono::MonoClass* GameWorld::klass = nullptr;

	struct ClientGameWorld : GameWorld {
		static mono::MonoClass* klass;
	}; mono::MonoClass* ClientGameWorld::klass = nullptr;

	namespace Interactive {
		struct InteractableObject : UnityEngine::MonoBehaviour {
			static mono::MonoClass* klass;
		}; mono::MonoClass* InteractableObject::klass = nullptr;

		struct WorldInteractiveObject : UnityEngine::MonoBehaviour {
			static mono::MonoClass* klass;
		}; mono::MonoClass* WorldInteractiveObject::klass = nullptr;

		struct ExitTriggerSettings : UnityEngine::Object {
		public:
			static mono::MonoClass* klass;

			std::string get_Name() {
				if (!this) return std::string();
				if (!ExitTriggerSettings::klass) ExitTriggerSettings::klass = mono::mono_object_get_class((void*)this);
				if (!ExitTriggerSettings::klass) return std::string();
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(ExitTriggerSettings::klass, x("Name")); FieldOffset = mono::mono_field_get_offset(Field); }
				return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
			}
		}; mono::MonoClass* ExitTriggerSettings::klass = nullptr;

		struct ExfiltrationPoint : UnityEngine::MonoBehaviour {
		public:
			static mono::MonoClass* klass;

			struct ExitTriggerSettings* get_Settings() {
				if (!this) return nullptr;
				if (!ExfiltrationPoint::klass) ExfiltrationPoint::klass = mono::mono_object_get_class((System::MonoObject*)this);
				if (!ExfiltrationPoint::klass) return nullptr;
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(ExfiltrationPoint::klass, x("Settings")); FieldOffset = mono::mono_field_get_offset(Field); }
				return *(struct ExitTriggerSettings**)((uintptr_t)this + FieldOffset);
			}

			Enum::ExfiltrationStatus get__status() {
				if (!this) return Enum::ExfiltrationStatus::E::NotPresent;
				if (!ExfiltrationPoint::klass) ExfiltrationPoint::klass = mono::mono_object_get_class((void*)this);
				if (!ExfiltrationPoint::klass) return Enum::ExfiltrationStatus::E::NotPresent;
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(ExfiltrationPoint::klass, x("_status")); FieldOffset = mono::mono_field_get_offset(Field); }
				return Enum::ExfiltrationStatus(*(int8_t*)((uintptr_t)this + FieldOffset));
			}
		}; mono::MonoClass* ExfiltrationPoint::klass = nullptr;

		struct ScavExfiltrationPoint : ExfiltrationPoint {
			static mono::MonoClass* klass;
		}; mono::MonoClass* ScavExfiltrationPoint::klass = nullptr;

		struct LootItem : InteractableObject {
		public:
			static mono::MonoClass* klass;

			void ForceKlass() { if (!this) return; if (!LootItem::klass) LootItem::klass = mono::mono_object_get_class((void*)this); }

			std::string get_TemplateId() {
				if (!this) return std::string();
				if (!LootItem::klass) LootItem::klass = mono::mono_object_get_class((void*)this);
				if (!LootItem::klass) return std::string();
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(LootItem::klass, x("TemplateId")); FieldOffset = mono::mono_field_get_offset(Field); }
				return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
			}
		}; mono::MonoClass* LootItem::klass = nullptr;

		struct LootableContainer : WorldInteractiveObject {
		public:
			static mono::MonoClass* klass;

			void ForceKlass() { if (!this) return; if (!LootableContainer::klass) LootableContainer::klass = mono::mono_object_get_class((void*)this); }

			std::string get_Template() {
				if (!this) return std::string();
				if (!LootableContainer::klass) LootableContainer::klass = mono::mono_object_get_class((void*)this);
				if (!LootableContainer::klass) return std::string();
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(LootableContainer::klass, x("Template")); FieldOffset = mono::mono_field_get_offset(Field); }
				return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
			}
		}; mono::MonoClass* LootableContainer::klass = nullptr;

		struct Corpse : LootItem {
		public:
			static mono::MonoClass* klass;

			void ForceKlass() { if (!this) return; if (!Corpse::klass) Corpse::klass = mono::mono_object_get_class((void*)this); }

			Enum::PlayerSide get_eplayerSide_0() {
				if (!this) return Enum::PlayerSide();
				if (!Corpse::klass) Corpse::klass = mono::mono_object_get_class((void*)this);
				if (!Corpse::klass) return Enum::PlayerSide();
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(Corpse::klass, x("eplayerSide_0")); FieldOffset = mono::mono_field_get_offset(Field); }
				return Enum::PlayerSide(*(int32_t*)((uintptr_t)this + FieldOffset));
			}
		}; mono::MonoClass* Corpse::klass = nullptr;
	}

	namespace Animations {
		struct BreathEffector : UnityEngine::Object {
		public:
			static mono::MonoClass* klass;

			int32_t get_Intensity() {
				if (!this) return false;
				if (!BreathEffector::klass) BreathEffector::klass = mono::mono_object_get_class((System::MonoObject*)this);
				if (!BreathEffector::klass) return false;
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(BreathEffector::klass, x("Intensity")); FieldOffset = mono::mono_field_get_offset(Field); }
				return *(int32_t*)((uintptr_t)this + FieldOffset);
			}

			void set_Intensity(int32_t newIntensity) {
				if (!this) return;
				if (!BreathEffector::klass) BreathEffector::klass = mono::mono_object_get_class((System::MonoObject*)this);
				if (!BreathEffector::klass) return;
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(BreathEffector::klass, x("Intensity")); FieldOffset = mono::mono_field_get_offset(Field); }
				*(int32_t*)((uintptr_t)this + FieldOffset) = newIntensity;
			}
		}; mono::MonoClass* BreathEffector::klass = nullptr;

		struct ProceduralWeaponAnimation : UnityEngine::MonoBehaviour {
		public:
			static mono::MonoClass* klass;

			struct BreathEffector* get_Breath() {
				if (!this) return nullptr;
				if (!ProceduralWeaponAnimation::klass) ProceduralWeaponAnimation::klass = mono::mono_object_get_class((System::MonoObject*)this);
				if (!ProceduralWeaponAnimation::klass) return nullptr;
				static void* Field = nullptr; static uint32_t FieldOffset = 0;
				if (!Field) { Field = mono::mono_class_get_field_from_name(ProceduralWeaponAnimation::klass, x("Breath")); FieldOffset = mono::mono_field_get_offset(Field); }
				return *(struct BreathEffector**)((uintptr_t)this + FieldOffset);
			}
		}; mono::MonoClass* ProceduralWeaponAnimation::klass = nullptr;
	}

	struct Player : UnityEngine::MonoBehaviour {
	public:
		static mono::MonoClass* klass;

		// action_0 is set only on the local player.
		bool IsLocalPlayer() {
			if (!this) return false;
			if (!Player::klass) Player::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Player::klass) return false;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Player::klass, x("action_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(int32_t*)((uintptr_t)this + FieldOffset);
		}

		struct PlayerBody* get__playerBody() {
			if (!this) return nullptr;
			if (!Player::klass) Player::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Player::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Player::klass, x("_playerBody")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct PlayerBody**)((uintptr_t)this + FieldOffset);
		}

		struct Animations::ProceduralWeaponAnimation* get_proceduralWeaponAnimation_0() {
			if (!this) return nullptr;
			if (!Player::klass) Player::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Player::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Player::klass, x("proceduralWeaponAnimation_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct Animations::ProceduralWeaponAnimation**)((uintptr_t)this + FieldOffset);
		}

		struct Interactive::Corpse* get_Corpse() {
			if (!this) return nullptr;
			if (!Player::klass) Player::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Player::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Player::klass, x("Corpse")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct Interactive::Corpse**)((uintptr_t)this + FieldOffset);
		}

		struct Profile* get_profile_0() {
			if (!this) return nullptr;
			if (!Player::klass) Player::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Player::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Player::klass, x("profile_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct Profile**)((uintptr_t)this + FieldOffset);
		}

		bool get__isDeadAlready() {
			if (!this) return true;
			if (!Player::klass) Player::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Player::klass) return true;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Player::klass, x("_isDeadAlready")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(bool*)((uintptr_t)this + FieldOffset);
		}
	}; mono::MonoClass* Player::klass = nullptr;

	struct PlayerBody : UnityEngine::MonoBehaviour {
	public:
		static mono::MonoClass* klass;

		struct Diz::Skinning::Skeleton* get_SkeletonRootJoint() {
			if (!this) return nullptr;
			if (!PlayerBody::klass) PlayerBody::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!PlayerBody::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(PlayerBody::klass, x("SkeletonRootJoint")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct Diz::Skinning::Skeleton**)((uintptr_t)this + FieldOffset);
		}
	}; mono::MonoClass* PlayerBody::klass = nullptr;

	struct Profile : UnityEngine::Object {
	public:
		static mono::MonoClass* klass;

		std::string get_AccountId() {
			if (!this) return std::string();
			if (!Profile::klass) Profile::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Profile::klass) return std::string();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Profile::klass, x("AccountId")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
		}

		struct _::InfoClass* get_Info() {
			if (!this) return nullptr;
			if (!Profile::klass) Profile::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Profile::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Profile::klass, x("Info")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct _::InfoClass**)((uintptr_t)this + FieldOffset);
		}

		struct _::Profile::HealthClass* get_Health() {
			if (!this) return nullptr;
			if (!Profile::klass) Profile::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Profile::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Profile::klass, x("Health")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct _::Profile::HealthClass**)((uintptr_t)this + FieldOffset);
		}

		struct _::InventoryClass* get_Inventory() {
			if (!this) return nullptr;
			if (!Profile::klass) Profile::klass = mono::mono_object_get_class((System::MonoObject*)this);
			if (!Profile::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(Profile::klass, x("Inventory")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct _::InventoryClass**)((uintptr_t)this + FieldOffset);
		}
	}; mono::MonoClass* Profile::klass = nullptr;
}

namespace _ {
	struct GameTimeClass : UnityEngine::Object {
	public:
		static mono::MonoClass* klass;

		void set_dateTime_0() {
			if (!this) return;
			if (!GameTimeClass::klass) GameTimeClass::klass = mono::mono_object_get_class((void*)this);
			if (!GameTimeClass::klass) return;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(GameTimeClass::klass, x("dateTime_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			*(uint64_t*)((uintptr_t)this + FieldOffset) = 0x0ull;
		}

		void set_dateTime_1() {
			if (!this) return;
			if (!GameTimeClass::klass) GameTimeClass::klass = mono::mono_object_get_class((void*)this);
			if (!GameTimeClass::klass) return;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(GameTimeClass::klass, x("dateTime_1")); FieldOffset = mono::mono_field_get_offset(Field); }
			*(uint64_t*)((uintptr_t)this + FieldOffset) = 0x0ull;
		}
	}; mono::MonoClass* GameTimeClass::klass = nullptr;

	struct TOD_CycleParameters : UnityEngine::MonoBehaviour {
	public:
		static mono::MonoClass* klass;

		void set_Hour(float hour) {
			if (!this) return;
			if (!TOD_CycleParameters::klass) TOD_CycleParameters::klass = mono::mono_object_get_class((void*)this);
			if (!TOD_CycleParameters::klass) return;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(TOD_CycleParameters::klass, x("Hour")); FieldOffset = mono::mono_field_get_offset(Field); }
			*(float*)((uintptr_t)this + FieldOffset) = hour;
		}
	}; mono::MonoClass* TOD_CycleParameters::klass = nullptr;

	struct TOD_Sky : UnityEngine::MonoBehaviour {
	public:
		static mono::MonoClass* klass;

		struct TOD_CycleParameters* get_Cycle() {
			if (!this) return nullptr;
			if (!TOD_Sky::klass) TOD_Sky::klass = mono::mono_object_get_class((void*)this);
			if (!TOD_Sky::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(TOD_Sky::klass, x("Cycle")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct TOD_CycleParameters**)((uintptr_t)this + FieldOffset);
		}
	}; mono::MonoClass* TOD_Sky::klass = nullptr;

	struct ClientLocalGameWorld : EFT::ClientGameWorld {
	public:
		static mono::MonoClass* klass;

		struct ExfiltrationControllerClass* get_ExfiltrationController() {
			if (!this) return nullptr;
			if (!ClientLocalGameWorld::klass) ClientLocalGameWorld::klass = mono::mono_object_get_class((void*)this);
			if (!ClientLocalGameWorld::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(ClientLocalGameWorld::klass, x("gclass1021_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct ExfiltrationControllerClass**)((uintptr_t)this + FieldOffset);
		}

		struct GameTimeClass* get_GameDateTime() {
			if (!this) return nullptr;
			if (!ClientLocalGameWorld::klass) ClientLocalGameWorld::klass = mono::mono_object_get_class((void*)this);
			if (!ClientLocalGameWorld::klass) return nullptr;
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(ClientLocalGameWorld::klass, x("GameDateTime")); FieldOffset = mono::mono_field_get_offset(Field); }
			return *(struct GameTimeClass**)((uintptr_t)this + FieldOffset);
		}

		System::Collections::Generic::List<struct EFT::Interactive::LootItem*> get_LootList() {
			if (!this) return System::Collections::Generic::List<struct EFT::Interactive::LootItem*>();
			if (!ClientLocalGameWorld::klass) ClientLocalGameWorld::klass = mono::mono_object_get_class((void*)this);
			if (!ClientLocalGameWorld::klass) return System::Collections::Generic::List<struct EFT::Interactive::LootItem*>();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(ClientLocalGameWorld::klass, x("LootList")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::Collections::Generic::List<struct EFT::Interactive::LootItem*>(*(uintptr_t*)((uintptr_t)this + FieldOffset));
		}

		System::Collections::Generic::List<struct EFT::Player*> get_RegisteredPlayers() {
			if (!this) return System::Collections::Generic::List<struct EFT::Player*>();
			if (!ClientLocalGameWorld::klass) ClientLocalGameWorld::klass = mono::mono_object_get_class((void*)this);
			if (!ClientLocalGameWorld::klass) return System::Collections::Generic::List<struct EFT::Player*>();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(ClientLocalGameWorld::klass, x("RegisteredPlayers")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::Collections::Generic::List<struct EFT::Player*>(*(uintptr_t*)((uintptr_t)this + FieldOffset));
		}
	}; mono::MonoClass* ClientLocalGameWorld::klass = nullptr;

	struct ExfiltrationControllerClass : UnityEngine::Object {
	public:
		static mono::MonoClass* klass;

		System::Array<struct EFT::Interactive::ExfiltrationPoint*> get_exfiltrationPoint_0() {
			if (!this) return System::Array<struct EFT::Interactive::ExfiltrationPoint*>();
			if (!ExfiltrationControllerClass::klass) ExfiltrationControllerClass::klass = mono::mono_object_get_class((void*)this);
			if (!ExfiltrationControllerClass::klass) return System::Array<struct EFT::Interactive::ExfiltrationPoint*>();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(ExfiltrationControllerClass::klass, x("exfiltrationPoint_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::Array<struct EFT::Interactive::ExfiltrationPoint*>(*(uintptr_t*)((uintptr_t)this + FieldOffset));
		}

		System::Array<struct EFT::Interactive::ExfiltrationPoint*> get_scavExfiltrationPoint_0() {
			if (!this) return System::Array<struct EFT::Interactive::ExfiltrationPoint*>();
			if (!ExfiltrationControllerClass::klass) ExfiltrationControllerClass::klass = mono::mono_object_get_class((void*)this);
			if (!ExfiltrationControllerClass::klass) return System::Array<struct EFT::Interactive::ExfiltrationPoint*>();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(ExfiltrationControllerClass::klass, x("scavExfiltrationPoint_0")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::Array<struct EFT::Interactive::ExfiltrationPoint*>(*(uintptr_t*)((uintptr_t)this + FieldOffset));
		}
	}; mono::MonoClass* ExfiltrationControllerClass::klass = nullptr;

	struct InfoClass : UnityEngine::Object {
	public:
		static mono::MonoClass* klass;

		std::string get_Nickname() {
			if (!this) return std::string();
			if (!InfoClass::klass) InfoClass::klass = mono::mono_object_get_class((void*)this);
			if (!InfoClass::klass) return std::string();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(InfoClass::klass, x("Nickname")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
		}

		std::string get_MainProfileNickname() {
			if (!this) return std::string();
			if (!InfoClass::klass) InfoClass::klass = mono::mono_object_get_class((void*)this);
			if (!InfoClass::klass) return std::string();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(InfoClass::klass, x("MainProfileNickname")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
		}

		std::string get_GroupId() {
			if (!this) return std::string();
			if (!InfoClass::klass) InfoClass::klass = mono::mono_object_get_class((void*)this);
			if (!InfoClass::klass) return std::string();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(InfoClass::klass, x("GroupId")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
		}

		std::string get_EntryPoint() {
			if (!this) return std::string();
			if (!InfoClass::klass) InfoClass::klass = mono::mono_object_get_class((void*)this);
			if (!InfoClass::klass) return std::string();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(InfoClass::klass, x("EntryPoint")); FieldOffset = mono::mono_field_get_offset(Field); }
			return System::String(*(uintptr_t*)((uintptr_t)this + FieldOffset)).toString();
		}

		Enum::PlayerSide get_Side() {
			if (!this) return Enum::PlayerSide();
			if (!InfoClass::klass) InfoClass::klass = mono::mono_object_get_class((void*)this);
			if (!InfoClass::klass) return Enum::PlayerSide();
			static void* Field = nullptr; static uint32_t FieldOffset = 0;
			if (!Field) { Field = mono::mono_class_get_field_from_name(InfoClass::klass, x("Side")); FieldOffset = mono::mono_field_get_offset(Field); }
			return Enum::PlayerSide(*(int32_t*)((uintptr_t)this + FieldOffset));
		}
	}; mono::MonoClass* InfoClass::klass = nullptr;

	struct InventoryClass : UnityEngine::Object {
		static mono::MonoClass* klass;
	}; mono::MonoClass* InventoryClass::klass = nullptr;

	namespace Profile {
		struct HealthClass : UnityEngine::Object {
			static mono::MonoClass* klass;
		}; mono::MonoClass* HealthClass::klass = nullptr;
	}
}
