include $(TOPDIR)/rules.mk

PKG_NAME:=tuya-daemon
PKG_RELEASE:=1
PKG_VERSION:=1.0.0

include $(INCLUDE_DIR)/package.mk

define Package/tuya-daemon
	CATEGORY:=Base system
	TITLE:=tuya-daemon
	DEPENDS:=+tuya-iot-core-sdk +libubus +libubox +libblobmsg-json +libuci
endef

define Package/tuya-daemon/description
	Daemon that sends system information to Tuya cloud.
endef

define Package/tuya-daemon/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/tuya-daemon $(1)/usr/bin
	$(INSTALL_BIN) ./files/tuya-daemon.init $(1)/etc/init.d/tuya-daemon
	$(INSTALL_CONF) ./files/tuya-cloud-daemon.config $(1)/etc/config/tuya-daemon
endef

$(eval $(call BuildPackage,tuya-daemon))
