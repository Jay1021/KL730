# MSI E Mirror Modify

- [Screen Panel](#screen-panel)
- [IR Sensor](#ir-sensor)
- [Key Button](#key-button)
- [Light Sensor](#light-sensor)
- [RTC](#rtc)
- [MMC](#mmc-multi-media-card--sd)


<!--------------------------------------------------------->
<!--                    Screen Panel                     -->
<!--------------------------------------------------------->
## Screen Panel

- #### Set Panel Clock Frequency
  clk-leipzig.c [(./Kernel/drivers/clk/vatics/clk-leipzig.c)](./Kernel/drivers/clk/vatics/clk-leipzig.c)
    ```dts
    static struct vtx_clk_pll_freq_table pll_8_freq_table[] = {
        ...
      
        // MSI 5T09 Panel
        { /* 188 MHz */
            .input_rate = 20000000,
            .ref_div = 1,
            .post_div1 = 6,
            .post_div2 = 1,
            .fb_int_div = 56,
            .fb_frac_div = 6710886,
            .output_rate = 188000000 },
      
        ...
    }
    ```
  &nbsp;

- #### Set sn65dsi84 (MIPI 2 LVDS) To I2C2
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    &i2c2 {
        status = "okay";
        clock-frequency = <100000>;
        pinctrl-names = "default", "gpio";
    //    pinctrl-0 = <&i2c2_p1_pins>;
    //    pinctrl-1 = <&i2c2_p1_gpio_pins>;   
    //    scl-gpios = <&gpio0 15 (GPIO_ACTIVE_HIGH | GPIO_OPEN_DRAIN)>;
    //    sda-gpios = <&gpio0 16 (GPIO_ACTIVE_HIGH | GPIO_OPEN_DRAIN)>;
        pinctrl-0 = <&i2c2_p0_pins>;
        pinctrl-1 = <&i2c2_p0_gpio_pins>;
        scl-gpios = <&gpio0 17 (GPIO_ACTIVE_HIGH | GPIO_OPEN_DRAIN)>;
        sda-gpios = <&gpio0 18 (GPIO_ACTIVE_HIGH | GPIO_OPEN_DRAIN)>;
  
        // MSI 5T09 Panel
        sn65dsi84@2c {
            compatible = "ti,sn65dsi84";
            reg = <0x2c>;
            enable-gpios = <&gpio0 12 GPIO_ACTIVE_HIGH>;
            pnl-rst = <&gpio2 24 0>;
            pnl-stby = <&gpio2 25 0>;
            //    vcc-supply = <&reg_sn65dsi84_1v8>;
        };
    };
    ```
  &nbsp;

- #### Set Screen Brightness
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    / {
        soc {
            ...
    
            // MSI PWM LED
            agpo: vpl_agpo@ce100000 {
                status = "okay";
            };
            pwm: pwm {
                compatible = "vatics,vpl-agpo-pwm";
                #pwm-cells = <3>;
                status = "okay";
            };
            pwmleds {
                compatible = "pwm-leds";
    
                led1 {
                    label = "light";
                    pwms = <&pwm 10 1000000 0 >;
                    max-brightness = <100>;
                };
            };
        };
    };
    ```  
    
    ```dts
    // MSI AGPO_PWM
    &agpo {
        status = "okay";
    };
    ```
  &nbsp;

  leipzig-msi-5t09-pinctrl.dtsi [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09-pinctrl.dtsi)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09-pinctrl.dtsi)
    ```dts
    / {
	    pinctrl: leipzig-pinctrl {
            ...
            
            state_default: pinmuxing {
                ...
  
                // MSI remove vic0_sec3
                vic0_pins: vic0 {
                    mux {
				        function = "vic";
				        groups = "vic0_sec0", "vic0_sec1", "vic0_sec2",
    //                            "vic0_sec3",
                                "vic0_sec4",
                                "vic_ref_clk";
                    };
                };
            };
        };
    };
    ```
  &nbsp;



<!--------------------------------------------------------->
<!--                    IR Sensor                        -->
<!--------------------------------------------------------->
## IR Sensor

- #### Set IR Sensor Receiver
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    / {
        ...
  
        // MSI IR
        ir-receiver {
            compatible = "gpio-ir-receiver";
            gpios = <&gpio1 25 GPIO_ACTIVE_LOW>;
            pinctrl-names = "default";
            pinctrl-0 = <&ir_gpio_pins>;
            linux,rc-map-name = "rc-nec";  // 可依需求更換 keymap
        };
    };
    ```
  &nbsp;

- #### Set IR Sensor Pin Control
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    &pinctrl {
        ...
  
        // MSI IR
        pinctrl_ir: ir_gpio_pins {
            pins = "gpio1_data25";
            function = "gpio1";
            bias-disable; // 或 bias-pull-up 視情況
        };
    };
    ```
  &nbsp;

  leipzig-msi-5t09-pinctrl.dtsi [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09-pinctrl.dtsi)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09-pinctrl.dtsi)
    ```dts
    / {
        pinctrl: leipzig-pinctrl {
            ...
        
            // MSI IR    
    //        irdac_pins: irdac {
    //            function = "irdac";
    //            groups = "irdac";
    //        };
            ir_gpio_pins: ir-gpio-pins {
                function = "gpio1";
                groups = "gpio1_data25";
                bias-pull-up;
                input-enable;
            };
        };
    };
    ```
  &nbsp;

  leipzig-msi-5t09.dtsi [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dtsi)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dtsi)
    ```dts
    / {
        ...
  
        soc: soc {
            ...
  
            pmu: siga_pmu@0xCE900000 {
                ...
  
                // MSI IR
    //            rtc: sgc-rtc@0 {
    //                compatible = "vatics,sgc-rtc";
    //            };
            };
        };
    };
    ```
  &nbsp;


<!--------------------------------------------------------->
<!--                    Key Button                       -->
<!--------------------------------------------------------->
## Key Button

- #### Set Key Button GPIO
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    / {
        ...
        
        // MSI GPIO Keys
        gpio_keys {
            compatible = "gpio-keys";
            pinctrl-names = "default";
            pinctrl-0 = <&pinctrl_gpio_keys>;
    
            key0 {
                label = "KEY0";
                linux,code = <KEY_1>;
                gpios = <&gpio0 0 GPIO_ACTIVE_LOW>;
                debounce-interval = <10>;
            };
    
            key1 {
                label = "KEY1";
                linux,code = <KEY_2>;
                gpios = <&gpio0 1 GPIO_ACTIVE_LOW>;
                debounce-interval = <10>;
            };
    
            key2 {
                label = "KEY2";
                linux,code = <KEY_3>;
                gpios = <&gpio0 2 GPIO_ACTIVE_LOW>;
                debounce-interval = <10>;
            };
    
            key3 {
                label = "KEY3";
                linux,code = <KEY_4>;
                gpios = <&gpio0 3 GPIO_ACTIVE_LOW>;
                debounce-interval = <10>;
            };
    
            key4 {
                label = "KEY4";
                linux,code = <KEY_5>;
                gpios = <&gpio0 4 GPIO_ACTIVE_LOW>;
                debounce-interval = <10>;
            };
        };
    };
    ```
  &nbsp;

  leipzig-msi-5t09-pinctrl.dtsi [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09-pinctrl.dtsi)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09-pinctrl.dtsi)
    ```dts
    / {
        pinctrl: leipzig-pinctrl {
            ...
            
            pinctrl_gpio_keys: gpio_keys {
                function = "gpio0";
                groups = "gpio0_data0", "gpio0_data1", "gpio0_data2", "gpio0_data3", "gpio0_data4";
                bias-pull-up;
                input-enable;
            };
        };
    };
    ```
  &nbsp;


<!--------------------------------------------------------->
<!--                   Light Sensor                      -->
<!--------------------------------------------------------->
## Light Sensor

- #### Set Light Sensor To I2C1
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    &i2c1 {
        ...
  
        // MSI Light Sensor
        ltrf216a@53 {
            compatible = "liteon,ltrf216a";
            reg = <0x53>;
        };
    };
    ```
  &nbsp;



<!--------------------------------------------------------->
<!--                        RTC                          -->
<!--------------------------------------------------------->
## RTC

- #### Set RTC To I2C2
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    &i2c2 {
        ...
  
        rtc@68 {
            compatible = "dallas,ds1337";     // RTC 裝置的兼容性標識
            reg = <0x68>;                     // I2C 地址，符合 DS1337 RTC 的地址
        };
    };
    ```
  &nbsp;

- #### Set PMU (Power Management Unit)
  leipzig-msi-5t09.dts [(./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts)
    ```dts
    &pmu {
        status = "okay";
  
        // MSI disable soc built-in RTC
    //    rtc: sgc-rtc@0 {
    //        /*alarm = <&gpio2 14 0>;*/
    //    };
    
        // MIS externel RTC
        rtc: rtc@68 {

        };
    };
    ```
  &nbsp;


<!--------------------------------------------------------->
<!--            MMC (Multi Media Card) / SD              -->
<!--------------------------------------------------------->
## MMC (Multi Media Card) / SD

- #### MMC0 Disable Write Protect (WP)
    ```dts
    &mmc0 {
        status = "okay";
        //bus-width = <8>;
        bus-width = <4>;
        phy-clkdl = <0>;
        pinctrl-names = "default";
        pinctrl-0 = <&mshc_pins>;
        disable-wp;			// MSI ADD
    };
    ```
  &nbsp;

- #### Add MMC1
    ```dts
    // MSI SDCard
    &mmc1 {
        status = "okay";
        phy-clkdl = <0>;
        disable-wp;
    };
    ```

