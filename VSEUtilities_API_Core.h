/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read 
the documentation in a very much neater way (linked with examples, 
explanations and more) it is *highly recommended* to open VSEUtilities.chm 
which can be found in the documentation folder of VSEUtilities.

------------------------------------------------------------------------------*/




/* $Id: VSEUtilities_API_Core.h 2821 2024-06-03 10:14:05Z deexpuch $
 * ----------------------------------------------------------------------------
 *
 * PROJECT: 	VSE Utilities Library
 *
 * COMPONENT:	vseUtilities
 *
 * REVISION:	$Revision: 2821 $ 	$Author: deexpuch $
 *				$Date: 2024-06-03 12:14:05 +0200 (Mon, 03 Jun 2024) $
 *
 * ----------------------------------------------------------------------------
 *				(c) 2021 ifm electronic gmbh - All rights reserved.
 * ----------------------------------------------------------------------------
 */






#ifndef _VSEUTILITIES_API_CORE_H_
#define _VSEUTILITIES_API_CORE_H_


#if	defined(WIN32) || defined(_WIN32) || defined(__WIN32__)
#	define VSEUTILITIES_API_OS_WIN
#endif

#if	defined(WIN64) || defined(_WIN64) || defined(__WIN64__)
#	define VSEUTILITIES_API_OS_WIN
#endif

#if defined(__linux__) || defined(__linux)
#	define VSEUTILITIES_API_OS_LINUX
#endif


#if (!defined VSEUTILITIES_API_OS_WIN) && (!defined VSEUTILITIES_API_OS_LINUX)
#ifndef SWIG
#error Platform not supported
#endif // SWIG
#endif





#include <functional>
#include <map>
#include <vector>
#include <set>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <chrono>

#ifdef VSEUTILITIES_API_OS_WIN
#include <windows.h>
#endif

#ifdef VSEUTILITIES_API_OS_LINUX
#include <dlfcn.h>
#endif


// This defines the version of the API
#define VSE_UTILITIES_API_VERSION 0x000C0000


/** Namespace which encapsulates all classes and definitions regarding the \LIBRARY_TITLE. */
namespace vseUtilities
{
	/** Notification codes within VSEUtilities. */
	enum class NotificationCode : uint32_t
	{
		ok = 0,							///< Operation/call succeeded
		cancelled = 1,					///< Operation/call was cancelled

#ifndef DOXYGEN_RUN
		// --------- Error codes 
		minError = 0x80000000u,
#endif
		internalError = 0x80000001u,		///< An internal error occurred
		outOfMemory,						///< Not enough memory
		timeOut,							///< Time out (mostly in network communications)
		apiCallFailed,						///< Some not specified API call failed
		itemAlreadyExists,					///< The item to create/add already exists
		itemNotFound,						///< The requested item does not exist
		resourceUnavailable,				///< A resource is not available
		notImplemented,						///< The called method is not implemented
		loadLibraryFailed,					///< Loading the binary library failed 
		busy,								///< The entity is busy
		noData,								///< No data was found where expected
		functionMissing,					///< A function is missing
		notSupported,						///< The requested function/entity/operation is not supported
		plugInLoadingFailed,				///< Loading a plug in failed
		freeMemoryFailed,					///< Error in memory handling
		plugInError,						///< Unspecified error in a plug in
		configurationNotValid,				///< The found configuration is not valid
		noFreeId,							///< No free ID available any more
		stringTooLong,						///< The given string is too long
		emptyString,						///< The given string is empty
		tooManyObjects,						///< Too many objects are already present
		noFreeSlot,							///< No free slot available
		notPossible,						///< Operation is not possible (mostly because of an operation still/already running)
		divisionByZero,						///< Division by zero
		projectAlreadyOpen,					///< The project is already open
		noProjectOpened,					///< No project is opened
		unsavedChanges,						///< There are unsaved changes
		notYosemite,						///< Not Yosemite conform
		invalidProject,						///< The project is invalid
		projectTooOld,						///< A project file (or a parameter file etc.) is too old to be read
		projectTooNew,						///< A project file (or a parameter file etc.) is too new to be read
		adminRequired,						///< Administrator rights required but not found
		elevatedAdminRequired,				///< Elevated administrator rights required but not found
		addressInUse,						///< The given address is already in use
		wrongSystemMode,					///< The system mode is not as required
		corruptMessage,						///< A corrupt message has been received
		unknownError,						///< Unknown error
		outOfOrder,							///< Out of order
		limitedAccess,						///< Access is limited
		unknownMessage,						///< Received an unknown message
		doesNotExist,						///< The requested item/object does not exist
		resourceAlreadyInUse,				///< The requested resource is already in use
		formatNotSupported,					///< The given format is not supported
		dataTooBig,							///< The given amount of data is too big
		unsupportedProtocolVersion,			///< The found protocol version is not supported
		unsupportedDeviceType,				///< The found device type is not supported
		uiCreationFailed,					///< Creation of User Interface failed
		illegalDeviceName,					///< The given name is not valid for devices
		libraryGetProcAddressFailed,		///< An entry point in the binary library could not be resolved
		unsupportedApiVersion,				///< The requested API version does not match to the one implemented in the library
		unsupportedFirmwareVersion,			///< The requested operation (or e.g. writing a xpar file) does not support the actual device's firmware version
		parameterSetHasWarnings,			///< The parameter set can not be written to the device because it has warnings
		parameterSetHasErrors,				///< The parameter set can not be written to the device because it has errors
		incompatibleDevice,
		incompleteParameters,
        parameterSetNewer,
		ieBoardNotInitialized,
		incompatibleFirmwareType,

		invalidValue = 0x81000001u,			///< Invalid value
		invalidAction,						///< Invalid action
		invalidPlugIn,						///< Invalid plug in
		invalidArgument,					///< Invalid argument
		invalidCommand,						///< Invalid command
		invalidTicket,						///< Invalid ticket
		invalidHandle,						///< Invalid handle
		invalidParameter,					///< Invalid parameter
		invalidVersion,						///< Invalid version
		invalidMessage,						///< Invalid message
		invalidJob,							///< Invalid job
		invalidObject,						///< Invalid object
		invalidId,							///< Invalid id
		invalidType,						///< Invalid type
		invalidString,						///< Invalid string
		invalidData,						///< Invalid data
		invalidFile,						///< Invalid file
		invalidDevice,						///< Invalid device

		alreadyConnected	= 0x83000001u,	///< The device is already connected
		notConnected,						///< The device is not connected
		connectionLost,						///< The connection was lost
		connectionFailed,					///< Connecting to a device failed
		noHost,								///< Host not found
		noSocket,							///< Socket not available
		readDataFailed,						///< Reading data failed
		writeDataFailed,					///< Writing data failed
		jobFailed,							///< A job (procedure) failed
		disconnectFailed,					///< Disconnect failed
		deviceNotFound,						///< The device could not be found
		insufficientAccessRights,			///< Insufficient access rights. You may have to login to a certain VSE security level to be allowed to execute a certain function; see IVse::login().
		wrongPassword,						///< Wrong password given
		noDeviceDriver,						///< No device driver found
		reconnectAfterWriteIPFailed,		///< After writing an IP address, reconnection to the device failed
		deviceIsLocked,						///< The device is locked
		addressAlreadyInUse,				///< The given address is already in use (e.g. the requested UDP port is already in use)
		notValidForDevice,	                ///< The given element (e.g. a firmware file) is not valid for the device
		deviceTypeUnsupportedByXdat,		///< The current device type is not supported by Xdat; raw data or history from this device type cannot be written to Xdat

		openFileFailed = 0x84000001u,		///< A file could not be opened
		closeFileFailed,					///< Closing the file failed 
		readFromFileFailed,					///< Reading from file failed 
		writeToFileFailed,					///< Writing to file failed
		fileNotFound,						///< The given file could not be found
		deleteFileFailed,					///< Deleting a file failed
		renameFileFailed,					///< Renaming a file failed
		fileAlreadyExists,					///< A file with the given name already exists
		fileError,							///< Unspecified file operation error
		copyFileFailed,						///< Copying a file failed
		createDirectoryFailed,				///< Creating a directory failed
		directoryAlreadyExists,				///< A directory with the given name already exists
		directoryNotFound,					///< Directory not found
		deleteDirectoryFailed,				///< Deleting a directory failed
		importFileFailed,					///< Importing a file failed

#ifndef DOXYGEN_RUN
		maxError = 0x8FFFFFFFu,

		// --------- Warning codes 
		minWarning = 0x40000000u,
		maxWarning = 0x4FFFFFFFu,

		// --------- Informational codes 
		minInformational = 0x20000000u,
		maxInformational = 0x2FFFFFFFu,
#endif
	};

	/** Format definitions for the textual representation of a timestamp. */
	enum class TimestampFormat : uint8_t
	{
		milliseconds,	///< the timestamp value is represented in milliseconds since epoch (milliseconds since 1.1.1970)
		microseconds,	///< the timestamp value is represented in microseconds since epoch (microseconds since 1.1.1970)
		localSystem,	///< the timestamp value is represented according to the local system 
		en_shortYear,	///< the timestamp value is represented as done in English, with a shortened year (e.g. 01/31/98 10:17:59.244)
		en_longYear,	///< the timestamp value is represented as done in English, with a complete year (e.g. 01/31/1998 10:17:59.244)
		de_shortYear,	///< the timestamp value is represented as done in German, with a shortened year (e.g. 31.03.98 10:17:59,244)
		de_longYear		///< the timestamp value is represented as done in German, with a complete year (e.g. 31.03.1998 10:17:59,244)
	};

	/** The result of an operation within VSEUtilities. */
	struct Result
	{
		Result(): m_code(NotificationCode::ok) {}
		Result(NotificationCode code, const std::string& t = std::string()) :m_code(code), m_text(t) {}
		Result(const Result& other) = default;
#ifndef SWIG
		Result(Result&& other) : Result(other.m_code, other.m_text) {	other.m_code = NotificationCode::ok; other.m_text.clear();	}
		Result& operator=(const Result& other) = default;
		bool operator==(NotificationCode code) const { return m_code == code; }
		bool operator!=(NotificationCode code) const { return m_code != code; }
#endif

		bool isOk() const { return m_code == NotificationCode::ok; }
		bool isError() const { return m_code >= NotificationCode::minError && m_code <= NotificationCode::maxError; }
		bool isWarning() const { return m_code >= NotificationCode::minWarning && m_code <= NotificationCode::maxWarning; }
		bool isInformational() const { return m_code >= NotificationCode::minInformational && m_code <= NotificationCode::maxInformational; }

		/** The notification code. */
		NotificationCode code() const {	return m_code; }

		/** A human readable (ready for the UI) explanation for the error. May be empty. */
		const std::string& text() const { return m_text; }

	private:
		NotificationCode m_code;
		std::string m_text;
	};


	/** A function to receive internal logging messages.

		This function will be called while functions are executed. \a level defines which level the \a message belongs to.

		These four levels are defined:

		0: error \n
		1: warning \n
		2: informational \n
		3: debug

		The format of the messages can be modified by ICore::setTraceFormat().

		Trace messages are meant for internal logging. They are not intended to be shown to a normal user.

		The implementation has to be thread safe in case of async API usage. */
	typedef std::function<void(uint8_t level, const std::string& message)> TraceFunction;


	/** A function to receive internal logging messages.

		This function will be called while functions are executed.

		The format of the messages can be modified by ICore::setTraceFormat().

		Trace messages are meant for internal logging. They are not intended to be shown to a normal user.

		The implementation has to be thread safe in case of async API usage. */
	typedef std::function<void(const std::string& message)> TraceFunctionNoLevel;


	/** Repeatedly called while waiting for the command to finish. The implementation should return fast to keep the loop reactive. 
		The loop which repeatedly calls such a wait function is executed in the command caller's thread while the command 
		itself is executed in a parallel thread.

		This pseudo code shows the calling:

		\code

		Result runComand(WaitFunction waitFunction)
		{
			Command command;
			command.startInNewThread();

			while (!command.isFinished())
			{
				waitFunction();
			}

			return command.result();
		}

		\endcode

		*/
	typedef std::function<void()> WaitFunction;

	/** Implementation has to be thread safe in case of async API usage. */
	typedef std::function<void(int32_t id,const std::string& text)> NotificationFunction;


	/** By calling this function, progress is notified. \a value runs from 0 to 100 when the 
		amount of steps is known. In case the number of steps to be executed or the time 
		for a command to finish is not known, \a value is -1. 
		
		This progress function is called from the command caller's thread as long as
		nothing different is stated in the related method documentation.
	*/
	typedef std::function<void(int8_t value)> ProgressFunction;

	/** This defines an error function which is usually called in asynchronous method calls, where the error can't
		be delivered by returning it from a function. */
	typedef std::function<void(Result)> ErrorFunction;

#ifndef DOXYGEN_RUN
	/** Preliminary - internal - may be removed */
	class IWaiter
	{
	public:
		virtual ~IWaiter() = default;

		virtual void wait() = 0;
	};

	/** Preliminary - internal - may be removed */
	class ITraceListener
	{
	public:
		virtual ~ITraceListener() = default;

		virtual void trace(uint8_t level, const std::string& message) = 0;
	};

	/** Preliminary - internal - may be removed */
	class IProgressListener
	{
	public:
		virtual ~IProgressListener() = default;

		virtual void progress(int8_t value) = 0;
	};

	/** Preliminary - internal - may be removed */
	class IErrorListener
	{
	public:
		virtual ~IErrorListener() = default;

		virtual void error(const Result& result) = 0;
	};

#endif


	/** Possible file export formats */
	enum class FileFormat
	{
		Csv = 0,	///< Export data in CSV format
		Xdat,	///< Export data in XDat format
	};

	/** Type of VSE device */
	enum class DeviceType : std::uint8_t
	{
		VSE002 = 0,		///< Device is a VSE002
		VSE100 = 1,		///< Device is a VSE100
		VSE100e = 2,	///< Device is a VSE100e
		VSE150 = 3,		///< Device is a VSE150
		VSE151 = 4,		///< Device is a VSE151
		VSE152 = 5,		///< Device is a VSE152
		VSE153 = 6,		///< Device is a VSE153
		VSE154 = 7,		///< Device is a VSE154
		VSE003 = 8,		///< Device is a VSE003
		VSE101 = 9,		///< Device is a VSE101
		VSE903 = 10,	///< Device is a VSE903
		VSE901 = 11,	///< Device is a VSE901
		VSE950 = 12,	///< Device is a VSE950
		VSE951 = 13,	///< Device is a VSE951
		VSE952 = 14,	///< Device is a VSE952
		VSE953 = 15,	///< Device is a VSE953
		VSE954 = 16,	///< Device is a VSE954
        VYE004 = 17,	///< Device is a VYE004
        VYE113 = 18,	///< Device is a VYE113
        VYE114 = 19,	///< Device is a VYE114
        VYE115 = 20,	///< Device is a VYE115
        VYE116 = 21,	///< Device is a VYE116
        VYE007 = 22,	///< Device is a VYE007
        VYE117 = 23,	///< Device is a VYE117

		Unknown = 0xff	///< Device is unknown (e.g. if the type information is not available)
	};

	/** The type of firmware running on the device */
	enum class FirmwareType : std::uint8_t
	{
		Standard = 0,		///< Standard firmware
		AnReSa = 4,			///< AnReSa firmware
		Fieldbus = 6,		///< Firmware for fieldbus (Industrial Ethernet)
		Unknown = 0xff		///< Unknown firmware (e.g. if the type information is not available)
	};

	class IVse;
	class IHistoryReader;
	class IRawData;
	class IRawDataAnReSa;
	class IVseParameterReaderWriter;
	class IParametersAnReSa;
	class ISpectrum;
	class IDeviceScanner;

	/** The core interface to access any further interfaces of the \LIBRARY_TITLE.
	
		Use this interface as a starting point for any usage of \LIBRARY_TITLE.
	*/
	class ICore
	{
	public:
		/** The version of the API implemented in the used library. */
		virtual uint32_t apiVersion() const = 0;

		/** The version of the library implementation. */
		virtual uint32_t libraryVersion() const = 0;

		/** The build nr of the library implementation. */
		virtual uint32_t libraryBuildNr() const = 0;

		/** The version of the library implementation as a string. 
		
			If \a withBuildNr is false, then only the version is returned (e.g. "1.0.3"), 
			otherwise also the buildNr is included (e.g. "1.0.3.11429") */
		virtual std::string libraryVersionAsString(bool withBuildNr = true) const = 0;

		/** The version of the API implemented in the used library as a string. */
		virtual std::string apiVersionAsString() const = 0;

		/** Define which trace levels should be forwarded to the trace function defined by setTraceFunction(). */
		virtual void setTraceLevels(bool error, bool warning, bool information, bool debug) = 0;

		/** Define which trace levels should be forwarded to the trace function defined by setTraceFunction().
			-1: none \n
			0: error \n 
			1: errors, warnings \n
			2: errors, warnings, informational \n
			3: all \n
		 */
		virtual void setTraceLevel(int8_t maxLevelToTrace) = 0;

		/** Set a trace function which shall receive trace messages. 

			The format of the messages can be modified by setTraceFormat().
			
			Overhand a typed nullptr to clear the trace function:

			\code
			setTraceFunction((TraceFunction)nullptr);
			\endcode
		*/
		virtual void setTraceFunction(TraceFunction traceFunction) = 0;

		/** Set a trace function which shall receive trace messages. 
			
			This is an overloaded method to set a trace function which receives
			only the messages and not the level. This eases the use especially if
			a format has been set which already includes the level.

			The format of the messages can be modified by setTraceFormat().

			Overhand a typed nullptr to clear the trace function:

			\code
			setTraceFunction((TraceFunctionNoLevel)nullptr);
			\endcode
		*/
		virtual void setTraceFunction(TraceFunctionNoLevel traceFunction) = 0;

		/** Set the format of the trace messages delivered to the registered trace function.

			\a format can contain arbitrary strings and these placeholders:
			- \%T: the time of message issuing (HH:MM:SS.mmm)
			- \%D: the date of message issuing (YYYY-MM-DD)
			- \%L: the trace level as a three-character string (ERR, WRN, NFO, DBG)
			- \%M: the message itself

			Example:
			\code
			setTraceFormat("%L [%D %T]: %M");
			\endcode


			The default format (e.g. if this method is never called) contains only the message.

			If \a format is an empty string, the format is reset to default (only the message).
			*/
		virtual void setTraceFormat(const std::string& format) = 0;

		/** Enable or disable the queuing of trace messages. 
		
			If queuing is disabled, the trace messages will be sent directly from 
			any thread to the registered trace function. If queuing is enabled, the 
			trace function will only be called from the thread which was registering the
			trace function. This is important if you use \LIBRARY_TITLE in an environment which
			does not support multi-threading.
			
			Since with disabled queuing the trace function is called from different threads, your
			registered trace function is very likely to need thread safety. \LIBRARY_TITLE schedules the calls to
			the trace function, so no call to this method will overlap an unfinished call, but as soon as the message handling in 
			the registered trace function involves another thread on the user's side, thread safety is mandatory.

			The advantages of directly receiving the trace messages (disabled queuing) are:\n
			a) The point of time can be determined exactly within the registered trace function.\n
			b) More trace may be fetched even if a crash happens somewhere.

			With a queued tracing, the point of time of the callback is not exactly the point of time when the described action
			took place. With a queued tracing and if a crash happens, the crash could happen before
			the trace queue has been emptied and e.g. written to console or to a file completely, therefore trace messages may 
			be lost which may make it more difficult to find the crash.

			By default, tracing is done in a queued manner.
		*/
		virtual void enableTraceQueuing(bool enable) = 0;

#ifndef DOXYGEN_RUN
		/** Preliminary - internal - may be removed */
		virtual void setTraceListener(ITraceListener* traceListener) = 0;
#endif

		/** Sets a notification function for user interface message presentation. 
			This is different from Trace-functions: It is human readable and has an identification number.

			Use nullptr to clear. */
		virtual void setNotificationFunction(NotificationFunction fn) = 0;

		/** Translate a notification code to a human readable string. */
		virtual std::string notificationCodeToString(NotificationCode code) = 0;

		/** Create an instance of (an implementor of)  IVse. This never returns a nullptr. 
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			For usage examples and further information please see IVse::create() which uses this
			method. */
		virtual IVse* createVse() = 0;


		/** Create an instance of (an implementor of) IHistoryReader. This never returns a nullptr.
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			For usage examples and further information please see IHistoryReader::create() */
		virtual IHistoryReader* createVseHistoryReader() = 0;


		/** Create an instance of (an implementor of) IRawData. This never returns a nullptr.
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			\a fileFormat specifies the format of the data exported by the instance.

			For usage examples and further information please see IRawData::create() */
		virtual IRawData* createVseRawData(FileFormat fileFormat = FileFormat::Csv) = 0;

		/** Create an instance of (an implementor of) ISpectrum. This never returns a nullptr.
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			For usage examples and further information please see ISpectrum::create() */
		virtual ISpectrum* createSpectrum() = 0;

		/** Create an instance of (an implementor of) IRawDataAnReSa. This never returns a nullptr.
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			\a fileFormat specifies the format of the data exported by the instance.

			For usage examples and further information please see IRawDataAnReSa::create() */
		virtual IRawDataAnReSa* createVseRawDataAnReSa(FileFormat fileFormat = FileFormat::Csv) = 0;

		/** Create an instance of (an implementor of) IParametersAnReSa. This never returns a nullptr.
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			For usage examples and further information please see IParametersAnReSa::create() */
		virtual IParametersAnReSa* createParametersAnReSa() = 0;

		/** Create an instance of (an implementor of) IDeviceScanner. This never returns a nullptr.
			Handling the lifetime of the returned pointer is in the responsibility of the caller.

			For usage examples and further information please see IDeviceScanner::create().*/
		virtual IDeviceScanner* createDeviceScanner() = 0;


	public:

		/** This utility method looks for all subnets available on the computer and returns
			all their broadcast addresses. The result of this method can be used
			for example as an argument for IDeviceScanner::scan() or for the IVse::connect(). 	*/
		virtual std::vector<std::string> subnetBroadcastAddresses() const = 0;

	public:
		/** Get a pointer to the singleton instance of ICore. 

			If the instance is not available, the error will be delivered in \a pResult. If no
			detailed error handling is needed, you may omit to provide a \a pResult pointer and instead only
			check for the returned pointer to be not nullptr. 

			A different approach is to call checkInstanceValidity() before any call to instance(), then there 
			is no need to check for pResult any more (see checkInstanceValidity() for details).

			\sa checkInstanceValidity()
		*/
		static ICore* instance(Result* pResult = nullptr)
		{
			typedef ICore* (*GetVSEUtilitiesAPI) (uint32_t);

			const auto setResult = [&](Result r) { if (pResult != nullptr) { *pResult = r; }};

			try
			{
#if defined VSEUTILITIES_API_OS_WIN

				//const HMODULE hVSEUtilitiesLibrary = ::LoadLibraryA("vseUtilities.dll");
                const HMODULE hVSEUtilitiesLibrary = ::LoadLibraryA("C:\\Users\\Administrator\\Desktop\\liveview\\vseUtilities.dll");

				if (hVSEUtilitiesLibrary == nullptr)
				{
                    setResult(Result(NotificationCode::loadLibraryFailed, "Yes, Loading the dynamic library failed"));
					return nullptr;
				}
																								  
				const GetVSEUtilitiesAPI f = reinterpret_cast<GetVSEUtilitiesAPI>(::GetProcAddress(hVSEUtilitiesLibrary, "GetVSEUtilitiesAPI"));
				if (f == nullptr)
				{
					setResult(Result(NotificationCode::libraryGetProcAddressFailed, "Resolving the entrance function failed"));
					return nullptr;
				}

#elif defined VSEUTILITIES_API_OS_LINUX

				auto hVSEUtilitiesLibrary = dlopen("libVSEUtilities.so", RTLD_LAZY);
				if (hVSEUtilitiesLibrary == nullptr)
				{
                    setResult(Result(NotificationCode::loadLibraryFailed,"If you Loading the dynamic library failed - "+std::string(dlerror())));
					return nullptr;
				}

				GetVSEUtilitiesAPI f = (GetVSEUtilitiesAPI)dlsym(hVSEUtilitiesLibrary, "GetVSEUtilitiesAPI");
				if (f == nullptr)
				{
					setResult(Result(NotificationCode::libraryGetProcAddressFailed, "Resolving the entrance function failed - " + std::string(dlerror())));
					return nullptr;
				}

#endif

				ICore* pICore = f(VSE_UTILITIES_API_VERSION);

				if (pICore == nullptr)
				{
					setResult(Result(NotificationCode::unsupportedApiVersion,"The requested API version is not supported"));
					return nullptr;
				}

				setResult(NotificationCode::ok);

				return pICore;
			}
			catch (...)
			{
				setResult(Result(NotificationCode::internalError,"Unspecified internal error"));
				return nullptr;
			}

		}

#ifndef SWIG
		/** Check the validity of ICore::instance().
			
			This method checks the availability of the library, the entry points of the library
			and the correct API version. So if it succeeds once, it will always succeed . 
			Therefore it is sufficient to check for the instance validity only once before all 
			other calls to ICore::instance().

			\sa instance()
		*/
		static Result checkInstanceValidity()
		{
			Result r(NotificationCode::ok);
			instance(&r);
			return r;
		}
#endif


	protected:
		virtual ~ICore() = default;
	}; // ICore

	/** Parameters that store a CSV file layout. */
	struct CsvParameters
	{

		CsvParameters() = default;

		CsvParameters(const std::string& columnSeparator, const std::string& decimalPoint, const TimestampFormat timestampFormat, const bool flagsAsHumanReadableText=false, const std::string& headerContent = std::string())
			: columnSeparator(columnSeparator),
			decimalPoint(decimalPoint),
			timestampFormat(timestampFormat),
			flagsAsHumanReadableText(flagsAsHumanReadableText),
			headerContent(headerContent)
		{}

		/** Column separator.
			The default column separator is a semicolon (';'). */
		std::string columnSeparator = ";";

		/** Decimal point.
			The default decimal point is a dot ('.'). */
		std::string decimalPoint = ".";

		/** Timestamp format.
			The default format is TimestampFormat::milliseconds. */
		TimestampFormat timestampFormat = TimestampFormat::milliseconds;

		/** Defines whether flags will be written as numbers or as human readable text.
		The default is false, i.e. "as numbers" */
		bool flagsAsHumanReadableText = false;

		/** Arbitrary header for the generated CSV file.
			It can contain any number of columns or lines - no checking
			or reformatting of the given content is done at all. */
		std::string headerContent;
	};


	/** This structure is used to to hold an Xdat file metadata.
		For information about the fields, check ifm::xdat::FileInfo documentation. */
	struct XdatParameters
	{
		XdatParameters() = default;

		XdatParameters(const std::string& name, const std::string& appName, const std::string& companyName, const std::string& comment = std::string())
			: name(name),
			appName(appName),
			companyName(companyName),
			comment(comment)
		{}

		/** File display name. Not to be mistaken with the actual file name (on the file system). */
		std::string name = "Xdat file";

		/** The application which handles the Xdat file. */
		std::string appName;

		/** Describes the OEM which created the application (that handles the Xdat file). */
		std::string companyName;

		/** Any additional info users might find appropriate. */
		std::string comment;
	};

	/** Constant used to signal stream (endless) monitoring mode. */
	static constexpr std::uint64_t UnlimitedSamples = 0;

}


#endif // _VSEUtilities_API_Core_h_

