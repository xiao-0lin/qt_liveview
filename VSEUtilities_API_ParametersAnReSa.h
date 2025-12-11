/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read
the documentation in a very much neater way (linked with examples,
explanations and more) it is *highly recommended* to open VSEUtilities.chm
which can be found in the documentation folder of VSEUtilities.

------------------------------------------------------------------------------*/




/* $Id: VSEUtilities_API_ParametersAnReSa.h 2831 2024-06-05 11:16:34Z deexpuch $
 * ----------------------------------------------------------------------------
 *
 * PROJECT: 	i-for-T Configuration Platform
 *
 * COMPONENT:	vseUtilities
 *
 * REVISION:	$Revision: 2831 $ 	$Author: deexpuch $
 *				$Date: 2024-06-05 13:16:34 +0200 (Wed, 05 Jun 2024) $
 *
 * ----------------------------------------------------------------------------
 *				(c) 2020 ifm electronic gmbh - All rights reserved.
 * ----------------------------------------------------------------------------
 */

#ifndef _VSEUTILITIES_API_PARAMETERSANRESA_H_
#define _VSEUTILITIES_API_PARAMETERSANRESA_H_

#ifndef _VSEUTILITIES_API_CORE_H_
#include "VSEUtilities_API_Core.h"
#endif

/** Default sensor scale for non-IEPE sensors */
#define	DEFAULT_SCALE_SENSOR	245.166f

/** Default sensor scale for IEPE sensors */
#define	DEFAULT_SCALE_IEPE		490.5f

/** Default sensor offset for non-DC sensors */
#define DEFAULT_OFFSET_SENSOR	0.0f

/** Default sensor offset for DC sensors */
#define DEFAULT_OFFSET_DC		343.2f

namespace vseUtilities
{


/** Parameters for devices with firmware type "AnReSa" */
class IParametersAnReSa
{
public:

	/** Holds all AnReSa configuration information. */
	struct Setup
	{
		/** Configuration of one of the auxiliary inputs IN1 and IN2.
		    Auxiliary inputs can be configured to record events during AnReSa raw data monitoring.
			Each auxiliary input can be set to 'Off', 'Falling' or 'Raising' mode. This setting determines how events are recorded.
			More information about the configuration of the auxiliary inputs can be found in the VSE communication protocol documentation.			*/
		struct Input
		{
			static const int Count = 2; ///< There exist two inputs

			/** Create input configuration. Default setting is "Off". */
			Input() : mode(Mode::Off) {}

			/** The possible values for the input operation mode. */
			enum class Mode
			{
				Off,		///< Auxiliary input not used
				Falling,	///< Falling edge on auxiliary input will be monitored
				Raising		///< Raising edge on auxiliary input will be monitored
			};

			Mode mode;	///< The operation mode of the auxiliary input

		};

		/** Configuration of one of the outputs OUT1 and OUT2.
		    Each output can be configured as 'Off', 'switch (normally open)' or 'switch (normally closed)'.
		    The output then can be triggered with the methods in IVse, e.g. IVse::activateOut().
		    
		    The example \ref example_AnReSa_SwitchOutput_Console shows how to configure and switch the outputs.
		    
		    \sa IVse::activateOut()
		    \sa IVse::deactivateOut()
		    \sa IVse::blinkingOut()
		    \sa \ref example_AnReSa_SwitchOutput_Console
		 */
        struct Output
        {
            static const int Count = 2;	///< There exist two outputs (OUT1 and OUT2)

			/** Create output configuration. Default setting is "Off". */
			Output() : mode(Mode::Off) {}

			/** The possible values for the output operation mode. */
            enum class Mode
            {
				Off,								///< Output not used
                normallyClosed,						///< Output operation mode is "normally closed"
				NormallyClosed = normallyClosed,	///< Output operation mode is "normally closed"
                normallyOpen,						///< Output operation mode is "normally open"
				NormallyOpen = normallyOpen			///< Output operation mode is "normally open"
            };

            Mode mode;	///< The operation mode of the output

        };

		/** Configuration of one of the dynamic sensors 1...4.
		 	There are up to four sensors that can be used to record raw data simultaneously.
            Each sensor can be configured individually by specifying the desired type, mode, scale and offset parameters.

            Also whether self test shall be executable or not can be configured.		 */
		struct Sensor
		{
			static const int Count = 4;	///< There exist four dynamic sensors

			/** Create sensor configuration. Default setting is "Off". */
			Sensor() : mode(Mode::Off)
				, scale(DEFAULT_SCALE_SENSOR)
				, offset(DEFAULT_OFFSET_SENSOR)
				, isIEPE(false)
				, enableSelfTest(false)
			{}

			/** The possible values for the sensor operation mode. */
			enum class Mode
			{
				Off,		///< The sensor is not used.
				DC,			/**< The sensor is a DC sensor, the applied filter is 0.1 Hz HP. In VES004 the equivalent setting is "Filter off" in the sensor configuration page.
							     \note This mode may lead to unexpected results depending on the actual signal and the actual sensor. 
								 Please contact the IFM support for detailed information in case you encounter problems in this mode. */
				HP2Hz,		///< The sensor is a dynamic sensor; it will be filtered by a 2Hz high-pass filter.
				HP10Hz		///< The sensor is a dynamic sensor; it will be filtered by a 10Hz high-pass filter.
			};

			/** The operation mode of the sensor. Default is 'Off'. */
			Mode mode;

			/** Scaling factor of the sensor.
			    Usually the scaling factor is 245.166 for non-IEPE sensors and 490.5 for IEPE sensors.

			    You can use DEFAULT_SCALE_SENSOR and DEFAULT_SCALE_IEPE for this. */
            float scale;

			/** Correctional offset value of the sensor.
                Usually the offset for DC sensors is 343.2, for all other types of sensors it is 0.

                You can use DEFAULT_OFFSET_SENSOR and DEFAULT_OFFSET_DC for this.   */
			float offset;

			/** Determines if the sensor is used as IEPE. Default value = false. */
            bool isIEPE;

			/** Sets whether the sensor shall be self-tested when a self test is executed for the device.
			    This flag affects the result delivered by IVse::runSelfTest().

            \sa IVse::runSelfTest()
            \sa \ref example_SelfTest_Console */
			bool enableSelfTest;
		};

		Input input[Input::Count];		///< Configurations of the two auxiliary inputs
		Sensor sensor[Sensor::Count];	///< Configurations of the four dynamic sensors
		Output output[Output::Count];	///< Configuration of the two outputs

        /** With the decimation value the sample rate can be adjusted. Allowed values are 1, 2, 4, 8, 16, 32, 64, 128.
            The resulting sample rate is 100000 / decimate [samples per second].
            
            Minimum required AnReSa firmware version for decimate values other than 1 is 2.0.14.

            Default is 1.
	    */
		uint8_t decimate = 1;

		Setup() = default;

#ifndef DOXYGEN_RUN
		// for SWIG use only
		explicit Setup(int) : Setup() {};
#endif
	};

    typedef Setup::Sensor SensorConfiguration;
	typedef Setup::Input::Mode InputMode;
    typedef Setup::Output::Mode OutputMode;


	/** Create an empty (invalid) parameter set */
	static IParametersAnReSa* create()
	{
		if (ICore::instance() != nullptr)
		{
			return ICore::instance()->createParametersAnReSa();
		}

		return nullptr;
	}

	virtual ~IParametersAnReSa() = default;


	/** Write AnReSa configuration parameters to device. 
		
		Please note: Writing a certain output configuration does not affect the current output state.
		If for example the current output state is "normally closed & deactivated" (state "switch is closed") and the
		new configuration is "normally open", then the output level is **not** "normally open & deactivated", but it is still 
		"switch is closed".	*/
	virtual Result writeToDevice(IVse* pVse, WaitFunction waitFunc = nullptr) const = 0;

	/** Initialize the AnReSa configuration parameters.
	    With this method, all values are set at once, using the given \a setup. Any former changes are discarded.
	    If this call is followed by the more specialized calls to e.g. setSensorConfiguration() or setInputMode(), these calls
	    overwrite the specific part and do not touch the other settings given in here.

	    \sa setSensorConfiguration()
	    \sa setInputMode()
	    \sa setOutputMode()	 */
	virtual void setup(const Setup& setup) = 0;

	/** Set the configuration of the given sensor.
		\a sensorId is zero-based, i.e. valid values are 0...3.

		When you call this method, the sensor configuration which has been set earlier by setup() is overwritten.

		\sa setup()		*/
	virtual Result setSensorConfiguration(uint8_t sensorId, const SensorConfiguration& sensorConfiguration) = 0;

	/** Get the current configuration of the given sensor.
		\a sensorId is zero-based, i.e. valid values are 0...3. */
	virtual SensorConfiguration sensorConfiguration(uint8_t sensorId) const = 0;

	/** Set the mode of the given auxiliary input.
		\a inputId is zero-based, i.e. valid values are 0...1.

		When you call this method, the input mode which has been set earlier by setup() is overwritten.

		\sa setup()		*/
	virtual Result setInputMode(uint8_t inputId, InputMode mode) = 0;

	/** Get the current mode of the given input.
		\a inputId is zero-based, i.e. valid values are 0...1. */
	virtual InputMode inputMode(uint8_t inputId) const = 0;

	/** Set the mode of the given output.
		\a outputId is zero-based, i.e. 0 refers to OUT1, 1 to OUT2. 
		
		When you call this method, the output mode which has been set earlier by setup() is overwritten.

		\sa setup()		*/
	virtual Result setOutputMode(uint8_t outputId, OutputMode mode) = 0;

	/** Get the current mode of the given output. 
		\a outputId is zero-based, i.e. 0 refers to OUT1, 1 to OUT2. */
	virtual OutputMode outputMode(uint8_t outputId) const = 0;


#ifndef DOXYGEN_RUN
	/** All following are preliminary - internal - may be removed */
	virtual Result writeToDevice(IVse* pVse, IWaiter* pWaiter) const = 0;
#endif

};


}	// namespace

#endif // _VSEUTILITIES_API_PARAMETERSANRESA_H_


