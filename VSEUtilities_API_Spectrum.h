/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read
the documentation in a very much neater way (linked with examples,
explanations and more) it is *highly recommended* to open VSEUtilities.chm
which can be found in the documentation folder of VSEUtilities.

------------------------------------------------------------------------------*/



/* $Id: VSEUtilities_API_Spectrum.h 2339 2020-10-26 08:31:34Z deexpuch $
 * ----------------------------------------------------------------------------
 *
 * PROJECT: 	i-for-T Configuration Platform
 *
 * COMPONENT:	vseUtilities
 *
 * REVISION:	$Revision: 2339 $ 	$Author: deexpuch $
 *				$Date: 2020-10-26 09:31:34 +0100 (Mon, 26 Oct 2020) $
 *
 * ----------------------------------------------------------------------------
 *				(c) 2020 ifm electronic gmbh - All rights reserved.
 * ----------------------------------------------------------------------------
 */

#ifndef _VSEUTILITIES_API_SPECTRUM_H_
#define _VSEUTILITIES_API_SPECTRUM_H_


#ifndef _VSEUTILITIES_API_CORE_H_
#include "VSEUtilities_API_Core.h"
#endif


namespace vseUtilities
{
	#ifndef DOXYGEN_RUN
		/** Preliminary - internal - may be removed */
		class ISpectrumListener
		{
		public:
			virtual ~ISpectrumListener() = default;

			virtual void onSpectrum(float startFrequency, float deltaFrequency, const std::vector<float>& data) = 0;
		};
	#endif

	/** Interface for monitoring the spectrum of a VSE device.

		Create an instance of (an implementor of) ISpectrum by calling the static method create().

		Start the monitoring by calling the start() method. Evaluate the
		returned results to handle errors.

		Call stop() to finish the monitoring.

		The current state of the monitoring can be queried by numReceivedSamples() and isStarted().

		Example for a very simple and basic usage:

		\code

		#include <VSEUtilities_API.h>

		using namespace std;
		using namespace vseUtilities;

		// This method is the callback for each received spectrum
		void spectrumListener(float startFrequency, float deltaFrequency, const float* pData, std::uint16_t size)
		{
			// do something with the data
		}


		void start()
		{
			// Any result evaluation omitted for simplicity

			unique_ptr<IVse> pVse(IVse::create());
			if (pVse && pVSE->connect("192.168.0.1", 3321, true).isOk())
			{
				unique_ptr<ISpectrum> pSpectrum(ISpectrum::create());
				pSpectrum->start(pVSE.get(), 1, spectrumListener);

				// wait for received data, timeout, key press or whatsoever

				pSpectrum->stop();
			}
		}

		\endcode

		\sa Example \ref example_Spectrum_Console
		\sa Example \ref example_Spectrum_LiveView_QtGUI

	*/
	class ISpectrum
	{
	public:
		/** The available frequency resolutions of spectrum measurement */
		enum class FrequencyResolution
		{
			fr_24_414_Hz,	///< Frequency resolution is 24.414 Hz
			fr_12_207_Hz,	///< Frequency resolution is 12.207 Hz
			fr_6_104_Hz,	///< Frequency resolution is 6.104 Hz
			fr_3_052_Hz,	///< Frequency resolution is 3.052 Hz
			fr_1_526_Hz,	///< Frequency resolution is 1.526 Hz
			fr_0_763_Hz,	///< Frequency resolution is 0.763 Hz
			fr_0_381_Hz,	///< Frequency resolution is 0.381 Hz
			fr_0_254_Hz,	///< Frequency resolution is 0.254 Hz
			fr_0_191_Hz		///< Frequency resolution is 0.191 Hz
		};

		/** The modes for the FFT calculation */
		enum class FftMode
		{
			FFT,	///< Normal FFT
			HFFT	///< Enveloped FFT (Hüllkurven-FFT)
		};


		/** The method signature of a spectrum callback function. */
		typedef std::function<void(float startFrequency, float deltaFrequency, const float* pData, std::uint16_t size)> SpectrumFunction;

		virtual ~ISpectrum() = default;

		/** Create an instance of a spectrum monitor.

			Handling the lifetime of this pointer is in the responsibility of the caller.

			Returns a nullptr if the library could not be loaded.
			
			To safely delete the returned pointer (e.g. when exiting a method via multiple
			return statements), think about using a std::unique_ptr<> for automatic deletion 
			like in the following example:

			\code

			#include <VSEUtilities_API.h>

			using namespace std;
			using namespace vseUtilities;

			unique_ptr<ISpectrum> pSpectrum(ISpectrum::create());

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

			unique_ptr<ISpectrum> pSpectrum(ISpectrum::create());

			\endcode

			*/
		static ISpectrum* create()
		{
			if (ICore::instance() != nullptr)
			{
				return ICore::instance()->createSpectrum();
			}

			return nullptr;
		}

		/** Set a FIR filter to be applied on the spectrum. The FIR filter can have at maximum 111 coefficients.
			If this method is called before start(), the FIR is stored and set when start() takes place.
			If start() has already been called, the filter is applied while the monitoring is running.
			
			\a waitFunction is only relevant if the monitoring is already running. */
		virtual Result setFirFilter(const std::vector<std::int16_t>& filterCoefficients, WaitFunction waitFunction = nullptr) = 0;

		/** Set the frequency resolution of the spectrum. 

			The default after creating an ISpectrum instance is fr_24_414_Hz (24.414 Hz).

			If this method is called before start(), the new value is stored and set when start() takes place.
			If start() has already been called, the monitoring is stopped and restarted with the new value.

			\a waitFunction is only relevant if the monitoring is already running. */
		virtual Result setFrequencyResolution(FrequencyResolution resolution, WaitFunction waitFunction = nullptr) = 0;

		/** Set the start frequency (minimum frequency) of the spectrum. 

			The default after creating an ISpectrum instance is 0 Hz. Please note that the effective start frequency is the next
			smaller multiple of the selected frequency resolution. E.g. if resolution is 24.414 Hz and the start frequency is set to
			60 Hz, then the effective start frequency is 48.828 Hz (2 * 24.414).

			If this method is called before start(), the new value is stored and set when start() takes place.
			If start() has already been called, the monitoring is stopped and restarted with the new value.
			
			\a waitFunction is only relevant if the monitoring is already running. */
		virtual Result setStartFrequency(float startFrequency, WaitFunction waitFunction = nullptr) = 0;

		/** Set the FFT type of the spectrum. 

			The default after creating an ISpectrum instance is FFT.

			If this method is called before start(), the new value is stored and set when start() takes place.
			If start() has already been called, the monitoring is stopped and restarted with the new value.
			
			\a waitFunction is only relevant if the monitoring is already running. */
		virtual Result setFftMode(FftMode fftMode, WaitFunction waitFunction = nullptr) = 0;

		/** Set the integration stage of the spectrum. Valid values for \a numOfIntegrations 
			can be 0, 1 or 2. 

			The default after creating an ISpectrum instance is 0.

			If this method is called before start(), the new value is stored and set when start() takes place.
			If start() has already been called, the monitoring is stopped and restarted with the new value.
			
			\a waitFunction is only relevant if the monitoring is already running. */
		virtual Result setIntegration(std::uint8_t numOfIntegrations, WaitFunction waitFunction = nullptr) = 0;


		/** The frequency resolution in Hertz of the given resolution enum value. Use this to programatically get the
			Hz value of the enum. */
		virtual float frequencyResolution(FrequencyResolution resolution) const = 0;

		/** Returns the bandwidth which results from the given frequency resolution. */
		virtual float bandWidth(FrequencyResolution resolution) const = 0;

		/** Starts spectrum monitoring.

			This method returns after the monitoring has been initiated.

			\a pVSE must be a valid and already prepared IVse instance from which the spectrum should be read. No additional
			connecting or log-in is done.

			\a sensor is the number of the sensor whose spectrum shall be monitored. Valid numbers are 1..4. 

			\a spectrumListener is a callback function which is called every time a spectrum arrives.
			\b Important: Since the monitoring is running in its own thread, the \a spectrumListener will be called **from a different thread**. So please
			make sure all code inside the given listener is **thread safe**!

		

			If errors occur while the monitoring takes place (e.g. an exception in the callback function), then the given \a errorListener is called with
			an according error. Please make sure the given error listener is valid throughout the recording time. 
			Overhanding a nullptr is valid if no information about errors are wanted.
			
			\b Important: Since the monitoring is running in its own thread, the \a errorListener will be called **from a different thread**. So please 
			make sure all code inside the given error listener is **thread safe**!

			Note that the raw data transmitting is done by UDP or TCP according to the *useUdpMonitoring* parameter given in IVse::connect(). Please note 
			that on some systems the UDP settings may be more restricted. So if no spectrum is delivered (spectrumListener is not called), please try 
			to use TCP (has to be defined in IVse::connect()).

			If other things should still be done while waiting for this method to 
			return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly. Please read the WaitFunction documentation for further information.


			\sa IVse::connect()
			\sa start()
			\sa stop()
		 */
		virtual Result start(IVse* pVse, std::uint8_t sensor, SpectrumFunction spectrumListener, ErrorFunction errorListener = nullptr,	WaitFunction waitFunction = nullptr) = 0;


		/** Returns the number of samples (one sample means one complete spectrum) received so far. After a call to stop() this number stays available and valid until another call to the start() method.
			Calling the start() method resets the number to zero. */
		virtual std::uint64_t numReceivedSamples() const = 0;


		/** Returns whether spectrum monitoring has been started. */
		virtual bool isStarted() const = 0;


		/** Stops the spectrum monitoring. Changes VSE to mode SUPERVISE. 
			Has no effect if no spectrum monitoring actually takes place. 		
			
			If other things should still be done while waiting for this method to
			return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
			function which is called regularly while stopping. Please read the WaitFunction documentation for further information.
			*/
		virtual Result stop(WaitFunction waitFunction = nullptr) = 0;

#ifndef DOXYGEN_RUN
		virtual Result start(IVse* pVse, std::uint8_t sensor, ISpectrumListener* pSpectrumListener, IErrorListener* pErrorListener, IWaiter* pWaiter) = 0;
		virtual Result stop(IWaiter* pWaiter) = 0;
		virtual Result setFirFilter(const std::vector<std::int16_t>& filterCoefficients, IWaiter* pWaiter) = 0;
		virtual Result setFrequencyResolution(FrequencyResolution resolution, IWaiter* pWaiter) = 0;
		virtual Result setStartFrequency(float startFrequency, IWaiter* pWaiter) = 0;
		virtual Result setFftMode(FftMode fftMode, IWaiter* pWaiter) = 0;
		virtual Result setIntegration(std::uint8_t numOfIntegrations, IWaiter* pWaiter) = 0;
#endif


	};


}	// namespace



#endif // _VSEUTILITIES_API_SPECTRUM_H_
