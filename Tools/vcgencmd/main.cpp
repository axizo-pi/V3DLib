#include "vcgencmd.h"
#include "basics.h"
#include "gstring.h"
#include <iostream>
#include <vector>
#include <cassert>
#include <string.h>
/**
 * This tool is an examination into determining useful stuff under 'vcgencmd commands'.
 *
 * NOTE: current handles vcgencmd output from vc4; it is very likely that v3d output is different.
 *       TODO: handle this.
 *
 * Derived from: https://github.com/raspberrypi/utils/blob/master/vcgencmd/vcgencmd.c
 */

namespace {

int mb;

//
// Commands returned by 'vcgencmd commands'.
//
// Where possible, args taken from 'man vcgencmd'.
// Other source: https://github.com/ericlagergren/pi-stats/blob/master/pi-stats.cpp
//
std::vector<std::string> cmdline_commands = {
// commands
// set_logging           //requires unknown param
// "bootloader_config",  // returns empy string 
// "bootloader_version", // returns 'unknown'
// "cache_flush",        // returns nothing, might be an actual command

// possible options for type are AGIF, FLAC, H263, H264, MJPA, MJPB, MJPG, MPG2, MPG4, MVC0, PCM, THRA, VORB, VP6, VP8, WMV9, WVC1.
//"codec_enabled H264",

// Options: arm gpu malloc_total malloc reloc_total reloc
// gpu is the only useful one IMHO
"get_mem arm",           // Known to be incorrect. Better: 'cat /proc/meminfo' (plenty of output values here)

"get_rsts",  
"get_hvs_asserts",
"get_throttled",         // Output is a bitmask, TODO perhaps elaborate. Undervoltage at least is useful
"pmicrd",
//"pmicwr",              // Requires params
"read_ring_osc",
"version",
"readmr",
// "otp_dump",           // Multiline output, looks like mem dump
// "set_vll_dir",        // Needs params
// "set_backlight",      // Needs params
"get_lcd_info",

// returns: usage: arbiter [ status | algorithm <arbiter> <credit|priority|hybrid|delayed> | set <block> <priority> ]
//"arbiter status",      // Multiline output, don't see a use

"test_result",           // Empty output
"get_camera",
// enable_clock          // Skipping, looks like command
"scaling_kernel",
"scaling_sharpness",
"hdmi_ntsc_freqs",
// hdmi_adjust_clock     // Skipping, looks like command
"hdmi_status_show",
"hvs_update_fields",
"pwm_speedup",
// "force_audio",        // Requires params
"hdmi_stream_channels",
"hdmi_channel_map",
//display_power          // Skipping, command to turn display on/off
"memtest",
"dispmanx_list",
//"schmoo"               // Empty output
//"render_bar",          // Requires params
//"disk_notify"          // Requires params
//"inuse_notify"         // Requires params
"sus_suspend",
"sus_status",
"sus_is_enabled",
//"sus_stop_test_thread" // Empty output
"egl_platform_switch",
//"mem_validate"         // Empty ouput
"mem_oom",
"mem_reloc_stats",
"hdmi_cvt",
"hdmi_timings",
//"file",                // 'no command specified"
//"vcos",                // 'no command specified"
//"ap_output_control",   // "Invalid arguments"
//"ap_output_post_processing",  // "Invalid arguments"
//"vchi_test_init",      // "Invalid arguments"
//"vchi_test_exit",      // "Invalid arguments"
//"pm_set_policy",       // "Invalid arguments"
"pm_get_status",
//"pm_show_stats"        // "Invalid arguments"
// pm_start_logging      // Skipping, looks like command
// pm_stop_logging       // Skipping, looks like command
// "vctest_memmap",      // Multiline line, looks indeed like memmap
// vctest_start          // Skipping, looks like command
// vctest_stop,          // Skipping, looks like command
// "vctest_set",         // Empty output
// "vctest_get"          // Empty output
};

std::vector<std::string> cmdline_useful = {
"get_mem gpu",

// Options: arm core h264 isp v3d uart pwm emmc pixel vec hdmi dpi
"measure_clock arm",
"measure_clock core",
"measure_clock v3d",

"measure_temp",
"measure_volts core",  // Options: core sdram_c sdram_i sdram_p

//
// TODO: Useful, expand
//
// "get_config",       // returns get_config [config|int|str]
//"get_config int",    // Handled separately multiline output with potentialy useful stuff
"get_config str"    // multiline, less useful
};


std::string multiline(std::string const &str) {
  if (!string::contains(str, "\n")) return str;
  return "\n" + string::indent(str, 2);
}

} // anon namespace


std::string command(std::string const &in_cmd) {
  char input[MAX_STRING] = {};
  char result[MAX_STRING] = {};

  strcpy(input, in_cmd.c_str());
  int ret = gencmd(mb, input, result, sizeof result);
  if (ret != 0) {
    std::cout << "gencmd with command '" << in_cmd << "' returned: " << ret << std::endl;
  }
  //assert(ret == 0);

  return result;
}


/**
 * @brief Determine anything that is useful and usable from the commands.
 */
void show_commands(bool do_all = true) {
  if (do_all) {
    std::cout << "All Commands\n"
              << "============" << std::endl;

    for (auto const &cmd : cmdline_commands) {
      std::cout << cmd << ": " << multiline(command(cmd)) << std::endl;
    }
  }

  std::cout << "\n"
            << "Useful Commands\n"
            << "===============" << std::endl;

  for (auto const &cmd : cmdline_useful) {
    std::cout << cmd << ": " << multiline(command(cmd)) << std::endl;
  }
}

std::vector<std::string> get_config_keys = {
//aphy_params_current
"arm_64bit",
"arm_boost",
"arm_freq",
"arm_freq_min",
//audio_pwm_mode
//auto_initramfs
//camera_auto_detect
//config_hdmi_boost
"core_freq",
//desired_osc_freq
//desired_osc_freq_boost
//disable_commandline_tags
//disable_fw_kms_setup
"disable_l2cache",
//disable_overscan
//display_auto_detect
//display_hdmi_rotate
//display_lcd_rotate
//dphy_params_current
//dvfs enable_tvout
//enable_uart
//force_eeprom_read
//force_ethernet_phy_address
//force_pwm_open
//framebuffer_ignore_alpha
//framebuffer_swap
"gpu_freq",
//hdmi_enable_4kp60
//init_uart_clock
//initial_turbo
//lcd_framerate
//max_framebuffers
//over_voltage_avs
//over_voltage_avs_boost
//pause_burst_frames
//pciex4_reset
//pmic_turbo_threshold
//program_serial_random
//sdram_freq
"total_mem"
//hdmi_force_cec_address:0
//hdmi_force_cec_address:1
//hdmi_pixel_freq_limit:0
//hdmi_pixel_freq_limit:1
};


bool key_present(std::string const &in_key) {
  for (auto const &key: get_config_keys) {
    if (in_key == key) return true;
  }

  return false;
}


void show_get_config() {
  std::cout << "\n"
            << "get_config useful commands\n"
            << "==========================" << std::endl;

  std::string buf = command("get_config int");
  auto lines = string::split(buf, "\n");

  buf.clear();
  for (auto const &line: lines) {
    auto key_value = string::split(line, "=");
    assert(key_value.size() == 2);

    if (key_present(key_value[0])) {
      buf << "  " << key_value[0] << " = " << key_value[1] << "\n";
    }
  }

  std::cout << buf << std::endl;
}


int main(int argc, char *argv[]) {
  mb = mbox_open();

  show_commands(false);
  show_get_config();

  mbox_close(mb);

  return 0;
}
