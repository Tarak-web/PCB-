#include "wifi_board.h"
#include "audio/codecs/es8311_audio_codec.h"
#include "display/lcd_display.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "led/single_led.h"

#include <esp_log.h>
#include <driver/i2c_master.h>
#include <driver/spi_common.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_lcd_panel_ops.h>
#include <driver/touch_pad.h>
#include <freertos/timers.h>

#define TAG "XiaozhiS3Custom"

class TouchButton {
public:
    using Callback = std::function<void()>;

    TouchButton(touch_pad_t channel, float threshold_percent = 0.05) 
        : channel_(channel), threshold_percent_(threshold_percent) {
        static bool s_initialized = false;
        if (!s_initialized) {
            touch_pad_init();
            touch_pad_set_fsm_mode(TOUCH_FSM_MODE_TIMER);
            touch_pad_fsm_start();
            s_initialized = true;
        }
        
        touch_pad_config(channel);
        
        timer_ = xTimerCreate("TouchBtn", pdMS_TO_TICKS(50), pdTRUE, this, [](TimerHandle_t t) {
            auto* self = (TouchButton*)pvTimerGetTimerID(t);
            self->Update();
        });
        xTimerStart(timer_, 0);
    }

    void OnClick(Callback cb) { on_click_ = cb; }

private:
    touch_pad_t channel_;
    float threshold_percent_;
    TimerHandle_t timer_;
    Callback on_click_;
    bool pressed_ = false;
    uint32_t baseline_ = 0;
    int init_count_ = 0;

    void Update() {
        uint32_t value = 0;
        touch_pad_read_raw_data(channel_, &value);
        
        if (init_count_ < 20) { // Calibrate for 1 second (20 * 50ms)
            if (init_count_ == 0) baseline_ = value;
            else baseline_ = (baseline_ * 0.9) + (value * 0.1);
            init_count_++;
            return;
        }

        // Simple threshold logic
        // Assuming value changes significantly when touched.
        // Calculate absolute difference
        int32_t diff = (int32_t)value - (int32_t)baseline_;
        uint32_t abs_diff = abs(diff);
        uint32_t threshold = baseline_ * threshold_percent_;

        if (abs_diff > threshold) {
             if (!pressed_) {
                 pressed_ = true;
                 // Press down
             }
        } else {
             if (pressed_) {
                 pressed_ = false;
                 if (on_click_) on_click_();
             }
             // Update baseline slowly when not pressed
             baseline_ = (baseline_ * 0.99) + (value * 0.01);
        }
    }
};

class XiaozhiS3Custom : public WifiBoard {
private:
    i2c_master_bus_handle_t codec_i2c_bus_;
    Button boot_button_;
    TouchButton touch_btn_1_;
    TouchButton touch_btn_2_;
    TouchButton touch_btn_3_;
    LcdDisplay* display_;

    void InitializeI2c() {
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,
            .scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags = {
                .enable_internal_pullup = 1,
            },
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_cfg, &codec_i2c_bus_));
    }

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_SPI_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_SPI_SCK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeButtons() {
        // Boot button (GPIO0)
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });

        // Touch Button 1 (GPIO1 -> TOUCH1) - Volume Down
        touch_btn_1_.OnClick([this]() {
            auto codec = GetAudioCodec();
            int vol = codec->output_volume();
            vol = std::max(0, vol - 10);
            codec->SetOutputVolume(vol);
            ESP_LOGI(TAG, "Volume Down: %d", vol);
        });

        // Touch Button 2 (GPIO2 -> TOUCH2) - Volume Up
        touch_btn_2_.OnClick([this]() {
            auto codec = GetAudioCodec();
            int vol = codec->output_volume();
            vol = std::min(100, vol + 10);
            codec->SetOutputVolume(vol);
            ESP_LOGI(TAG, "Volume Up: %d", vol);
        });

        // Touch Button 3 (GPIO3 -> TOUCH3) - Toggle Chat
        touch_btn_3_.OnClick([this]() {
            auto& app = Application::GetInstance();
            app.ToggleChatState();
            ESP_LOGI(TAG, "Toggle Chat");
        });
    }

    void InitializeDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;
        
        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_SPI_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = 2;
        io_config.pclk_hz = 40 * 1000 * 1000; // 40MHz safe for ST7789
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.bits_per_pixel = 16;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panel_io, &panel_config, &panel));
        
        esp_lcd_panel_reset(panel);
        esp_lcd_panel_init(panel);
        esp_lcd_panel_invert_color(panel, true);
        esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY);
        esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y);
        
        display_ = new SpiLcdDisplay(panel_io, panel,
                                    DISPLAY_WIDTH, DISPLAY_HEIGHT, 
                                    DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, 
                                    DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

public:
    XiaozhiS3Custom() : 
        boot_button_(BOOT_BUTTON_GPIO),
        touch_btn_1_(TOUCH_PAD_NUM1),
        touch_btn_2_(TOUCH_PAD_NUM2),
        touch_btn_3_(TOUCH_PAD_NUM3) {
        InitializeI2c();
        InitializeSpi();
        InitializeDisplay();
        InitializeButtons();
        // Backlight is shared with PA, so we might need to be careful. 
        // But usually setting it to 100% brightness (high) enables the PA too.
        GetBacklight()->SetBrightness(100);
    }

    virtual AudioCodec* GetAudioCodec() override {
        static Es8311AudioCodec audio_codec(
            codec_i2c_bus_, 
            I2C_NUM_0, 
            AUDIO_INPUT_SAMPLE_RATE, 
            AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, 
            AUDIO_I2S_GPIO_BCLK, 
            AUDIO_I2S_GPIO_WS, 
            AUDIO_I2S_GPIO_DOUT, 
            AUDIO_I2S_GPIO_DIN,
            AUDIO_CODEC_PA_PIN, 
            AUDIO_CODEC_ES8311_ADDR);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display_;
    }
    
    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(XiaozhiS3Custom);
