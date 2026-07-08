local ConfigService = require("api/ConfigService")

local TuyaAPI = ConfigService:new({
	delete = false,
	create = true,
})

local TuyaConfig = TuyaAPI:section("tuya-daemon", "tuya_daemon")

local opt_enabled = TuyaConfig:option("enabled")

local opt_device_id = TuyaConfig:option("device_id")

local opt_device_secret = TuyaConfig:option("device_secret")

local opt_product_id = TuyaConfig:option("product_id")

function TuyaAPI:PUT_after_commit_hook()
	os.execute("/etc/init.d/tuya-daemon restart")
end

return TuyaAPI
