# Copyright (c) Meta Platforms, Inc. and affiliates.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""The ESP32-S3-DevKitC-1 with a 2.0-inch ST7789: wired into the build, CI and
the tools like the other boards with the full UI, with its panel drawn as
320x240 landscape from internal-RAM buffers, and its proposed pins kept."""

from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
MUSE = ROOT / 'components/muse'
BOARD = MUSE / 'boards/board_esp32s3_devkitc_st7789.c'
OVERLAY = 'devices/sdkconfig.muse-esp32s3-devkitc-st7789'
NAME = 'ESP32-S3-DevKitC-1 with 2.0-inch ST7789'


class DevkitcSt7789Wiring(unittest.TestCase):
    def test_ci_builds_it(self):
        ci = (ROOT.parent / '.github/workflows/esp32.yml').read_text()
        self.assertIn('board: muse-esp32s3-devkitc-st7789\n', ci)
        self.assertIn('"' + ';devices/sdkconfig.muse;' + OVERLAY + '"', ci)

    def test_overlay_selects_the_board(self):
        overlay = (ROOT / OVERLAY).read_text()
        self.assertIn('CONFIG_IDF_TARGET="esp32s3"', overlay)
        self.assertIn('CONFIG_MUSE_BOARD_ESP32S3_DEVKITC_ST7789=y', overlay)
        self.assertIn('CONFIG_SPIRAM_MODE_OCT=y', overlay)   # the N16R8 module
        self.assertIn('CONFIG_CODEC_DUMMY_SUPPORT=y', overlay)

    def test_kconfig_and_component_rule_know_it(self):
        kconfig = (MUSE / 'Kconfig').read_text()
        self.assertRegex(kconfig, r'config MUSE_BOARD_ESP32S3_DEVKITC_ST7789\b')
        self.assertRegex(kconfig, r'default "esp32s3_devkitc_st7789" if MUSE_BOARD_ESP32S3_DEVKITC_ST7789')
        cmake = (MUSE / 'CMakeLists.txt').read_text()
        self.assertIn('boards/board_esp32s3_devkitc_st7789.c', cmake)
        component = (MUSE / 'idf_component.yml').read_text()
        self.assertIn('\\"esp32s3_devkitc_st7789\\"', component)

    def test_tools_know_it(self):
        board_sh = (ROOT / 'tools/muse/board.sh').read_text()
        self.assertRegex(board_sh, r'\n\s+devkitc-st7789\)\s+profile=esp32s3-devkitc-st7789;\s+target=esp32s3 ;;')
        ports = (ROOT / 'tools/muse/ports.py').read_text()
        self.assertIn('"devkitc-st7789": USJ,', ports)
        self.assertRegex(ports, r'COMMANDS = \([^)]*"devkitc-st7789"')
        avatar = (ROOT / 'tools/muse/avatar.py').read_text()
        self.assertIn(f'"{NAME}": "devkitc-st7789",', avatar)
        self.assertIn(f'.name = "{NAME}",', BOARD.read_text())

    def test_landscape_geometry(self):
        source = BOARD.read_text()
        self.assertIn('#define LCD_H_RES 320', source)
        self.assertIn('#define LCD_V_RES 240', source)
        self.assertIn('esp_lcd_panel_swap_xy(s_panel, true)', source)
        self.assertIn('esp_lcd_panel_mirror(s_panel, true, false)', source)
        self.assertIn('.rotation = ESP_LV_ADAPTER_ROTATE_0', source)
        self.assertIn('#define DRAW_BUF_LINES 8', source)
        self.assertIn('.use_psram = false', source)
        self.assertIn('.require_double_buffer = true', source)

    def test_pins_follow_the_proposal(self):
        source = BOARD.read_text()
        for pin, name in (
            (12, 'LCD_SCLK'), (11, 'LCD_MOSI'), (10, 'LCD_CS'), (9, 'LCD_DC'),
            (8, 'LCD_RST'), (21, 'LCD_BL'), (0, 'BOOT_GPIO'),
            (15, 'AMP_BCLK'), (16, 'AMP_WS'), (7, 'AMP_DOUT'),
            (5, 'MIC_BCLK'), (4, 'MIC_WS'), (6, 'MIC_DIN'),
        ):
            with self.subTest(signal=name):
                self.assertRegex(source, rf'#define {name} GPIO_NUM_{pin}\n')

    def test_no_touch_and_no_power_off(self):
        source = BOARD.read_text()
        self.assertIn('.touch = false', source)
        self.assertIn('.talk_button = "boot"', source)
        self.assertNotRegex(source, r'\n\s*\.power_off =')   # nothing latches this devkit
        self.assertNotIn('esp_lcd_touch', source)


if __name__ == '__main__':
    unittest.main()
