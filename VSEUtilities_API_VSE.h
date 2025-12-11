/* ---------------------------------------------------------------------------

Important note:

The documentation in this file is formatted to be used with doxygen. To read
the documentation in a very much neater way (linked with examples,
explanations and more) it is *highly recommended* to open VSEUtilities.chm
or VSEUtilities.html, which can be found in the documentation 
folder of VSEUtilities.

------------------------------------------------------------------------------*/




/* $Id: VSEUtilities_API_VSE.h 2826 2024-06-03 13:50:26Z deexpuch $
 * ----------------------------------------------------------------------------
 *
 * PROJECT: 	VSE Utilities Library
 *
 * COMPONENT:	vseUtilities
 *
 * REVISION:	$Revision: 2826 $ 	$Author: deexpuch $
 *				$Date: 2024-06-03 15:50:26 +0200 (Mon, 03 Jun 2024) $
 *
 * ----------------------------------------------------------------------------
 *				(c) 2020 ifm electronic gmbh - All rights reserved.
 * ----------------------------------------------------------------------------
 */

#ifndef _VSEUTILITIES_API_VSE_h_
#define _VSEUTILITIES_API_VSE_h_


#ifndef _VSEUTILITIES_API_CORE_H_
#include "VSEUtilities_API_Core.h"
#endif

namespace vseUtilities
{


/** Interface for interacting with a VSE device.

This interface contains basic methods to interact with a VSE device, e.g. reboot the device or
reset the counters of the device. Every method can take a certain amount of time, and to notify 
this to the caller a progress function can be defined by setProgressFunction().

Create an instance of (an implementor of) IVse by calling the static method create().

Example for a very simple and basic usage:

\code{.cpp}

#include <VSEUtilities_API.h>

using namespace std;
using namespace vseUtilities;

void reboot()
{
	// result evaluation omitted for simplicity

	unique_ptr<IVse> pVse(IVse::create());

	if (pVse && pVse->connect("192.168.0.1", 3321).isOk())
	{		
		pVse->reboot();
	}
		
}

\endcode

	
*/
class IVse
{
public:
	/** The security levels of a VSE device. Use this for example for log in or for password writing. */
	enum class SecurityLevel : std::int16_t
	{
        level0,  ///< level 0, the lowest level. Identical to "not logged in"
        level1,	 ///< level 1
        level2,	 ///< level 2
        level3,	 ///< level 3
        level4,	 ///< level 4, the highest level. Use this for full device access.

		hierarchical0 = level0,	///< synonym for "level 0" (to provide backward compatibility)
		hierarchical1 = level1,	///< synonym for "level 1" (to provide backward compatibility)
		hierarchical2 = level2,	///< synonym for "level 2" (to provide backward compatibility)
		hierarchical3 = level3,	///< synonym for "level 3" (to provide backward compatibility)
		hierarchical4 = level4,	///< synonym for "level 4" (to provide backward compatibility)
	};

	/** IP configuration parameters. 

		This structure is returned by ipSettings() and passed as argument in setIpSettings().

		Note that not all members of the structure are always relevant. It depends on the usage of DHCP,
		and it depends also on the configured connection (main or fieldbus connection). Please refer to
		setIpSettings() for details.
	 */
	struct IpSettings
	{
		std::string name;			///< Hostname or name of the device
		std::uint16_t port = 0;		///< TCP port
		bool dhcp = false;			///< Shall DHCP be used for address assignment or not
		std::string address;		///< IP address of the device. Only valid if \c dhcp is false.
		std::string subnetMask;		///< The subnet mask. Only valid if \c dhcp is false.
		std::string gateway;		///< The IP address of the gateway in the respective subnet. Only valid if \c dhcp is false.
	};

	/** The type of Ethernet connection of a VSE device */
	enum class EthernetConnection : uint8_t
	{
		main,			///< The main connection 
		fieldbus		///< The connection to a field bus
	};

	/** Result of a self test execution.
	 
	    Returned by a call to runSelfTest().
	 */
	struct SelfTestResults
	{
		/** Possible result values. */
		enum Result
		{
			notAvailable,				///< No result available. This is mainly the case if runSelfTest() failed or for EEPROM test in AnReSa.
			notConfiguredForSelfTest,	///< The tested element is not configured to be included in the self test
			notUsedInParameterSet,		///< The tested element is not part of the parameter set and therefore not included in the self test
			ok,							///< The tested element is working ok
			faulty						///< The tested element is faulty
		};

		/** Result of the EEPROM check. Please note that AnReSa does not execute an EEPROM check and therefore
		    this value will always be notAvailable. */
		Result eepromResult = notAvailable;

		/** Result of the four dynamic sensors. */
		Result sensorResults[4] = { notAvailable, notAvailable , notAvailable , notAvailable };

		/** Result of the given dynamic sensor. This is a convenience method. */
		Result sensorResult(uint8_t sensorId) const { return (sensorId < 4 ) ? sensorResults[sensorId] : notAvailable; } // convenience method e.g. for SWIG/C#
	};

public:
	virtual ~IVse() = default;


	/** Create an instance of (an implementor of)  IVse.

		Handling the lifetime of the returned pointer is in the responsibility of the caller.

		Returns a nullptr if the library could not be loaded.
			
		To safely delete the returned pointer (e.g. when exiting a method via multiple
		return statements), think about using a std::unique_ptr<> for automatic deletion 
		like in the following example:

		\code

		#include <VSEUtilities_API.h>

		using namespace std;
		using namespace vseUtilities;

		unique_ptr<IVse> pVse(IVse::create());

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

		unique_ptr<IVse> pVse(IVse::create());

		\endcode
			
		*/
	static IVse* create()
	{
		if (ICore::instance() != nullptr)
		{
			return ICore::instance()->createVse();
		}

		return nullptr;
	}


	/** Define a progress function which shall be called for progress notifications. 
		The progress notified within this class is related to methods of this class.
		If for example IVseHistoryReader is used to read out the history from this
		device, please use the progress notification of IVseHistoryReader to get a reasonable 
		progress indication.

		Please read the ProgressFunction documentation for further information.*/
	virtual void setProgressFunction(ProgressFunction progressFunction) = 0;


	/** Connect to a VSE device. 
		
		The connected device is defined by \a ipAddress and \a ipPort. \a ipAddress can be a string with the real address (e.g. '192.168.0.1')
		or can contain the host name of the VSE device. \a ipPort is usually 3321, but please verify this according to your device.

		If you want to use monitoring with this device, then set \a useUdpMonitoring according to your needs. If set to true,
		monitoring messages will be sent via the UDP protocol, otherwise via TCP protocol. TCP is lossless, so this is a safer way to 
		receive messages. However, the overall system load will be higher due to the then needed acknowledge management.
		If you are not using monitoring at all, set \a useUdpMonitoring to false - this results in a slightly lower system load. 

		If \a useUdpMonitoring is set to true, you can define on which port the UDP messages will be accepted. For this, set \a udpMonitoringPort to
		the wished value. If you set a\ udpMonitoringPort to 0, the automatic port allocation of the operating system will define the port. To
		query this autoselected port, use udpMonitoringPort().
		Using a fixed predefined port might be necessary in environments where ports have to be opened in a firewall or other security software. Since the
		automatic port selection uses different ports every time, opening a certain port would be of no use.
		

		This method won't return until the connection has been established or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while connecting to the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result connect(const std::string& IPAddress, std::int16_t ipPort, bool useUdpMonitoring, std::uint16_t udpMonitoringPort, WaitFunction waitFunction = nullptr) = 0;


	/** Connect to a VSE device. 

		This is an overloaded function (same as before with parameter udpMonitoringPort set to "0" which means "autodetect a free port")
	*/
	virtual Result connect(const std::string& IPAddress, std::int16_t ipPort, bool useUdpMonitoring, WaitFunction waitFunction = nullptr) = 0;


	/** Connect to a VSE device.

		This is an overloaded function which uses TCP for monitoring (same as before with parameter useUdpMonitoring set to false) 

	*/
	virtual Result connect(const std::string& IPAddress, std::int16_t ipPort, WaitFunction waitFunction = nullptr) = 0;


	/** Connect to a VSE device using its MAC address and a temporary IP address. 

		If a device is not configured according to the subnet it is connected to (what frequently happens for a production fresh
		device with the IP address 192.168.0.1), then a normal connection via the device's IP address usually is not possible.
		This is due to the TCP/IP protocol and the routing in your network. 
		To overcome this, it is possible to connect to a VSE device by temporarily setting it to an IP address which 
		matches the respective subnet. For this way of connection the VSE device is identified by its MAC address.

		The such modified connection definition in the VSE device stays temporary, so after a reboot or power-cycling the device, the 
		original IP configuration is in place again as long as it is not changed by setIpSettings(). 
		
		After the connection by a temporary IP address has been established, you can use all the communication methods as normal.
		The temporary IP configuration is also visible to other clients. E.g. scanning for devices with VES004 will show 
		the VSE device with the temporary IP, and also the connection via other clients has to be done by this temporary IP.
		Note that the temporary IP even after disconnect() is still valid in the VSE device.

		If you want to configure a device which after the configuration process shall reside in a different subnet (e.g. you
		configure the device via your office PC in subnet 180.170.160.0/24 but afterwards the device shall work
		in the machine's subnet 190.100.40.0/24), then you still have to first connect to the device using a matching 
		temporary IP.

		Setting the temporary IP address is done by a broadcast message to the broadcast address of the subnet in question.
		For this to work, the broadcast has to be allowed by your PC's security settings (firewall, virus scanner, ...).
		Since broadcasting may be limited by your firewall, it may be necessary to use one specific port for the broadcast
		reply (to be able to open exactly this port in the firewall). This port can be defined in \a portForBroadcastReply.
		If you set \a portForBroadcastReply to 0, then the operating system will define an arbitrary free port.

		The argument \a broadcastAddresses contains the list of addresses to which the request for temporary IP configuration 
		will be sent. This list can be delivered by the function ICore::subnetBroadcastAddresses(), but can also be filled 
		manually. If \a broadcastAddresses is left empty, the broadcast addresses delivered by ICore::subnetBroadcastAddresses() 
		will be used automatically.	If it is known to which subnet the VSE in question is actually connected, it is sufficient to have the broadcast address
		of the respective subnet as the only element in \a broadcastAddresses.

		For more information, please see also the documentation in the use case \ref useCaseFirstTimeConfiguration and in the examples.

		This method won't return until the connection has been established or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while connecting to the device. Please read the WaitFunction documentation for further information.

		\sa Use case \ref useCaseFirstTimeConfiguration
		\sa Example \ref example_ConnectByMAC_Console
		\sa Example \ref example_IPSettingsByMAC_Console
		\sa Example \ref example_IPSettings_QtGUI

	*/
	virtual Result connect(const std::string& MACAddress, const std::string& temporaryIPAddress, std::int16_t temporaryPort, std::int16_t portForBroadcastReply, const std::vector<std::string>& broadcastAddresses, WaitFunction waitFunction = nullptr) = 0;


	/** Connect to a VSE device.

		This is an overloaded function which automatically searches for a reply port and available subnets.	*/
	virtual Result connect(const std::string& MACAddress, const std::string& temporaryIPAddress, std::int16_t temporaryPort, WaitFunction waitFunction = nullptr) = 0;


	/** Disconnect from a VSE device. 
		
		This is also automatically called when deleting this instance of IVse. */
	virtual Result disconnect() = 0;


	/** Check whether connected to a VSE device */
	virtual bool isConnected() const  = 0;


	/** The port which is used for UDP monitoring. See connect() for details. 
	
		If the parameter udpMonitoringPort has been set to "0" (which means "automatic port selection"), then 
		the port in effect can be queried with this method.

		In case of no UDP monitoring in use or the device is not connected, this method returns 0.
	*/
	virtual std::uint16_t udpMonitoringPort() const = 0;


	/** Get the current system mode. 
		The system mode is as defined in the VSE communication specification:
			Selftest = 0
			Supervise = 1
			Setup = 2
			Measure = 3
		*/
	virtual std::pair<Result, std::uint8_t> systemMode(WaitFunction waitFunction = nullptr) = 0;


	/** Log in to a certain security level. 

		This method won't return until the login has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
		*/
	virtual Result login(SecurityLevel securityLevel, const std::string& password, WaitFunction waitFunction = nullptr) = 0;

		
	/** Log out from a previous logged in security level. 
		
		This method won't return until the logout has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result logout(WaitFunction waitFunction = nullptr) = 0;


	/** Reset the security settings of the device.

		A login to security level \c level4 is necessary to perform this action. This call clears all passwords and also 
		grants all access rights in level0 .. level4.

		If you want to reset the access rights or the password of a certain level, please use the methods setAccessRights() and setPassword() 
		accordingly.
		
		This method won't return until the reset has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa setAccessRights() 
		\sa setPassword()
	*/
	virtual Result resetSecuritySettings(WaitFunction waitFunction = nullptr) = 0;


	/** Set the access rights of a certain security level.

		\a securityLevel is the level whose access rights shall be set. 
		
		To write access rights in the hierarchical levels, you must login at least one level higher (e.g. for writing
		the access rights of level 2, you have to login to level 3 or 4). Please have in mind that access rights of lower
		levels may be limited by the ones of higher levels; therefore e.g. if the rights of level 2 are copied from device A to 
		device B, the resulting rights for level 2 may differ.

		The representation of the access rights is internal and intentionally not documented here. We strongly
		advice against interpreting/modifying the content of \a accessRights, since the handling of the rights 
		should only be done by VES004. Therefore \a accessRights should *only* be filled by one of these three ways:
		- Read the access rights from a device by accessRights() and overhand the read value to \a accessRights
		- To grant all access, set \a accessRights to 0xFFFFFFFF. Please note that if you read back the access rights, 
		  they are very likely *not* 0xFFFFFFFF any more, because the given 0xFFFFFFFF is not a real access mask.
		- To grant no access, set \a accessRights to 0. Please note that if you read back the access rights,
		  they are very likely *not* 0 any more, because the given 0 is not a real access mask.

		For more possibilities please check the setAccessRights() methods which take a file name as argument.
		   
		This method won't return until the writing has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.		

		\sa accessRights()
		\sa resetSecuritySettings()
	*/
	virtual Result setAccessRights(SecurityLevel securityLevel, std::uint32_t accessRights, WaitFunction waitFunction = nullptr) = 0;


	/** Set the access rights of a certain security level.

		This method sets access rights stored in \a filepath. The file has to be an exported file from
		VES004 (*.iset or *.idev). Minimum VES004 version to export a file containing the relevant information is V2.14.00. If you get the
		error NotificationCode::projectTooOld then it is very likely that the VES004 used to create the file was too old.

		To write access rights in the hierarchical levels, you must login at least one level higher (e.g. for writing
		the access rights of level 2, you have to login to level 3 or 4). Please have in mind that access rights of lower
		levels may be limited by the ones of higher levels; therefore e.g. if the rights of level 2 are copied from device A to
		device B, the resulting rights for level 2 may differ.

		Writing access rights for SecurityLevel::level4 is not possible.

		If you get NotificationCode::doesNotExist, then the access rights for \a securityLevel are not contained in the file.

		For more possibilities please check the setAccessRights() methods which take an access right as argument.

		This method won't return until the writing has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa accessRights()
	*/
	virtual Result setAccessRights(SecurityLevel securityLevel, const std::string& filepath, WaitFunction waitFunction = nullptr) = 0;


	/** Set the access rights of multiple security levels.
		
		This method sets access rights stored in \a filepath. The file has to be an exported file from
		VES004 (*.iset or *.idev). Minimum VES004 version to export a file containing the relevant information is V2.14.00. If you get the 
		error NotificationCode::projectTooOld then it is very likely that the VES004 used to create the file was too old.

		Please note that the access rights for security level "OPC" which is present in the VES004 are **not** handled/modified by VSE Utilities,
		even if they are present in the given file!

		Which access rights to set depends on the current login level:

		Login-level                  | Levels for which access rights will be written
		-----------------------------|-----------------------------------------------
		SecurityLevel::hierarchical0 | -
		SecurityLevel::hierarchical1 | SecurityLevel::hierarchical0
		SecurityLevel::hierarchical2 | SecurityLevel::hierarchical0, SecurityLevel::hierarchical1
		SecurityLevel::hierarchical3 | SecurityLevel::hierarchical0 ... SecurityLevel::hierarchical2
		SecurityLevel::hierarchical4 | SecurityLevel::hierarchical0 ... SecurityLevel::hierarchical3

		For more possibilities please check the setAccessRights() methods which take an access right as argument.

		Please have in mind that access rights in the hierarchical levels may be limited by the ones of higher levels; therefore e.g. 
		if logged in to level 3 and writing the access rights (level 0/1/2), the resulting rights may differ from the rights contained in
		the file if the rights of level 3 differ between device and file.

		This method won't return until the writing has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa accessRights()
	*/
	virtual Result setAccessRights(const std::string& filepath, WaitFunction waitFunction = nullptr) = 0;


	/** Returns the access rights of a certain security level. 

		The representation of the access rights is internal and intentionally not documented here. We strongly 
		advice against interpreting/modifying the content, since the handling of the rights should only be done by VES004. The
		returned access rights are intended to be used *only* in the counterpart setAccessRights(), e.g. to copy the access rights 
		from one device to another device, or to temporarily store them and write them back later.

		To retrieve the access rights of a hierarchical security level, you have to login at least to the level in question. To
		retrieve the access rights of the independent security levels, no login is necessary.

		This method won't return until the request has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa setAccessRights()
	*/
	virtual std::pair<Result, std::uint32_t> accessRights(SecurityLevel securityLevel, WaitFunction waitFunction = nullptr) = 0;


	/** Reboot the VSE device.
		
		The connection to the device has to be already established (see connect()). After the reboot() finished and if no error occurred, the device is
		again in the connected state.

		If the IP settings have been changed in the meanwhile (by using writeIPSettings() or by a different VSE client), then
		the re-connect after the reboot will use the _new_ IP settings.

		This method won't return until the reboot has finished and the device is up again or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device and while waiting for reboot to finish. Please 
		read the WaitFunction documentation for further information.
	*/
	virtual Result reboot(WaitFunction waitFunction = nullptr) = 0;


	/** Reboot the VSE device and disconnect.

		The connection to the device has to be already established (see connect()). After the reboot command was sent to the VSE,
		this class disconnects from the device and also does not wait for the reboot to finish.

		If you want to reconnect after the reboot, please have in mind that after a reboot it takes a while until 
		the VSE is up and running again.

		This method won't return until the reboot command has been delivered. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.		
	*/
	virtual Result rebootAndDisconnect(WaitFunction waitFunction = nullptr) = 0;
	

	/** Reset the history and optionally the device's time and date.

		As the history is the only feature using the Real Time Clock (RTC) in the VSE, and because this RTC drifts up to 2,6s a day, it is recommended 
		to resynchronize the date and the time as the history is deleted. The deletion cannot be undone.

		This method won't return until the request has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result resetHistory(const bool& doResetTime, WaitFunction waitFunction = nullptr) = 0;


	/** Resynchronize the device's time and the date with the client.

		As the RTC of the VSE drifts up to 2,6s a day, it is possible to occasionally resynchronize the date and the time using the client 
		as a reference. During the procedure, it is not possible to record new history entries. For a frequent time setting, it is recommended 
		to use synchronizeTime instead.

		This method won't return until the procedure has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result synchronizeDateAndTime(WaitFunction waitFunction = nullptr) = 0;


	/** Resynchronize the device's time with the client.

		As the RTC of the VSE drifts up to 2,6s a day, it may be interesting to correct the time using the client as a reference. The function 
		synchronizeTime is especially adapted for a frequent time-setting, e.g. several times a day. However, to avoid issues with the transmission 
		of the date, this command should not be called around the change of date.

		This method won't return until the procedure has finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result synchronizeTime(WaitFunction waitFunction = nullptr) = 0;

	
	/** Read the parameter set of the VSE.

		Parameters like objects, subobjects, sensors, originator of the set (company, author, context), etc. are requested from the device and 
		written as a complete set into the file \a destinationFilePath.
		If no folder is given in \a destinationFilePath, the file will be stored in the current working directory. The \a destinationFilePath is
		expected to have the extension ".xpar".

		If \a destinationFilePath already exists, it will not be overwritten and an error will be returned.

		This method won't return until the requests have finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while sending the requests to the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result readParameters(const std::string& destinationFilePath, WaitFunction waitFunction = nullptr) = 0;


	/** Read the parameter set of the VSE.

		Parameters like objects, subobjects, sensors, originator of the set (company, author, context), etc. are requested from the device and
		returned in the second element of the returned pair. This is a binary structure equivalent to the standard parameter file (*.xpar) contents.

		Please note that the *content* of the returned data is not intended to be parsed, modified, interpreted or handled in any way. It is only
		intended to be treated *as is*, stored in a file, a database or just to be kept in memory to write it onto another device.

		The typical use case for this readParameters() method (and the matching writeParameters() method) is to copy the parameter set from one VSE to another. The
		source and the target devices must have the same type, the same hardware revision and compatible firmwares.

		This method won't return until the requests have finished or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while sending the requests to the device. Please read the WaitFunction documentation for further information.
	*/
	virtual std::pair<Result,std::vector<uint8_t>> readParameters(WaitFunction waitFunction = nullptr) = 0;


	/** Write a new parameter set to the VSE.

		Parameters like objects, subobjects, sensors, originator of the set (company, author, context), etc, are read from the file \a sourceFilePath 
		(extension .xpar) and are written to the VSE.

		If no absolute folder is given in \a sourceFilePath, the file will be searched relatively to the current working directory.

		If the given file contains warnings regarding the current destination device, parameter writing will only succeed if
		\a ignoreWarnings is set to true. Please handle this with care, since such parameter sets may result in unexpectedly 
		differing settings on the device.

		To generate an *.xpar file, one can use the function readParameters() and read the parameter set from a (source) VSE. Also the parameterizing 
		software "VES004" can be used to export an *.xpar file.
		
		This method won't return until the parameter set has completely been written or an error occurred. If other things should still be done while 
		waiting for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a function which is 
		called regularly while sending the requests to the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result writeParameters(const std::string& sourceFilePath, bool ignoreWarnings, WaitFunction waitFunction = nullptr) = 0;


	/** Write a new parameter set to the VSE.

		This is a convenience overload, where warnings in a parameter set are never ignored. The parameter set can never 
		be written to the device if warnings exist.
	*/
	virtual Result writeParameters(const std::string& sourceFilePath, WaitFunction waitFunction = nullptr) = 0;


	/** Write a new parameter set to the VSE.

		This is an overloaded function which takes the binary parameter file (*.xpar) contents and writes it to the device. 
		
		\a binaryParameterData can also be the result of a former readParameters() where the data is not stored in a file but
		returned as binary data.

		Please note that the *content* of \a binaryParameterData is not intended to be created by other means than reading a xpar file
		or retrieving it *as is* from a device. It is not possible to define or redefine any of its contents in the sense of "creating a new 
		or modifying an existing parameter set".
	*/
	virtual Result writeParameters(const std::vector<uint8_t>& binaryParameterData, WaitFunction waitFunction = nullptr) = 0;


	/** Update the firmware of the VSE.

		\a firmwareFileName is the name of the file containing the new firmware. 

		Please note that no reboot is executed after writing the firmware. If the VSE device should start to use 
		the newly written firmware, please call reboot() after writing the firmware. For certain firmwares, there will be a reboot
		necessary within the writing process. This will be done automatically, but the final extra reboot will not become obsolete by this.

		\b Important: After writing the firmware, the current parameter set is likely to become invalid. This may result in unexpected behavior of the
		VSE device, and this may also lead to errors when trying to read the parameter set from the device, e.g. by means of VES004. <b>Therefore it is
		necessary to write a new parameter set to the VSE device after writing a firmware!</b>
	
		This method won't return until the firmware has completely been written or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while sending the requests to the device. Please read the WaitFunction documentation for further information.

		\sa writeParameters
	*/
	virtual Result writeFirmware(const std::string& firmwareFileName, WaitFunction waitFunction = nullptr) = 0;


	/** Read out the name of an VSE measurement object. */
	virtual std::pair<Result, std::string> objectName(std::uint8_t objectId,  WaitFunction waitFunction = nullptr) = 0;

	/** Read out the values of all configured counters. 

		In the returned map, the key defines the counter ID, and the assigned value contains the current counter value. */
	virtual std::pair<Result, std::map<std::uint8_t, std::uint32_t>> counterValues(WaitFunction waitFunction = nullptr) = 0;


	/** Set the counters of the VSE device.

		\a newValues is a map containing all relevant counter IDs and their new value. Give the counter-IDs as keys
		and the new counter value as value. Only fill in the counters which shall be modified. Setting a new value of a 
		deactivated resp. not configured counter is allowed. Besides this, illegal counter IDs will lead to an error.

		This method won't return until the reboot has finished and the device is up again or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
	*/
	virtual Result setCounterValues(const std::map<std::uint8_t, std::uint32_t>& newValues, WaitFunction waitFunction = nullptr) = 0;

	/** Overload, kept to keep old code working. Please use the method with uint8_t input values instead. */
	virtual Result setCounterValues(const std::map<std::int16_t, std::uint32_t>& newValues, WaitFunction waitFunction = nullptr) = 0;


	/**	Read the communication parameters from the VSE.

		\a connection defines which configuration shall be read. 
		Depending on \a connection, the contents of the members of IpSettings differ. Please refer to the tables 
		in setIpSettings() for details.

		If \a connection is the main connection, the returned IP settings are the ones stored permanently in the VSE 
		device. If you connected to the VSE device using a temporary IP address (e.g. when connecting via 
		MAC address), then this method does not return the temporary IP address, but the one stored 
		permanently, which is the one in use in case of rebooting or re-powering the device.

		This method won't return until the data have been read from the VSE or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.
	 */
	virtual std::pair<Result, IpSettings> ipSettings(EthernetConnection connection, WaitFunction waitFunction = nullptr) = 0;


	/**	Read the communication parameters from the VSE.
		
		This is an overloaded function to read the communication parameters of the main connection of a VSE device. */
	virtual std::pair<Result, IpSettings> ipSettings(WaitFunction waitFunction = nullptr) = 0;


	/**	Write the communication parameters to the VSE.
	
		\a connection defines which configuration shall be written. \a ipSettings contains the new values.
		Depending on \a connection, the contents of the members of \a ipSettings differ. Please refer to tables below.

		For all members of \a ipSettings applies that if they are "ignored" (e.g. address in case of DHCP), then no 
		initialization is necessary at all.

		\note Not all names are valid for \c ipSettings.name for the respective purpose. E.g. PROFINET IO defines restrictions
		of what name is acceptable or not. **Any checking of this kind is not part of this method**, but instead it is in the
		responsibility of the caller to set valid names! The only checking done is for the allowed string length.

		This method won't return until the data have been written to the VSE or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.


		### Configuring the main connection

		Note that after a call to setIpSettings(), the device is still connected using the 'old' values. To connect to 
		the device with the new values, you have to reboot or to power cycle the device and establish a new connection.

		Also a device scan will deliver the original IP settings unless you reboot or power cycle the device.


		ipSettings member | Description
		------------------|------------
		\c name              | The hostname of the VSE device. Maximum length is 15 characters + trailing '\0'. No syntax checking done.
		\c port              | The port of the VSE device.
		\c dhcp              | Whether to use DHCP for address assignment or not.
		\c address           | The IP address of the VSE device. Ignored if dhcp is true.
		\c gatewayIP         | The IP address of the gateway in the respective subnet. Ignored if dhcp is true.
		\c subnetMask        | The mask of the subnet in which the VSE device resides. Ignored if dhcp is true.



		### Configuring the fieldbus connection of a PROFINET IO device (VSE150)

		After writing the configuration no reboot is necessary by default. However, establishing a new connection 
		on the fieldbus bus may be necessary.

		ipSettings member | Description
		------------------|------------
		\c name              | The device name of the VSE device. Maximum length is 239 characters + trailing '\0'. No syntax checking done.
		\c port              | Ignored
		\c dhcp              | Ignored
		\c address           | The IP address of the VSE device in the fieldbus net.
		\c gatewayIP         | The IP address of the gateway in the fieldbus net.
		\c subnetMask        | The mask of the fieldbus subnet.



		### Configuring the fieldbus connection of an EtherNet/IP device (VSE151)

		After writing the configuration no reboot is necessary by default. However, establishing a new connection
		on the fieldbus bus may be necessary.

		ipSettings member | Description
		------------------|------------
		\c name              | The device name of the VSE device. Maximum length is 239 characters + trailing '\0'. No syntax checking done.
		\c port              | Ignored
		\c dhcp              | Whether to use DHCP for address assignment on the fieldbus.
		\c address           | The IP address of the VSE device in the fieldbus net. Ignored if dhcp is true.
		\c gatewayIP         | The IP address of the gateway in the fieldbus net. Ignored if dhcp is true.
		\c subnetMask        | The mask of the fieldbus subnet. Ignored if dhcp is true.



		### Configuring the fieldbus connection of a Modbus/TCP device (VSE153)

		After writing the configuration no reboot is necessary by default. However, establishing a new connection
		on the fieldbus bus may be necessary.

		ipSettings member | Description
		------------------|------------
		\c name              | Ignored
		\c port              | The port of the VSE device on the fieldbus. Usually 502.
		\c dhcp              | Ignored
		\c address           | The IP address of the VSE device in the fieldbus net.
		\c gatewayIP         | The IP address of the gateway in the fieldbus net.
		\c subnetMask        | The mask of the fieldbus subnet.

	 */
	virtual Result setIpSettings(EthernetConnection connection, const IpSettings& ipSettings, WaitFunction waitFunction = nullptr) = 0;


	/**  Write the communication parameters to the VSE.

		This is an overloaded function to write the communication parameters of the main connection of a VSE device. */
	virtual Result setIpSettings(const IpSettings& ipSettings, WaitFunction waitFunction = nullptr) = 0;
	

	/** Set the password of a certain security level.

		To set passwords in the hierarchical levels, you must login at the level in question or higher (e.g. for writing 
		the password of level 2, you have to login to level 2, 3, or 4).

		Writing the passwords of the independent levels and the production level is not supported by VSE Utilities.

		This method won't return until the data have been written to the VSE or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa resetSecuritySettings()
		\sa setAccessRights()
	*/
	virtual Result setPassword(SecurityLevel securityLevel, const std::string& newPassword, WaitFunction waitFunction = nullptr) = 0;


	/** Activate the given output. Activation means for a normally closed output that it opens and for a normally 
		open output that it closes.

        \a output is zero-based, i.e. 0 refers to OUT1, 1 to OUT2.

        The output has to be configured as switch-output and as UserEvent. This is not possible for standard or fieldbus firmwares,
        only for AnReSa. To configure the output accordingly, use IParametersAnReSa. There you also can define whether the output shall
        be normally open or normally closed.

		The example \ref example_AnReSa_SwitchOutput_Console gives a good overview of the functionality of configuring the outputs.

		This method won't return until the data have been written to the VSE or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa deactivateOut()
		\sa blinkingOut()
		\sa Example \ref example_AnReSa_SwitchOutput_Console
	*/
	virtual Result activateOut(std::uint8_t out, WaitFunction waitFunction = nullptr) = 0;


    /** Deactivate the given output. Deactivation means for a normally closed output that it closes and for a normally
        open output that it opens.

		\a output is zero-based, i.e. 0 refers to OUT1, 1 to OUT2.

		The output has to be configured as switch-output and as UserEvent. This is not possible for standard or fieldbus firmwares,
		only for AnReSa. To configure the output accordingly, use IParametersAnReSa. There you also can define whether the output shall
		be normally open or normally closed.

		The example \ref example_AnReSa_SwitchOutput_Console gives a good overview of the functionality of configuring the outputs.

		This method won't return until the data have been written to the VSE or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa activateOut()
		\sa blinkingOut()
		\sa Example \ref example_AnReSa_SwitchOutput_Console
	*/
	virtual Result deactivateOut(std::uint8_t out, WaitFunction waitFunction = nullptr) = 0;


	/** Set the given output to blinking mode. 

		\a output is zero-based, i.e. 0 refers to OUT1, 1 to OUT2.

		The output has to be configured as switch-output and as UserEvent. This is not possible for standard or fieldbus firmwares,
		only for AnReSa. To configure the output accordingly, use IParametersAnReSa. 

		The example \ref example_AnReSa_SwitchOutput_Console gives a good overview of the functionality of configuring the outputs.

		This method won't return until the data have been written to the VSE or an error occurred. If other things should still be done while waiting
		for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
		function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

		\sa activateOut()
		\sa deactivateOut()
		\sa Example \ref example_AnReSa_SwitchOutput_Console
	*/
	virtual Result blinkingOut(std::uint8_t out, WaitFunction waitFunction = nullptr) = 0;

    /** Run self test. Depending on the current parameter set on the device a self test run lasts up to a few seconds.
     
        Self testing is done for the EEPROM (not in firmware AnReSa) and for the four dynamic sensors. The dynamic sensors have to
        be configured accordingly (self test enabled). For AnReSa firmwares this can be done with IParametersAnReSa::Setup::Sensor::enableSelfTest.
        For all other firmwares this can be done with the configuration software (e.g. VES004).

        The first element in the returned value shows whether the self test could be executed.
        
        The second element in the returned value contains the results of the self test. If the test failed to
        run (first element is not NotificationCode::ok), then all values in the second element will be set to SelfTestResults::notAvailable.

        This method won't return until the test has been executed or an error occurred. If other things should still be done while waiting
        for this method to return (e.g. process UI events to keep the UI responsive), then \a waitFunction can be set to a
        function which is called regularly while communicating with the device. Please read the WaitFunction documentation for further information.

        \sa SelfTestResults
        \sa IParametersAnReSa::Setup::Sensor::enableSelfTest
        \sa \ref example_SelfTest_Console
     */
    virtual std::pair<Result, SelfTestResults> runSelfTest(WaitFunction waitFunction = nullptr) = 0;


	/** The MAC address of the VSE device. The returned value is only valid if the 
		device is connected. If not connected, an empty string will be returned. */
	virtual std::string macAddress() const = 0;					


	/** The serial number of the VSE device. The returned value is only valid if 
		the device is connected. If not connected, an empty string will be returned. */
	virtual std::string serialNumber() const = 0; 


	/** The type of the VSE device. The returned value is only valid if 
		the device is connected. If not connected, DeviceType::Unknown will be returned. */
	virtual DeviceType deviceType() const = 0;


	/** The type of the VSE device as a string. The returned value is only valid if 
		the device is connected. If not connected, an empty string will be returned. */
	virtual std::string deviceTypeAsString() const = 0;


	/** The type of the firmware on the VSE device. The returned value is only valid if 
		the device is connected. If not connected, FirmwareType::Unknown will be returned. */
	virtual FirmwareType firmwareType() const = 0;


	/** The type of the firmware on the VSE device as a string. The returned value is only 
		valid if the device is connected. If not connected, an empty string will be returned. */
	virtual std::string firmwareTypeAsString() const = 0;


	/** The version of the firmware on the VSE device. The version parts can be decoded like this: 

		\code 
		std::uint8_t majorVersion = (firmwareVersion() >> 16) & 0xff;
		std::uint8_t minorVersion = (firmwareVersion() >>  8) & 0xff;
		std::uint8_t patchVersion = (firmwareVersion()      ) & 0xff;
		\endcode
		
		The returned value is only valid if the device is connected. If not connected, 0 will be returned. */
	virtual std::uint32_t firmwareVersion() const = 0;


	/** The version of the firmware on the VSE device as a string. The returned value is only valid if 
		the device is connected. If not connected, an empty string will be returned. */
	virtual std::string firmwareVersionAsString() const = 0;


	/** The production code of the VSE device. The returned value is only valid if 
		the device is connected. If not connected, an empty string will be returned. */
	virtual std::string productionCode() const = 0;


	/** The board revision of the main VSE board. The returned value is only valid if 
		the device is connected. If not connected, 0 will be returned. */
	virtual uint8_t	boardRevision() const = 0;




#ifndef DOXYGEN_RUN
	/* All following are preliminary - internal - may be removed or changed without notice! */
	virtual Result login(SecurityLevel securityLevel, const std::string& password, IWaiter* pWaiter) = 0;
	virtual Result logout(IWaiter* pWaiter) = 0;
	virtual Result connect(const std::string& IPAddress, std::int16_t ipPort, bool useUdpMonitoring, std::uint16_t udpMonitoringPort, IWaiter* pWaiter) = 0;
	virtual Result connect(const std::string& MACAddress, const std::string& temporaryIPAddress, std::int16_t temporaryPort, std::int16_t portForBroadcastReply, const std::vector<std::string>& subnetBroadcastAddresses, IWaiter* pWaiter) = 0;
	virtual Result connect(const std::string& MACAddress, const std::string& temporaryIPAddress, std::int16_t temporaryPort, IWaiter* pWaiter) = 0;
	virtual std::pair<Result, std::uint8_t> systemMode(IWaiter* pWaiter) = 0;
	virtual Result reboot(IWaiter* pWaiter) = 0;
	virtual Result rebootAndDisconnect(IWaiter* pWaiter) = 0;
	virtual Result resetSecuritySettings(IWaiter* pWaiter) = 0;
	virtual Result resetHistory(const bool& doResetTime, IWaiter* pWaiter) = 0;
	virtual Result synchronizeDateAndTime(IWaiter* pWaiter) = 0;
	virtual Result synchronizeTime(IWaiter* pWaiter) = 0;
	virtual Result readParameters(const std::string& destinationFilePath, IWaiter* pWaiter) = 0;
	virtual std::pair<Result, std::vector<uint8_t>> readParameters(IWaiter* pWaiter) = 0;
    virtual Result writeParameters(const std::string& sourceFilePath, bool ignoreWarnings, IWaiter* pWaiter) = 0;
    virtual Result writeParameters(const std::string& sourceFilePath, IWaiter* pWaiter) = 0;
	virtual Result writeParameters(const std::vector<uint8_t>& binaryParameterData, IWaiter* pWaiter) = 0;
	virtual Result writeFirmware(const std::string& firmwareFileName, IWaiter* pWaiter) = 0;
	virtual std::pair<Result, std::string> objectName(std::uint8_t objectId, IWaiter* pWaiter) = 0;
	virtual std::pair<Result, std::map<std::uint8_t, std::uint32_t>> counterValues(IWaiter* pWaiter) = 0;
	virtual Result setCounterValues(const std::map<std::uint8_t, std::uint32_t>& newValues, IWaiter* pWaiter) = 0;
	virtual void setProgressListener(IProgressListener* pProgressListener) = 0;
	virtual std::pair<Result, IpSettings> ipSettings(IWaiter* pWaiter) = 0;
	virtual std::pair<Result, IpSettings> ipSettings(EthernetConnection connection, IWaiter* pWaiter) = 0;
	virtual Result setIpSettings(const IpSettings& ipSettings, IWaiter* pWaiter) = 0;
	virtual Result setIpSettings(EthernetConnection connection, const IpSettings& ipSettings, IWaiter* pWaiter) = 0;
	virtual Result setPassword(SecurityLevel securityLevel, const std::string& newPassword, IWaiter* pWaiter) = 0;
	virtual Result setAccessRights(SecurityLevel securityLevel, std::uint32_t accessRights, IWaiter* pWaiter) = 0;
	virtual Result setAccessRights(SecurityLevel securityLevel, const std::string& filepath, IWaiter* pWaiter) = 0;
	virtual Result setAccessRights(const std::string& filepath, IWaiter* pWaiter) = 0;
	virtual std::pair<Result, std::uint32_t> accessRights(SecurityLevel securityLevel, IWaiter* pWaiter) = 0;
    virtual Result activateOut(std::uint8_t out, IWaiter* pWaiter) = 0;
    virtual Result deactivateOut(std::uint8_t out, IWaiter* pWaiter) = 0;
    virtual Result blinkingOut(std::uint8_t out, IWaiter* pWaiter) = 0;
	virtual std::pair<Result, SelfTestResults> runSelfTest(IWaiter* pWaiter) = 0;

#endif 		

};
	
}

#endif // _VSEUTILITIES_API_VSE_H_
