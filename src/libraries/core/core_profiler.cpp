// File created for Jaded, the community patched Jade engine
// Purpose: Profiling
// Author:  Mark E. Sowden

#include "core_profiler.h"

core::Profiler core::profiler;

void core::Profiler::StartProfiling( const std::string &set )
{
	if ( !isActive )
	{
		return;
	}

	const auto i = profSets.find( set );
	if ( i == profSets.end() )
	{
		profSets.emplace( set, Profile() );
		return;
	}

	i->second.Start();
}

double core::Profiler::EndProfiling( const std::string &set )
{
	if ( !isActive )
	{
		return 0;
	}

	const auto i = profSets.find( set );
	assert( i != profSets.end() );
	i->second.End();

	return i->second.GetTimeTaken();
}

// The below should work with the old BeginRaster / EndRaster macros

extern "C" void Jaded_Profiler_StartProfiling( unsigned int set )
{
	core::profiler.StartProfiling( std::to_string( set ) );
}

extern "C" void Jaded_Profiler_EndProfiling( unsigned int set )
{
	core::profiler.EndProfiling( std::to_string( set ) );
}
