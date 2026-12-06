// File created for Jaded, the community patched Jade engine

#pragma once

#include "core/core.h"

#undef CopyFile

#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
#	define fs_chdir( PATH )             _chdir( PATH )
#	define fs_mkdir( PATH )             mkdir( PATH )
#	define fs_fseek( HANDLE, POS, DIR ) _fseeki64( HANDLE, POS, DIR )
#	define fs_ftell( HANDLE )           _ftelli64( HANDLE )
#elif CORE_SYSTEM == CORE_SYSTEM_LINUX
#	define fs_chdir( PATH )             chdir( PATH )
#	define fs_mkdir( PATH )             mkdir( PATH, 0777 )
#	define fs_fseek( HANDLE, POS, DIR ) fseeko( HANDLE, POS, DIR )
#	define fs_ftell( HANDLE )           ftello( HANDLE )
#else
#	error "IMPLEMENT ME!"
#endif

namespace core::fs
{
#if CORE_SYSTEM == CORE_SYSTEM_WINDOWS
	static constexpr unsigned char PATH_SEPERATOR = '\\';
#else// any other reasonable platform
	static constexpr unsigned char PATH_SEPERATOR = '/';
#endif

	class FileSystem
	{
	public:
		FileSystem()  = default;
		~FileSystem() = default;

		/**
		 * Returns the full path to the executable.
		 */
		static std::string GetExecutablePath();

		/**
		 * Returns the directory of the executable.
		 */
		static std::string GetExecutableDir();

		static std::string GetAppDataPath( const std::string &appName );
		static std::string NormalizePath( std::string path );

		/**
		 * Fetch the extension of the filename, in a lowercase form.
		 * @param filename	Name of the file you want the extension from.
		 * @return			Returns the extension, if found. Will be converted to lowercase.
		 */
		static std::string GetFilenameExtension( const std::string &filename );

		static bool SetWorkingDirectory( const std::string &path );

		static bool DoesLocalFileExist( const std::string &path );

		static bool CreateLocalPath( const std::string &path );

		static bool CopyFile( const std::string &src, const std::string &dst );

		static size_t GetLocalFileSize( const std::string &path );
		static time_t GetLocalFileTimestamp( const std::string &path );

		static std::string GetRelativePath( const std::string &path );

		/**
		 * Creates a temporary location files can be written out to.
		 * Paths end with a forward slash.
		 */
		static std::string GetTemporaryPath();
	};
}// namespace core::fs
