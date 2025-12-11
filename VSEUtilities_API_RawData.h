/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read
the documentation in a very much neater way (linked with examples,
explanations and more) it is *highly recommended* to open VSEUtilities.chm
which can be found in the documentation folder of VSEUtilities.

------------------------------------------------------------------------------*/




/* $Id: VSEUtilities_API_RawData.h 2765 2024-04-25 06:53:47Z deexbrad $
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

#ifndef _VSEUTILITIES_API_RAWDATA_H_
#define _VSEUTILITIES_API_RAWDATA_H_


#ifndef _VSEUTILITIES_API_CORE_H_
#include "VSEUtilities_API_Core.h"
#endif


namespace vseUtilities
{
	#ifndef DOXYGEN_RUN
		/** Preliminary - internal - may be removed */
		class IRawDataListener
		{
		public:
			virtual ~IRawDataListener() = default;

			virtual void onRawData(int64_t timestamp, float value) = 0;
		};
	#endif


	/** Interface for reading out raw data of a VSE device and store it in 
		a CSV (comma-separated values) file.

		Create an instance of (an implementor of) IRawData by calling the static method create().

		Define the output content by calling setCSVParameters() according to your 
		needs (all CSV parameters have reasonable default values, so calling might not be necessary).

		Start the raw data recording by calling either the synchronous start() method or 
		by calling the asynchronous start() method. Evaluate the
		returned results to handle errors.

		If applicable, call stop() to finish the recording. Recording is also finished when 
		the instance is deleted.

		The current state of the recording can be queried by numReceivedSamples() and isStarted().

		The generated CSV file will contain lines with this content:
		\code{.unparsed}

		<arbitrary multi-line header content defined by setCSVParameters()>
		<timestamp> <columnSeparator> <value> <columnSeparator> <newline>
		<timestamp> <columnSeparator> <value> <columnSeparator> <newline>
		<timestamp> <columnSeparator> <value> <columnSeparator> <newline>
		<timestamp> <columnSeparator> <value> <columnSeparator> <newline>
		...
		<timestamp> <columnSeparator> <value> <columnSeparator> <newline>

		\endcode

		Example for a very simple and basic usage:

		\code

		#include <VSEUtilities_API.h>

		using namespace std;
		using namespace vseUtilities;

		void start()
		{
			// Any result evaluation omitted for simplicity

			unique_ptr<IVse> pVse(IVse::create());
			if (pVse && pVSE->connect("192.168.0.1", 3321, true).isOk())
			{
				unique_ptr<IRawData> pReader(IRawData::create());
				pReader->start(pVSE, 1, 50000, "My\\Folder\\rawData.csv", 100000);
			}
		}

		\endcode

		A more elaborated example for an asynchronous recording. Please note that this is not a code complete 
		example, only a kind of a blue print. Furthermore, many result evaluations are omitted for simplicity.

		\code

		#include <VSEUtilities_API.h>

		using namespace std;
		using namespace vseUtilities;


		unique_ptr<IVse> pVse;
		unique_ptr<IRawData> pReader;
		atomic_bool errorOccurred = false;

		void processUIEvents()
		{
			// process UI events to keep the UI responsive
		}

		void printError(Result result)
		{
			// show the error on the UI
		}


		void onError(Result result)
		{
			errorOccurred = true;
			printError(result);
		}

		void startRecording()
		{
			pVse.reset(IVse::create());
			if (pVse && pVSE->connect("192.168.0.1", 3321, true).isOk())
			{
				pReader.reset(IRawData::create());
				auto res = pReader->start(pVse, 1, 50000, "My\\Folder\\rawData.csv", onError, processUIEvents);
				errorOccurred = !res.isOk();
			}
			else
			{
				errorOccurred = true;
			}
		}

		void onStopButtonClicked()
		{
			if (pReader)
			{
				pReader->stop();
			}
		}

		void main()
		{
			startRecording();

			while (!errorOccurred && pReader->numReceivedSamples() < 10000000 && pReader->isStarted())
			{
				processUIEvents();
			}
		}

		\endcode

		\sa Example \ref example_RawData_Recorder_QtGUI
		\sa Example \ref example_RawData_LiveView_QtGUI


	*/
	class IRawData
	{
	public:

		/** The method signature of a raw data callback function. 
		
			The timestamp is returned as UTC, in microseconds since the Epoch (similar as std::time_t, which is seconds since the Epoch as UTC).

			Please note that implementations of this callback function should return as fast as possible (e.g. cache the values and return, then use
			them in a different thread), to avoid any data loss or queue overflow in the lower layers.
			*/
		typedef std::function<void(std::int64_t timestamp, float value)> RawDataFunction;

		virtual ~IRawData() = default;

		/** Create an instance of a raw data reader.

			Handling the lifetime of this pointer is in the responsibility of the caller.

			Use \a fileFormat to define the format that data will be exported as.

			Returns a nullptr if the library could not be loaded.
			
			To safely delete the returned pointer (e.g. when exiting a method via multiple
			return statements), think about using a std::unique_ptr<> for automatic deletion 
			like in the following example:

			\code

			#include <VSEUtilities_API.h>

			using namespace std;
			using namespace vseUtilities;

			unique_ptr<IRawData> pReader(IRawData::create());

			\endcode
			
			For a detailed error handling, you may check the validity of ICore::instance() before calling this method:

			\code
			#include <VSEUtilities_API.h>

			using namespace std;
			using namespace vseUtilities;

			Result res = ICore::checkInstanceValidity();
			if (!res.isOk())
			{
				// evaluate the error here
			}

			unique_ptr<IRawData> pReader(IRawData::create());

			\endcode

			*/
		static IRawData* create(FileFormat fileFormat = FileFormat::Csv)
		{
			if (ICore::instance() != nullptr)
			{
				return ICore::instance()->createVseRawData(fileFormat);
			}

			return nullptr;
		}

		/** Sets the layout of the CSV file.

			Different characteristics of the CSV file are controlled by \a parameters.

			This method has to be called before starting any recording.
			*/
		virtual void setCSVParameters(const CsvParameters& parameters) = 0;

		/** Sets the Xdat file metadata.

			\a parameters fields are used to hold the metadata for the Xdat file.

			This method has to be called before starting any recording.
				
			*/
		virtual void setXDatParameters(const XdatParameters& parameters) = 0;

		/** Starts raw data monitoring and continues until \a numSamples data points have been recorded or stop() is called.

			This method (in contrast to the other start() method) waits for the raw data recording to be finished.

			\a pVSE must be a valid and already prepared IVse instance from which the raw data should be read. No additional
			connecting or log-in is done.

			\a sensor is the number of the sensor whose raw data shall be recorded. Valid numbers are 1..4. The raw data resolution is 
			\a sampleRate (samples per seconds). Valid values for \a sampleRate are 100000/x, with x [1..100]. Depending on the sampling 
			rate you should be aware of sampling artifacts like aliasing - please read the VSE manuals for details.

			\a filePath is the destination file path (folder and filename). The extension of the file should be explicitly
			indicated in the filename, for instance ".csv". The contents of the file are controlled by setCSVParameters() and setXDatParameters().
			The type of the written file is defined already when creating the IRawData instance (see ICore::createVseRawData()).


			\a numSamples is the number of data points that shall be recorded. 
			If \a numSamples is set to '0' the recording will continue until stop() is called or a file limitation has been reached. 
			Please note that memory and disk space limitations must be considered.

			This method returns not until the specified number of samples has been recorded, stop() has been called, a file limitation has been 
			reached or an error occurs (e.g. file system full).

			Note that the raw data transmitting is done by UDP or TCP according to the useUdpMonitoring parameter given in IVse::connect().

			If other things should still be done while waiting for this method to 
			return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly while recording the raw data. Please read the WaitFunction documentation for further information.

			After this method returned, the VSE mode will be changed to SUPERVISE.

			\sa IVse::connect()
			\sa stop()
			\sa start()
			\sa setCSVParameters()
			\sa setXDatParameters()
		 */
		virtual Result start(IVse* pVse, 
			std::uint8_t sensor, 
			std::uint32_t sampleRate, 
			const std::string& filepath, 
			std::uint64_t numSamples,  
			WaitFunction waitFunction = nullptr) = 0;


		/** Starts raw data monitoring and continues until stop() is called.

			This method (in contrast to the other start() method) returns after the raw data recording has been initiated - it does 
			not wait until the recording itself has been finished.

			\a pVSE must be a valid and already prepared IVse instance from which the raw data should be read. No additional
			connecting or log-in is done.

			\a sensor is the number of the sensor whose raw data shall be recorded. Valid numbers are 1..4. The raw data resolution is 
			\a sampleRate (samples per seconds). Valid values for \a sampleRate are 100000/x, with x [1..100]. Depending on the sampling 
			rate you should be aware of sampling artifacts like aliasing - please read the VSE manuals for details.

			\a filePath is the destination file path (folder and filename).  Please note that the \a filePath should contain the extension of the file (e.g: ".csv").
            No file extension will be automatically appended to \a filePath. The contents of the file are controlled by setCSVParameters() and setXDatParameters().
            The type of the written file is defined already when creating the IRawData instance (see ICore::createVseRawData()). 

            The first time stamp will be calculated by reading the system time. The resolution of the system time "1 second", therefore the
            first time stamp will always have zero milliseconds and zero microseconds (e.g. 10:00:13.000.000). So if you analyze the
            start time of recordings, take this resolution into account. For example it can happen that a recording stops at
            10:00:15.600.920 and the next recording starts immediately, which will lead to a first time stamp of
            10:00:15.000.000 (calculated from system time 10:00:15). This looks like a "jump back" in time (or overlapping
            recordings), but it happens due to the limited system time resolution.

			This method returns when the raw data monitoring has been set up. The recording is then running in the background until stop() 
			has been called, or a file limitation has been reached or an error occurs (e.g. file system full).

			If errors occur while the recording takes place (e.g. disc full, connection lost...), then the given \a errorListener is called with
			an according error. Please make sure the given error listener is valid throughout the recording time. 
			Overhanding a nullptr is valid if no information about errors are wanted.
			
			\b Important: Since the recording is running in its own thread, the \a errorListener will be called **from a different thread**. So please 
			make sure all code inside the given error listener is **thread safe**!

			Note that the raw data transmitting is done by UDP or TCP according to the *useUdpMonitoring* parameter given in IVse::connect().

			If other things should still be done while waiting for this method to 
			return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly while recording the raw data. Please read the WaitFunction documentation for further information.


			\sa IVse::connect()
			\sa start()
			\sa stop()
		 */
		virtual Result start(IVse* pVse, 
			std::uint8_t sensor, 
			std::uint32_t sampleRate, 
			const std::string& filepath, 
			ErrorFunction errorListener,
			WaitFunction waitFunction = nullptr) = 0;


		/** Starts raw data monitoring and continues until stop() is called. 
		
		    By calling this method, the raw data is **not** written into a file, but **only returned by calling** 
			the \a rawDataListener callback function.

			This method returns after the monitoring has been initiated.

			\a pVSE must be a valid and already prepared IVse instance from which the spectrum should be read. No additional
			connecting or log-in is done.

			\a sensor is the number of the sensor whose raw data shall be recorded. Valid numbers are 1..4. The raw data resolution is
			\a sampleRate (samples per seconds). Valid values for \a sampleRate are 100000/x, with x [1..100]. Depending on the sampling
			rate you should be aware of sampling artifacts like aliasing - please read the VSE manuals for details.


			\a rawDataListener is a callback function which is called for every available sensor value.
			\b Important: Since the monitoring is running in its own thread, the \a rawDataListener will be called **from a different thread**. So please
			make sure all code inside the given listener is **thread safe**! Please also read the RawDataFunction documentation for further information.

            The first time stamp will be calculated by reading the system time. The resolution of the system time "1 second", therefore the
            first time stamp will always have zero milliseconds and zero microseconds (e.g. 10:00:13.000.000). So if you analyze the
            start time of recordings, take this resolution into account. For example it can happen that a recording stops at
            10:00:15.600.920 and the next recording starts immediately, which will lead to a first time stamp of
            10:00:15.000.000 (calculated from system time 10:00:15). This looks like a "jump back" in time (or overlapping
            recordings), but it happens due to the limited system time resolution.
		

			If errors occur while the monitoring takes place (e.g. an exception in the callback function), then the given \a errorListener is called with
			an according error. Please make sure the given error listener is valid throughout the recording time. 
			Overhanding a nullptr is valid if no information about errors are wanted.
			
			\b Important: Since the monitoring is running in its own thread, the \a errorListener will be called **from a different thread**. So please 
			make sure all code inside the given error listener is **thread safe**!

			Note that the raw data transmitting is done by UDP or TCP according to the *useUdpMonitoring* parameter given in IVse::connect(). Please note 
			that on some systems the UDP settings may be more restricted. So if no raw data is delivered (rawDataListener is not called), please try 
			to use TCP (has to be defined in IVse::connect()).

			If other things should still be done while waiting for this method to 
			return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly. Please read the WaitFunction documentation for further information.


			\sa IVse::connect()
			\sa start()
			\sa stop()
		 */
		virtual Result start(IVse* pVse, std::uint8_t sensor, std::uint32_t sampleRate, RawDataFunction rawDataListener, ErrorFunction errorListener = nullptr,	WaitFunction waitFunction = nullptr) = 0;



		/** Returns the number of samples received so far. After a call to stop() this number stays available until another call to any of the start methods.
			Calling a start method resets the number to zero. */
		virtual std::uint64_t numReceivedSamples() const = 0;


		/** Returns whether raw data monitoring has been started (both synchronous and asynchronous). */
		virtual bool isStarted() const = 0;


		/** Stops the raw data monitoring. Changes VSE to mode SUPERVISE. 
			Has no effect if no raw data monitoring actually takes place. 		
			
			If other things should still be done while waiting for this method to
			return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly while recording the raw data. Please read the WaitFunction documentation for further information.

			*/
		virtual Result stop(WaitFunction waitFunction = nullptr) = 0;


		/** Returns the file format used by this instance to output data. */
		virtual FileFormat fileFormat() const = 0;

#ifndef DOXYGEN_RUN
		/** All following are preliminary - internal - may be removed */
		virtual Result start(IVse* pVse, std::uint8_t sensor, std::uint32_t sampleRate, const std::string& filepath, std::uint64_t numSamples, IWaiter* pWaiter) = 0;
		virtual Result start(IVse* pVse, std::uint8_t sensor, std::uint32_t sampleRate, const std::string& filepath, IErrorListener* pErrorListener, IWaiter* pWaiter) = 0;
		virtual Result start(IVse* pVse, std::uint8_t sensor, std::uint32_t sampleRate, IRawDataListener* pRawDataListener, IErrorListener* pErrorListener, IWaiter* pWaiter) = 0;
		virtual Result stop(IWaiter* pWaiter) = 0;
#endif

	};
}



#endif // _VSEUTILITIES_API_RAWDATA_H_

