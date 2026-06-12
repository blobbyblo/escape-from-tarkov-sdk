#pragma once

#define STR_MERGE_IMPL(a, b) a##b
#define STR_MERGE(a, b) STR_MERGE_IMPL(a, b)
#define MAKE_PAD(size) STR_MERGE(_pad, __COUNTER__)[size]
#define MEMBER(type, name, offset) struct {unsigned char MAKE_PAD(offset); type name;}

// Generates a getter and a mutable reference accessor for a field at a fixed offset.
#define DEFINE_MEMBER(type, name, offset) \
	__forceinline auto name( ) const noexcept -> type { if ( !this ) return {}; return *reinterpret_cast< type* >( reinterpret_cast< uintptr_t >( this ) + offset ); } \
	__forceinline auto name( ) -> type&               { type clown{}; if ( !this ) return clown; return *reinterpret_cast< type* >( reinterpret_cast< uintptr_t >( this ) + offset ); }
