include $(TOPDIR)/rules.mk

PKG_NAME:=esp-ubus
PKG_RELEASE:=1
PKG_VERSION:=1.0.0

include $(INCLUDE_DIR)/package.mk

define Package/esp-ubus
	CATEGORY:=Base system
	TITLE:=esp-ubus
	DEPENDS:=+libubus +libubox +libblobmsg-json +libserialport
endef

define Package/esp-ubus/description
	UBUS server for esp communication
endef

define Package/esp-ubus/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/esp-ubus $(1)/usr/bin
	$(INSTALL_BIN) ./files/esp-ubus.init $(1)/etc/init.d/esp-ubus
	$(INSTALL_CONF) ./files/esp-ubus.config $(1)/etc/config/esp-ubus
endef

$(eval $(call BuildPackage,esp-ubus))
