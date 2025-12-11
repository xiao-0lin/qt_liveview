/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read
the documentation in a very much neater way (linked with examples,
explanations and more) it is *highly recommended* to open VSEUtilities.chm
which can be found in the documentation folder of VSEUtilities.

------------------------------------------------------------------------------*/




/* $Id: VSEUtilities_API_HistoryReader.h 2765 2024-04-25 06:53:47Z deexbrad $
 * ----------------------------------------------------------------------------
 *
 * PROJECT: 	VSE Utilities Library
 *
 * COMPONENT:	vseUtilities
 *
 * REVISION:	$Revision: 2765 $ 	$Author: deexbrad $
 *				$Date: 2024-04-25 08:53:47 +0200 (Thu, 25 Apr 2024) $
 *
 * ----------------------------------------------------------------------------
 *				(c) 2020 ifm electronic gmbh - All rights reserved.
 * ----------------------------------------------------------------------------
 */

#ifndef _VSEUTILITIES_API_HISTORYREADER_H_
#define _VSEUTILITIES_API_HISTORYREADER_H_


#ifndef _VSEUTILITIES_API_CORE_H_
#include "VSEUtilities_API_Core.h"
#endif


namespace vseUtilities
{
	/** Interface for reading out the history data of a VSE device and store it in 
		a CSV (comma-separated values) or an xdat file.

		Create an instance of (an implementor of) IHistoryReader by calling the static method create().

		Execute the history read out by calling one of the read() methods and evaluate the
		returned result to handle errors.

		The write the content to the desired file format.

		Example for a very simple and basic usage:

		\code{.cpp}

		#include <VSEUtilities_API.h>

		void read()
		{
			auto pReader = vseUtilities::IHistoryReader::create();
			
			pReader->read("192.168.0.1");
			pReader->writeToCsvFile("My\\Folder\\history.csv");
			
			// (result evaluation omitted)

			delete pReader;
		}

		\endcode
	

	*/
	class IHistoryReader
	{
	public:
		virtual ~IHistoryReader() = default;

		
		/** Create an instance of a history reader.
			Handling the lifetime of this pointer is in the responsibility of the caller.
			
			To safely delete the returned pointer (e.g. when exiting a method via multiple
			return statements), think about using a std::unique_ptr<> for automatic deletion 
			like in the following example:

			\code
			using namespace std;
			using namespace vseUtilities;

			unique_ptr<IHistoryReader> pReader(IHistoryReader::create());

			\endcode
			
			*/
		static IHistoryReader* create()
		{
			if (ICore::instance() != nullptr)
			{
				return ICore::instance()->createVseHistoryReader();
			}

			return nullptr;
		}

		/** Define a progress function which shall be called for progress notifications. 
			The progress notified within this class is related to methods of this class.
			Do not use e.g. the progress notification of IVse to get progress indication
			for history readout.

			Please read the ProgressFunction documentation for further information.*/
		virtual void setProgressFunction(ProgressFunction progressFunction) = 0;

		/** Cancel the reading. */
		virtual void cancel() = 0;

		/** Read the history data from a VSE device and store it internally for later writing to a file.

			The device is defined by \a ipAddress and \a ipPort. \a ipAddress can be a string with the real address (e.g. '192.168.0.1')
			or can contain the host name of the VSE device.
			
			This method won't return until the history has been read out. If other things should still be done while waiting
			for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly while processing the history read out. Please read the WaitFunction documentation for further information.

			Note that reading out the history is done in VSE security level 0 (not logged in to the VSE device). If the access rights
			do not permit reading out the history, then this method will fail. To read out the history of such a secured VSE device,
			please use the overloaded version of read with an already connected and logged in IVse instance. 
			
			\sa writeToCsvFile
			\sa writeToXdatFile
			*/
		virtual Result read(const std::string& ipAddress, std::int16_t ipPort = 3321, WaitFunction waitFunction = nullptr) = 0;

		/** Read the history data from a VSE device and store it internally for later writing to a file.

			This is an overloaded method. \a pVSE must be a valid and already prepared IVse instance from which the history should be read. No additional
			connecting or log-in is done. 
			
            \sa writeToCsvFile
            \sa writeToXdatFile
			*/
		virtual Result read(IVse* pVse, WaitFunction waitFunction = nullptr) = 0;

		/** Write the history to a CSV file. The history has to be read from the device in a prior call to read(). History data are then saved in the 
			HistoryReader instance and are available until the instance is deleted.
			
			The resulting CSV file will be UTF8-encoded, with BOM (ByteOrderMark; bytes at the beginning of a file to define its encoding).

			\a filePath is the destination file path (folder and filename). Please note that the \a filePath should contain the extension of the file (".csv").
			No file extension will be automatically appended to \a filePath. If no folder is given, the file will be stored in the current working directory.
			
			Fine tune the contents according to your needs with \a columnSeparator, \a decimalPoint, \a timestampFormat and \a flagsAsHumanReadableText.

			With \a headerContent an arbitrary header can be written to the file before the generated CSV file content. \a headerContent 
			can contain any number of columns or lines - no checking or reformatting of the given content is done at all. */
		virtual Result writeToCsvFile(const std::string& filePath, const std::string& columnSeparator = ";", const std::string& decimalPoint=".", TimestampFormat timestampFormat= TimestampFormat::milliseconds, bool flagsAsHumanReadableText = false, const std::string& headerContent = std::string()) const = 0;

		/** Write the history to a CSV file. The history has to be read from the device in a prior call to read(). History data are then saved in the
			HistoryReader instance and are available until the instance is deleted.

			This is an overload to the function above which takes the CSV parameters in a structure */
		virtual Result writeToCsvFile(const std::string& filePath, const CsvParameters& parameters) const = 0;

		/** Write the history to a Xdat file. The history has to be read from the device in a prior call to read(). History data are then saved in the
			HistoryReader instance and are available until the instance is deleted.


			\a filePath is the destination file path (folder and filename). Please note that the \a filePath should contain the extension of the file (".csv").
			No file extension will be automatically appended to \a filePath. If no folder is given, the file will be stored in the current working directory.

			\a parameters specify the metadata for the Xdat file.

			*/
		virtual Result writeToXdatFile(const std::string& filePath, const XdatParameters &parameters) const = 0;

#ifndef DOXYGEN_RUN
		/** All following are preliminary - internal - may be removed */
		virtual Result read(const std::string& ipAddress, std::int16_t ipPort, IWaiter* pWaiter) = 0;
		virtual Result read(IVse* pVse, IWaiter* pWaiter) = 0;
		virtual void setProgressListener(IProgressListener* pProgressListener) = 0;
#endif
	};
}



#endif // _VSEUTILITIES_API_HISTORYREADER_H_

