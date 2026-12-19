// File created for Jaded, the community patched Jade engine
// Purpose: GPU occlusion query logic.
// Author:  Mark E. Sowden

#include "Precomp.h"

#include "gl.h"
#include "gl_occlusion.h"

#include "OBJects/OBJBoundingVolume.h"
#include "OBJects/OBJorient.h"

#include "WORld/WORstruct.h"

gfx::OcclusionQuery::OcclusionQuery()
{
	OGL_CALL( glGenQueries( 1, &id ) );
}

gfx::OcclusionQuery::~OcclusionQuery()
{
	OGL_CALL( glDeleteQueries( 1, &id ) );
}

bool gfx::OcclusionQuery::Begin() const
{
	if ( isWaiting )
	{
		return false;
	}

	OGL_CALL( glBeginQuery( GL_ANY_SAMPLES_PASSED, id ) );
	return true;
}

void gfx::OcclusionQuery::End()
{
	OGL_CALL( glEndQuery( GL_ANY_SAMPLES_PASSED ) );

	isWaiting = true;
}

bool gfx::OcclusionQuery::QueryResult()
{
	GLuint status;
	OGL_CALL( glGetQueryObjectuiv( id, GL_QUERY_RESULT_AVAILABLE, &status ) );
	if ( !status )
	{
		// return the last result
		isWaiting = true;
		return isOccluded;
	}

	OGL_CALL( glGetQueryObjectuiv( id, GL_QUERY_RESULT, &status ) );
	isOccluded = !status;
	isWaiting  = false;
	return !isOccluded;
}

bool gfx::OcclusionQuery::IsOccluded() const
{
	return isOccluded;
}

bool gfx::OcclusionQuery::IsWaiting() const
{
	return isWaiting;
}

//////////////////////////////////////////////////////////////////////////////////////////
//
//	C API
//

static void DrawBox( OBJ_tdst_GameObject *object )
{
	// apparently the only other type is a sphere, and other code just skips checking so
	// despite this being a little dumb, I'll do the same
	// (god forbid we ever want to add other types!)

	MATH_tdst_Vector origin;
	MATH_TransformVertex( &origin, OBJ_pst_GetAbsoluteMatrix( object ), OBJ_pst_BV_GetCenter( object->pst_BV ) );

	// we'll be lazy here and just use the radius
	const float radius = OBJ_f_BV_GetRadius( object->pst_BV );

	// https://stackoverflow.com/a/46016469
	static constexpr float VERTICES[] = {
	        -1.f, 1.f, 1.f,  // Front-top-left
	        1.f, 1.f, 1.f,   // Front-top-right
	        -1.f, -1.f, 1.f, // Front-bottom-left
	        1.f, -1.f, 1.f,  // Front-bottom-right
	        1.f, -1.f, -1.f, // Back-bottom-right
	        1.f, 1.f, 1.f,   // Front-top-right
	        1.f, 1.f, -1.f,  // Back-top-right
	        -1.f, 1.f, 1.f,  // Front-top-left
	        -1.f, 1.f, -1.f, // Back-top-left
	        -1.f, -1.f, 1.f, // Front-bottom-left
	        -1.f, -1.f, -1.f,// Back-bottom-left
	        1.f, -1.f, -1.f, // Back-bottom-right
	        -1.f, 1.f, -1.f, // Back-top-left
	        1.f, 1.f, -1.f   // Back-top-right
	};

	//TODO: replace this immediate-mode shit; I'm being lazy

	OGL_CALL( glMatrixMode( GL_MODELVIEW ) );

	OGL_CALL( glBegin( GL_TRIANGLE_STRIP ) );
	for ( unsigned int i = 0; i < std::size( VERTICES ); i += 3 )
	{
		glVertex3f( -origin.x + VERTICES[ i + 2 ] * radius, origin.y + VERTICES[ i + 1 ] * radius, -origin.z + VERTICES[ i ] * radius );
#ifndef NDEBUG
		glColor4f( 1.0f, 0.0f, 0.0f, 1.0f );
#endif
	}
	OGL_CALL( glEnd() );
}

extern "C" void Gfx_Occlusion_DrawObjects( WOR_tdst_World *world )
{
	//OGL_CALL( glColorMask( GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE ) );
	OGL_CALL( glDepthMask( GL_FALSE ) );

	const TAB_tdst_PFelem *elem     = TAB_pst_PFtable_GetFirstElem( &world->st_VisibleObjects );
	const TAB_tdst_PFelem *lastElem = TAB_pst_PFtable_GetLastElem( &world->st_VisibleObjects );
	for ( ; elem <= lastElem; elem++ )
	{
		OBJ_tdst_GameObject *object = ( OBJ_tdst_GameObject * ) elem->p_Pointer;
		if ( OBJ_HasNoBV( object ) || object->ul_StatusAndControlFlags & OBJ_C_StatusFlag_Culled )
		{
			continue;
		}

		// check if we've got a query object ready to go
		gfx::OcclusionQuery *query = ( gfx::OcclusionQuery * ) object->occlusionQuery;
		if ( query == nullptr )
		{
			query = new gfx::OcclusionQuery();

			// assign it back, bleh
			object->occlusionQuery = ( GfxOcclusionQuery * ) query;
		}

		if ( !query->Begin() )
		{
			continue;
		}

		DrawBox( object );

		query->End();
	}

	//OGL_CALL( glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE ) );
	OGL_CALL( glDepthMask( GL_TRUE ) );
}

extern "C" bool Gfx_Occlusion_QueryResult( const OBJ_tdst_GameObject *object )
{
	if ( object->occlusionQuery == nullptr )
	{
		return true;
	}

	return ( ( gfx::OcclusionQuery * ) object->occlusionQuery )->QueryResult();
}
