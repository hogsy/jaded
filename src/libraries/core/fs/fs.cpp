// File created for Jaded, the community patched Jade engine
// Purpose: Filesystem API for Jaded.
// Author:  Mark E. Sowden

#include "fs.h"

#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
#	include <ShlObj.h>
#	include <Shlwapi.h>
#	include <direct.h>
#elif CORE_SYSTEM == CORE_SYSTEM_LINUX
#	include <unistd.h>
#	include <sys/stat.h>
#	include <pwd.h>
#endif

//////////////////////////////////////////////////////////////////////////////////////////
//
//	FileSystem API
//

std::string core::fs::FileSystem::GetExecutablePath()
{
#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
	char filename[ 255 ];
	GetModuleFileName( nullptr, filename, sizeof( filename ) );
	return filename;//NormalizePath( filename );
#elif CORE_SYSTEM == CORE_SYSTEM_LINUX
	char filename[ 255 ];
	readlink( "/proc/self/exe", filename, sizeof( filename ) );
	return NormalizePath( filename );
#else
#	error "IMPLEMENT ME!"
#endif
}

std::string core::fs::FileSystem::GetExecutableDir()
{
	const std::string path = GetExecutablePath();
	const auto        pos  = path.rfind( PATH_SEPERATOR );
	if ( pos == std::string::npos )
	{
		return {};
	}

	return path.substr( 0, pos );
}

std::string core::fs::FileSystem::GetAppDataPath( const std::string &appName )
{
#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
	char home[ MAX_PATH ];
	if ( SUCCEEDED( SHGetFolderPath( nullptr, CSIDL_APPDATA, nullptr, 0, home ) ) )
	{
		std::string out = NormalizePath( home );
		out += PATH_SEPERATOR;
		return out + appName;
	}

	return {};
#elif CORE_SYSTEM == CORE_SYSTEM_LINUX
	const char *home;
	if ( ( home = getenv( "HOME" ) ) == nullptr )
	{
		const struct passwd *pw = getpwuid( getuid() );
		home                    = pw->pw_dir;
	}

	if ( home == nullptr )
	{
		return {};
	}

	return std::string( home ) + "/.config/" + appName;
#else
#	error "IMPLEMENT ME!"
#endif
}

std::string core::fs::FileSystem::NormalizePath( std::string path )
{
	std::replace( path.begin(), path.end(),
#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
	              '/', '\\'
#else
	              '\\', '/'
#endif
	);

	size_t p;
	if ( path.size() >= 2 && std::isalpha( path[ 0 ] ) && path[ 1 ] == ':' )
	{
		p = 2;
	}
	else
	{
		p = 0;
	}

	for ( size_t i = p; i < path.size(); ++i )
	{
		static const std::string forbiddenChars = "<>:\"|?*";
		if ( forbiddenChars.find( path[ i ] ) != std::string::npos )
		{
			path[ i ] = '_';
		}
	}

	return path;
}

std::string core::fs::FileSystem::GetFilenameExtension( const std::string &filename )
{
	const size_t pos = filename.rfind( '.' );
	if ( pos == std::string::npos || pos == 0 )
	{
		return {};
	}

	std::string ext = filename.substr( pos + 1 );
	std::transform( ext.begin(), ext.end(), ext.begin(), []( char c )
	                { return ( char ) std::tolower( c ); } );
	return ext;
}

bool core::fs::FileSystem::SetWorkingDirectory( const std::string &path )
{
	if ( fs_chdir( path.c_str() ) != 0 )
	{
#if 0
		std::string msg = "Failed to set working directory: ";
		switch ( errno )
		{
			default:
				msg += "unknown error";
				break;
			case ENOENT:
				msg += "failed to find path";
				break;
			case EINVAL:
				msg += "invalid buffer";
				break;
		}
#endif
		//TODO:err
		return false;
	}

	return true;
}

bool core::fs::FileSystem::DoesLocalFileExist( const std::string &path )
{
	struct stat buf = {};
	return stat( path.c_str(), &buf ) == 0;
}

bool core::fs::FileSystem::CreateLocalPath( const std::string &path )
{
	// path is assumed to have been normalised prior...

	std::string dir;
	for ( const auto &i : path )
	{
		dir.push_back( i );
		if ( dir.size() > 1 && i == PATH_SEPERATOR || dir.size() == path.size() )
		{
			if ( fs_mkdir( dir.c_str() ) == -1 && errno == ENOENT )
			{
				return false;
			}
		}
	}

	return true;
}

bool core::fs::FileSystem::CopyFile( const std::string &src, const std::string &dst )
{
#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
	return CopyFileA( src.c_str(), dst.c_str(), false );
#else
#	error "IMPLEMENT ME!"
#endif
}

size_t core::fs::FileSystem::GetLocalFileSize( const std::string &path )
{
	struct stat attr = {};
	stat( path.c_str(), &attr );
	return attr.st_size;
}

time_t core::fs::FileSystem::GetLocalFileTimestamp( const std::string &path )
{
	struct stat attr = {};
	stat( path.c_str(), &attr );
	return attr.st_mtime;
}

std::string core::fs::FileSystem::GetRelativePath( const std::string &path )
{
#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
	const std::string dir = GetExecutableDir();
	if ( dir.empty() )
	{
		return path;
	}

	char tmp[ MAX_PATH ] = "";
	if ( !PathRelativePathTo( tmp, dir.c_str(), FILE_ATTRIBUTE_DIRECTORY, path.c_str(), FILE_ATTRIBUTE_NORMAL ) )
	{
		return path;
	}

	return tmp;
#else
#	error "IMPLEMENT ME!"
#endif
}

std::string core::fs::FileSystem::GetTemporaryPath()
{
#if ( CORE_SYSTEM == CORE_SYSTEM_LINUX )

	char dir[] = "/tmp/jadedXXXXXX";
	if ( mkdtemp( dir ) == nullptr )
	{
		return "";
	}

	return NormalizePath( dir ) + "/";

#elif ( CORE_SYSTEM == CORE_SYSTEM_WINDOWS )

	const DWORD size = GetTempPath( 0, nullptr );
	if ( size == 0 )
	{
		return "";
	}

	std::string buffer( size, '\0' );
	GetTempPath( size, buffer.data() );

	CreateLocalPath( buffer );

	return NormalizePath( buffer );

#endif
}
