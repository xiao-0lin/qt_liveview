/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read
the documentation in a very much neater way (linked with examples,
explanations and more) it is *highly recommended* to open VSEUtilities.chm
which can be found in the documentation folder of VSEUtilities.

------------------------------------------------------------------------------*/




/* $Id: VSEUtilities_API_DeviceScanner.h 1895 2018-12-03 10:12:44Z deexpuch $
 * ----------------------------------------------------------------------------
 *
 * PROJECT: 	i-for-T Configuration Platform
 *
 * COMPONENT:	vseUtilities
 *
 * REVISION:	$Revision: 1895 $ 	$Author: deexpuch $
 *				$Date: 2018-12-03 11:12:44 +0100 (Mo, 03 Dez 2018) $
 *
 * ----------------------------------------------------------------------------
 *				(c) 2020 ifm electronic gmbh - All rights reserved.
 * ----------------------------------------------------------------------------
 */

#ifndef _VSEUTILITIES_API_DEVICESCANNER_H_
#define _VSEUTILITIES_API_DEVICESCANNER_H_

#ifndef _VSEUTILITIES_API_CORE_H_
#include "VSEUtilities_API_Core.h"
#endif

namespace vseUtilities
{
	/** Interface to search for VSE devices in the network.

	Create an instance of (an implementor of) IDeviceScanner by calling the static method create().

	Start the search by calling the scan() method and return a pair containing the result of the operation and information about the devices found, if any.

	Device information is returned in the form of a vector of structures VseInfo.

	Example for a very simple and basic usage:

	\code{.cpp}

	#include <VSEUtilities_API.h>

	void scan()
	{
		auto pDeviceScanner = vseUtilities::IDeviceScanner::create();

		auto scanResult = pDeviceScanner->scan();	

		delete pDeviceScanner;
	}

	\endcode


	*/
	class IDeviceScanner
	{
	public:

		/** Information about a VSE device.
			It contains connection and device information, such as device type, IP address, firmware and hardware version amongst others.

			Note that the addressing informations (ipAddress, subnetMask, gateway) are the ones which are actually defined for a TCP
			connection. They are not necessarily equal to the values which are stored in the configuration flash (like returned by IVse::ipSettings()).
			For example the address can be temporary (see IVse::connect() while connecting by MAC), or in case of DHCP usage the values in here
			are the ones assigned by the DHCP server.

			A vector of this structure is returned by the IDeviceScanner::scan() methods.
		*/
		struct VseInfo
		{
			std::string macAddress;					///< The MAC address of the VSE device
			std::string	hostname;					///< The host name of the device
			uint16_t	port = 0;					///< The port
			bool		dhcp = false;				///< Define whether DHCP shall be used
			std::string ipAddress;					///< The current IP address of the device
			std::string gateway;					///< The IP address of the gateway in the subnet
			std::string subnetMask;					///< The mask of the subnet to which the VSE is intended to be connected to
			bool		ipIsTemporary = false;		///< True if the IP settings are temporary (e.g. when connected by MAC, see IVse::connect())
			bool		firmwareVersionIsPacketVersion = false;	///< True if the firmware version is taken from the packet version entry or taken from the VSE board (only relevant for multi-board devices, e.g. VSE150)

			/** True if the actual subnet does not match the values stored in the VSE. This estimation
				is done by the device, with only the device's subnet/IP information.
				It may not reflect the state regarding the actual connected subnet (e.g. if \c subnetMask is not matching the actual mask of the actual subnet). */
			bool		wrongSubnet = false;

			std::string serialNumber;							///< Serial number of the VSE
			std::string productionCode;							///< Production code
			uint8_t		boardRevision = 0;						///< Revision of the main VSE board

			std::uint32_t	firmwareVersion = 0;				///< Firmware version (major << 16 | minor << 8 | patch)
			std::string		firmwareVersionAsString;			///< Firmware version as a string (major.minor.patch)

			FirmwareType firmwareType = FirmwareType::Unknown;	///< Type of firmware installed on the VSE
			std::string firmwareTypeAsString;					///< Type of firmware as a string

			DeviceType deviceType = DeviceType::VSE002;			///< Device type 
			std::string deviceTypeAsString;						///< Device type as string
		};



		/** Create an instance of the device scanner.

			Handling the lifetime of this pointer is in the responsibility of the caller.

			Returns a nullptr if the library could not be loaded.

			To safely delete the returned pointer (e.g. when exiting a method via multiple
			return statements), think about using a std::unique_ptr<> for automatic deletion
			like in the following example:

			\code

			#include <VSEUtilities_API.h>

			using namespace std;
			using namespace vseUtilities;

			unique_ptr<IDeviceScanner> pDeviceScanner(IDeviceScanner::create());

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

			unique_ptr<IDeviceScanner> pDeviceScanner(IDeviceScanner::create());

			\endcode
	
		*/
		static IDeviceScanner* create()
		{
			if (ICore::instance() != nullptr)
			{
				return ICore::instance()->createDeviceScanner();
			}

			return nullptr;
		}

		virtual ~IDeviceScanner() = default;

		
		
		/** This function looks for VSE devices on the network. The argument \a broadcastAddresses contains the list of addresses to which the request will be sent.
			This list can be delivered by the function ICore::subnetBroadcastAddresses(), but can also be filled manually. If the list is empty, the broadcast addresses
			delivered by ICore::subnetBroadcastAddresses() will be used automatically.
			The argument \a port is the port used by the computer to receive the reply of the devices. If it is set to 0, the operating system will automatically search for an 
			available port. 
			The \a waitFunction is executed while scan() is waiting for the VSEs to reply. Please read the WaitFunction documentation for further information. 
		*/		
		virtual std::pair<Result, std::vector<VseInfo> > scan(const std::vector<std::string>& broadcastAddresses, uint16_t port, WaitFunction waitFunction = nullptr) = 0;


		/** This is an overload function using the automatic port assignment. The operating system will assign an available port number. */
		virtual std::pair<Result, std::vector<VseInfo> > scan(const std::vector<std::string>& broadcastAddresses, WaitFunction waitFunction = nullptr) = 0;


		/** This is an overload function using the automatic port assignment (the operating system will assign an available port number) 
			and the automatic broadcast address searching (internally ICore::subnetBroadcastAddresses() will be called). */
		virtual std::pair<Result, std::vector<VseInfo> > scan(WaitFunction waitFunction = nullptr) = 0;


		/** Cancel the scanning process. If called while scanning is ongoing, then 
			the scan() method will return NotificationCode::cancelled and the so far found devices will be delivered.

			Note that the scan function does not return until finished/cancelled. For this reason a canceling usually has to be 
			checked and issued in the waitFunction which has to be handed over to the scan method (e.g. a GUI event loop).

			Calling this method has no effect if no scanning is in progress.
			*/
		virtual void cancel() = 0;


		/** Set the time to wait for the scan replies. The scan is done by sending a broadcast message. After this, the scanner waits for a certain time
			to receive the broadcast replies and then returns the results he got within this wait time. If you notice missing VSE devices in your scans,
			it may help to increase the wait time.
			Default is 2 seconds.

			Example:
			\code
			unique_ptr<IDeviceScanner> pDeviceScanner(IDeviceScanner::create());

			pDeviceScanner->setWaitTimeForScanResult(std::chrono::seconds(10));			// wait for 10 seconds
			pDeviceScanner->setWaitTimeForScanResult(std::chrono::milliseconds(10000)); // wait for 10 seconds
			\endcode
		*/ 
		virtual void setWaitTimeForScanResult(const std::chrono::seconds& duration) = 0;


		/** Define a progress function which shall be called for progress notifications.
			The progress notified within this class is related to methods of this class.
			Please read the ProgressFunction documentation for further information. */
		virtual void setProgressFunction(ProgressFunction progressFunction) = 0;

#ifndef DOXYGEN_RUN
		/** All following are preliminary - internal - may be removed */
		virtual std::pair<Result, std::vector<VseInfo> > scan(const std::vector<std::string>& broadcastAddresses, IWaiter* pWaiter) = 0;
		virtual std::pair<Result, std::vector<VseInfo> > scan(const std::vector<std::string>& broadcastAddresses, uint16_t port, IWaiter * pWaiter) = 0;
		virtual std::pair<Result, std::vector<VseInfo> > scan(IWaiter * pWaiter) = 0;
		virtual void setProgressListener(IProgressListener* pProgressListener) = 0;
		virtual void setWaitTimeForScanResult(const std::uint32_t durationInSeconds) = 0;
#endif

	};


}	// namespace

#endif // _VSEUTILITIES_API_DEVICESCANNER_H_

