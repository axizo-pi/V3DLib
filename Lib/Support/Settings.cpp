//
// Basic command line handling for the example programs.
//
// This contains common functionality for all examples.
//
///////////////////////////////////////////////////////////////////////////////
#include "Settings.h"
#include "LibSettings.h"
#include "Platform.h"
#include "Support/basics.h"
#include <iostream>
#include <filesystem>

namespace {

/**
 * @brief Get the base filename, without the extension, from a path
 *
 * Source: https://stackoverflow.com/a/8520815
 *
 * In C++17, you can use `stem()`: https://en.cppreference.com/w/cpp/filesystem/path/stem
 */
std::string stem(const char *input) {
  std::string filename(input);

  // Remove directory from the filename if present.
  // Do this before extension removal in case directory has a period character.
  const size_t last_slash_idx = filename.find_last_of("\\/");
  if (std::string::npos != last_slash_idx) {
    filename.erase(0, last_slash_idx + 1);
  }

  // Remove extension if present.
  const size_t period_idx = filename.rfind('.');
  if (std::string::npos != period_idx) {
    filename.erase(period_idx);
  }

  return filename;
}


// ============================================================================
// Settings 
// ============================================================================

const char *blurb = "Example Program\n";


CmdParameters base_params = {
  blurb,
  {{
    "Output Generated Code",
    "-f",
    ParamType::NONE,     // Prefix needed to disambiguate
    "Write representations of the generated code to file.\n"
    "Output goes to text file '<Program name>_code.txt' in current directory"
  }, { 
    "Compile Only",
    "-c",
    ParamType::NONE,
    "Compile the QPU kernel but do not run it.\n"
    "May be ignored for scalar kernels"
  }, {
    "Select run type",
    "-r=",
    {"QPU", "interpreter", "emulator", "debugger"},
    "Run the kernel on the QPU, interpreter or the emulator.\n"
    "Value 'debugger' starts the emulator in debugging mode."
  }, {
    "Disable logging",
    {"-s", "-silent"},
    ParamType::NONE,
    "Do not show the logging output on standard output"
  }, {
    "Performance Counters",
    "-pc",
    ParamType::NONE,
    "Show the values of the performance counters"
  }, {
    "QPU timeout",
    { "-t=", "-timeout="},
    ParamType::POSITIVE_INTEGER,
    "Time in seconds to wait for a result to come back from the QPUs",
    10
  }, {
    "Shared Memory Size",
    { "-m=", "-mem="},
    ParamType::POSITIVE_INTEGER,
    "Size in MB of the shared memory to use",
    V3DLib::LibSettings::heap_size() >> 20 
  }, {
    "Precompile kernels to hex64 format",
    { "-gen-kernels=", "-gk="},
    ParamType::STRING,
    "Output compiled kernels in hex64 format to given file.\n"
    "The output file is in c++ format, so that it can be included in any c++ program.\n"
    "In addition, the parameters type are outputted, so that the kernel invocation can be checked"
  }}
};


CmdParameters numqpu_params = {
  "QPU params",
  {{
    "Num QPU's",
    "-n=",
    INTEGER,
    "Number of QPU's to use. The values depends on the platform being run on:\n"
    "  - vc4 (Pi3+ and earlier), emulator: 1..12 (inclusive)\n"
    "  - vc6 (Pi4)                       : 1 or 8\n"
    "  - vc7 (Pi5)                       : 1..16 (inclusive)\n",
    1
  }, {
    "Max QPU's",
    "-nmax",
    ParamType::NONE,
    "Use the maximum available number of QPU's on the current platform.\n"
    "The maximum number for the VideoCore versions are: "
    "vc4: 12, vc6: 8, vc7: 16\n"
    "This parameter overrides any value set by parameter '-n'"
  }}
};


std::unique_ptr<CmdParameters> params;

CmdParameters &base_params_instance(bool use_numqpus = false) {
  if (!params) {
    CmdParameters *p = new CmdParameters(base_params);

    if (use_numqpus) {
      p->add(numqpu_params);
    }

    params.reset(p);
  }

  return *params;
}


/**
 * @brief Enable logging to default logfile for `V3DLib`.
 */
void enable_log_file() {
  using namespace Log;

  // Only do this if not set yet
  assert(log_dir().empty());
  assert(log_file().empty());

  std::filesystem::path cwd = std::filesystem::current_path() / "log";
  set_log_dir(cwd.string());
  set_log_file("V3DLib.log");
}

}  // anon namespace


namespace V3DLib {

using ::operator<<;  // C++ weirdness

Settings::Settings(CmdParameters *derived_params, bool use_num_qpus) :
  m_derived_params(derived_params),
  m_use_num_qpus(use_num_qpus)
{}


Settings::Settings(std::string const &description, bool use_num_qpus) :
  m_derived_params(nullptr),
  m_use_num_qpus(use_num_qpus)
{
  m_all_params.description(description);
}


/**
 * @brief Process the command line arguments.
 *
 * **NOTE:** This also initialized the file logging for V3DLib.
 */
void Settings::init(int argc, const char *argv[]) {
  name = stem(argv[0]);  // Store the app name
  enable_log_file();     // Start file logging

  // Load the parameter definitions
  if (m_derived_params != nullptr) {
    m_all_params.add(*m_derived_params);
  }
  m_all_params.add(base_params_instance(m_use_num_qpus));

  check_params(m_all_params, argc, argv);
}


std::string Settings::dump() const {
  std::string ret;

  // Log dir and file are actually not part of settings, showing because useful
  ret << Log::dump();

  return ret;
}


void Settings::show_help() {
  std::string ret;

  ret << m_all_params.description() << "\n"
      << "General Parameters:\n"
      << base_params_instance(m_use_num_qpus).params_usage(true)
      << "\n";

  if (m_derived_params != nullptr) {
    ret << "Application Parameters:\n"
        << m_derived_params->params_usage(false)
        << "\n";
  }

  std::cout << ret;
}


/**
 * @brief Parse the params from the commandline.
 * 
 * Also checks the params definition for correctness.
 *
 * Will exit locally if an error occured or help is displayed.
 * In other words, if it returns all is well.
 */
void Settings::check_params(CmdParameters &params, int argc, char const *argv[]) {
#ifdef DEBUG
  static bool called_once = true;
  assert(called_once);
  called_once = false;
#endif  

  if (params.has_errors()) {  // Prob not necessary. Keeping it in for now
    std::cout << params.get_errors();
    exit(CmdParameters::EXIT_ERROR);
  }

  Args args(argc, argv);
  int ret = CmdParameters::EXIT_ERROR;

  //
  // This masks the call to handle_help() in handle_commandline()
  //
  // The init() and reset() calls in handle_commandline() are skipped.
  // TODO check if this is OK
  //
  if (args.has_help()) {
    assert(!params.scan_action(args));  // No actions expected for V3DLib examples
    show_help();
    ret = CmdParameters::EXIT_NO_ERROR;
  } else {
    ret = params.handle_commandline(argc, argv, false);

    if (ret == CmdParameters::ALL_IS_WELL) {
      bool success = init_params() && process();    // Order important
      if (!success) {
        ret = CmdParameters::EXIT_ERROR;
      }
    }
  }

  if (ret != CmdParameters::ALL_IS_WELL) exit(ret);
}


bool Settings::process() {
  auto const &p = m_all_params.parameters();

  output_code  = p["Output Generated Code"]->get_bool_value();
  compile_only = p["Compile Only"]->get_bool_value();
  silent       = p["Disable logging"]->get_bool_value();

  int tmp     = (RunType) p["Select run type"]->get_int_value();
  assert(QPU <= tmp && tmp <= Debugger);
  run_type     = (RunType) tmp;

  show_perf_counters = p["Performance Counters"]->get_bool_value();

  int qpu_timeout  = p["QPU timeout"]->get_int_value();
  LibSettings::qpu_timeout(qpu_timeout);

  precompiled_outfile = p["Precompile kernels to hex64 format"]->get_string_value();
  if (!precompiled_outfile.empty()) {
    compile_only = true;
  }

  if (silent) {
    Log::log_to_cout(false);
  }

  if (m_use_num_qpus) {
    num_qpus    = p["Num QPU's"]->get_int_value();

    if (p["Max QPU's"]->get_bool_value()) {
      setMaxQPUs();
    }

    // Here, it is assumed that interpreter and emulator run vc4 code only.
    // TODO: Examine if this needs to be fixed.
    if (run_type != 0 || Platform::hw::vc4()) {
      if (num_qpus < 0 || num_qpus > 12) {
        printf("ERROR: For vc4 and emulator, the number of QPU's selected must be between 1 and 12 inclusive.\n");
        return false;
      }
    } else if (Platform::hw::vc7()) {
      if (num_qpus < 0 || num_qpus > 16) {
        printf("ERROR: For vc7, the number of QPU's selected must be between 1 and 16 inclusive.\n");
        return false;
      }
    } else {
      if (num_qpus != 1 && num_qpus != 8) {
        printf("ERROR: For vc6, the number of QPU's selected must be 1 or 8.\n");
        return false;
      }
    }
  }

  if (run_type != 0) {
    Log::warn << "Running emulator or interpreter, using main memory.";
    Platform::use_main_memory(true);
  }

  if (compile_only) {
    Log::cdebug << "Only compiling, using main memory.";
    Platform::use_main_memory(true);
  }

  int heap_mem = p["Shared Memory Size"]->get_int_value();
  V3DLib::LibSettings::heap_size(heap_mem << 20);

  return true;
}

}  // namespace V3DLib;
