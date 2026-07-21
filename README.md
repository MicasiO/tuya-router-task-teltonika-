The `main` branch is a rutOS task implementation that collects system info from the router and sends it periodically to the Tuya cloud service
The `esp` branch is a rutOS task implementation that controls esp microcontroller peripherals through the Tuya cloud service and UBUS

The `package` folder in each branch contains seperate necessary packages for the the accomplishment of the tasks. 

`tuya-daemon` is the daemon package itself

`feeds/vuci/vuci-app-tuya-daemon-api` is a package for controlling the daemon through API calls

`tuya-io-sdk-package` is a package which provides dynamic libraries for Tuya SDK utilization
