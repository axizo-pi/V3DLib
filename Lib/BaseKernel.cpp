#include "BaseKernel.h"
#include "vc4/Compile.h"
#include "v3d/Compile.h"
#include "Support/Platform.h"
#include "Emulator/Interpreter.h"  // interpreter()
#include "Emulator/Emulator.h"     // emulate()
#include <ctime>

/**
 * /file
 * Basic Kernel class.
 */

namespace V3DLib {

using ::operator<<;  // C++ weirdness

namespace {

int s_qpu_call_count =0;

//////////////////////////////////////
// TypeList support
//////////////////////////////////////

/**
 * @brief Typelist value to string relation
 *
 * The issue here is that `size_t` has a different (obvious) size for 32 and 64 bits.
 * String representations are used to overcome this.
 */
typedef std::vector<std::pair<std::string, std::size_t>> TypeListTable;

TypeListTable typelist_table = {
  { "Float"     , typeid(V3DLib::Float).hash_code()      },
  { "Float::Ptr", typeid(V3DLib::Float::Ptr).hash_code() },
  { "Int"       , typeid(V3DLib::Int).hash_code()        },
  { "Int::Ptr"  , typeid(V3DLib::Int::Ptr).hash_code()   }
};


std::string type_to_str(std::size_t type) {
  for (auto const &p : typelist_table) {
    if (type == p.second) {
      return p.first;
    }
  }

  Log::cerr << "type_to_str() string not found for type " << type << thrw;
  return "";
}


std::size_t str_to_type(std::string str) {
  for (auto const &p : typelist_table) {
    if (str == p.first) {
      return p.second;
    }
  }

  Log::cerr << "str_to_type() type not found for string '" << str << "'" << thrw;
  return 0;
}


std::vector<std::size_t> str_to_type(std::vector<std::string> const &str_list) {
  std::vector<std::size_t> ret;
  for (auto const &str : str_list) {
    ret.push_back(str_to_type(str));
  }
  return ret;
}


/**
 * @brief Generate the typelist
 *
 * @param typelist   list of type data values to output.
 * @param cpp_format if `true, generate C++ output; if `false` (default), generate for dump output.
 */
std::string dump_typelist(std::vector<std::size_t> const &typelist, bool cpp_format = false) {
/*  
  if (cpp_format) {
    Log::warn << "TypeListTable:";
    for (auto const &p : typelist_table) {
      Log::warn << "{" << p.first << ", " << p.second << "}";
    }
  }
*/
  std::string ret;

  for (int i = 0; i < (int) typelist.size(); ++i) {
    if (cpp_format) {
      ret << "  \"" << type_to_str(typelist[i]) << "\"";

      if (i < (int) typelist.size() - 1) {
        ret << ",\n";
      } else {
        ret << "\n";
      }

    } else {
      ret << typelist[i] << "ul"
          << " (" << type_to_str(typelist[i]) << ")"
          << ", ";
    }
  }

  return ret;
}

}  // anon namespace


BaseKernel::BaseKernel(BaseSettings const &settings) :
  m_settings(settings),
  m_qpu_timer("QPU timer")
{}


bool BaseKernel::has_compile() const { return m_compile.get() != nullptr; }


V3DLib::Compile const &BaseKernel::compile() const {
  assert(m_compile != nullptr);
  return *m_compile;
}


V3DLib::Compile &BaseKernel::compile() {
  assert(m_compile != nullptr);
  return *m_compile;
}


/**
 * @brief Determine which kernel (VideoCore type) to run
 *
 * **NOTE**: This changes the internal state.
 */
VCType BaseKernel::determine_kernel() {

  VCType select_kernel = VCType::UNKNOWN;

#ifdef V3D_ALLOW_INTERPRET
  select_kernel = Platform::hw::type();
#else
  if (m_settings.run_type != QPU) {
    select_kernel = VCType::vc4;
  }

  if (!m_settings.compile_only) {
    if (Platform::use_main_memory() && m_settings.run_type == QPU) {
      static int warn_count = 0;

      if (warn_count == 0) {
        warn << "Main memory selected in QPU mode, running on emulator instead of QPU. "
             << "This also applies to subsequent calls.";
        warn_count++;
      }

      m_settings.run_type = Emulator;
      select_kernel = VCType::vc4;
    }
  }

  if (m_settings.run_type != QPU) {
    select_kernel = VCType::vc4;
  } else {
    select_kernel = Platform::hw::type();
  }
#endif

  assert(select_kernel != VCType::UNKNOWN);
  return select_kernel;
}


VCType BaseKernel::init_compile_struct() {
  assert(m_compile.get() == nullptr);

  VCType select_kernel = determine_kernel();

  if (select_kernel == VCType::vc4) {
    Platform::compile::start(select_kernel);  // TODO Check compile::done() called at end
    m_compile.reset(new vc4::Compile);
  } else {
    Platform::compile::start(select_kernel);
    m_compile.reset(new v3d::Compile);
  }

  return select_kernel;
}


bool BaseKernel::has_errors() const {
 return compile().has_errors();
}


std::string BaseKernel::dump() {
  return compile().dump();
}


/**
 * @brief Set the number of QPU's to run for the current kernel.
 *
 * Default: 1 QPU.
 * The maximum number of QPU's is hardware dependent, see BaseKernel::setMaxQPUs().
 */
BaseKernel &BaseKernel::setNumQPUs(int n) {
  m_settings.num_qpus = n;
  return *this;
}


/**
 * @brief Set the number of QPU's to run to the maximum value for the current kernel.
 *
 * The maximum number of QPU's is hardware dependent:
 *
 * - `vc4`: 12 QPU's
 * - `vc6`: 8 QPU's
 * - `vc7`: 16 QPU's
 */
BaseKernel &BaseKernel::setMaxQPUs() {
  m_settings.setMaxQPUs();
  return *this;
}


/**
 * @brief Call the best run option from previous depending on settings and compile options
 *
 * ==================================================
 * Notes
 * -----
 *
 * - Profiling: For v3d, practically all time goes into the
 *   underlying call `submit_csd(). The overhead of the encompassing
 *   code is about 1%.
 */
void BaseKernel::run(bool wait_complete) {
  //cdebug << "Called BaseKernel::run()";
  assert(m_compile.get() != nullptr);

  if (Platform::use_main_memory()) {
#ifdef V3D_ALLOW_INTERPRET
    if (m_settings.run_type == QPU) {
      warn << "Main memory selected in QPU mode, running on emulator instead of QPU.";
      m_settings.run_type = Emulator;
    }
#else
    if (compile().is_v3d()) {
       if (!m_settings.compile_only) {
        fatal("Main memory selected in QPU mode and not compiled for vc4, can not run.");
      }
    } else {
      // This is also tested in `compile_init()`. However this version is called
      // outside of unit tests.
      if (!m_settings.compile_only && (m_settings.run_type == QPU)) {
        warn << "Main memory selected in QPU mode, running on emulator instead of QPU.";
        m_settings.run_type = Emulator;
      }
    }
#endif
  }

  bool do_execute = true;

  if (m_settings.compile_only) {
    // A kernel can be called multiple times, show warning only on first attempt
    static bool showed_msg = false;

    if (!showed_msg) {
      warn << "BaseKernel::run(): Compile-only selected, not running.";
      showed_msg = true;
    }

    do_execute = false;
  }

  if (do_execute) {
    m_settings.startPerfCounters();

    switch (m_settings.run_type) {
      case 0: qpu(wait_complete); break;
      case 1: interpret();        break;
      case 2: emu();              break;
      case 3: emu(true);          break;
    }

    m_settings.stopPerfCounters();
  }
}


/**
 * Invoke the emulator
 *
 * The emulator runs vc4 code.
 */
void BaseKernel::emu(bool do_debug) {
  if (m_settings.compile_only) return;

  if (compile().has_errors()) {
    warn << "Not running on emulator, there were errors during compile.";
    return;
  }

  assertq(compile().kernel_type() == VCType::vc4, "Can not run interpreter for v3d");
  assert(uniforms.size() != 0);

  Platform::emulate::start(compile().kernel_type());

  emulate(
    numQPUs(),
    compile().code_struct(),
    compile().numVars(),
    uniforms,
    getBufferObject(),
    do_debug
  );

  Platform::emulate::done();
}


/**
 * Invoke the interpreter
 */
void BaseKernel::interpret() {
  assert(!uniforms.empty());
  assert(!m_settings.compile_only);    // Paranoia

  if (compile().has_errors()) {
    cerr << "Not running interpreter, there were errors during compile.";
    return;
  }

#ifdef V3D_ALLOW_INTERPRET
  warn << "interpret allowing v3d";

  warn << "interpret() "
       << "is_v3d: "  << compile().is_v3d() << " (" << compile().kernel_type_str() << "), "
       << "run_vc4: " << Platform::run_vc4();
#else
  assertq(compile().kernel_type() == VCType::vc4, "Can not run interpreter for v3d");
#endif


  Platform::emulate::start(compile().kernel_type());

  interpreter(
    numQPUs(),
    compile().code_struct(),
    compile().numVars(),
    uniforms,
    getBufferObject()
  );

  Platform::emulate::done();
}


/**
 * Invoke kernel on physical QPU hardware
 */
void BaseKernel::qpu(bool wait_complete) {
  bool do_execute = true;
  std::string err;

  if (m_settings.compile_only) {
    err << "BaseKernel::qpu(): Compile-only selected, not running.";
    do_execute = false;
  } else
  if (compile().is_v3d() && Platform::hw::type() == VCType::vc4) {
    err << "BaseKernel::qpu(): Trying to run v3d code on vc4 platform, not running.";
    do_execute = false;
  } else
  if (!compile().is_v3d() && Platform::hw::type() != VCType::vc4) {
    err << "BaseKernel::qpu(): Trying to run vc4 code on v3d platform, not running.";
    do_execute = false;
  }

  if (!do_execute) assert(!err.empty());
  assertq(do_execute, err);

  s_qpu_call_count++;
  m_qpu_timer.start();
  compile().invoke(numQPUs(), uniforms, wait_complete);
  m_qpu_timer.stop();
  //Log::info << m_qpu_timer.dump(false);
}


void BaseKernel::wait_complete() { compile().wait_complete(); }


int BaseKernel::qpu_call_count() {
  return s_qpu_call_count;
}


std::string BaseKernel::compile_info() const {
  std::string ret;

  ret << "\n"
      << "Compile info\n"
      << "============\n";

  if (!has_compile()) {
    ret << "No compile member enabled\n\n";
  } else {
    ret << compile().kernel_type_str() << ":\n";
  }

  ret << compile().compile_info() << "\n\n";

  return ret;
}


std::string BaseKernel::info() const {
  std::string ret;

  if (has_compile() ) {
    ret << "  " << compile().kernel_type_str() << " kernel: "
        << compile().kernel_size() << " instructions\n";
  } else {
    ret << "  compile member not present\n";
  }

  return ret;
}


/**
 * @brief Make the hex64 output for all kernel types.
 */
void BaseKernel::generate_kernels(std::function<void()> f) {
  //Log::warn << "Called generate_kernels()";
  std::string ret;
  Platform::use_main_memory(true);

  //
  // Output header with generation date
  //
  std::time_t t = std::time(0);   // Get the time now
  std::tm* now = std::localtime(&t);
  char buffer[256];
  strftime(buffer, sizeof(buffer), "%Y%m%d %H:%M:%S", now);

  ret << "//\n"
      << "// This file is generated! Editing it directly is a bad idea.\n"
      << "//\n"
      << "// Hex representation of kernels for all VideoCores.\n"
      << "//\n"
      << "// Generation date: " << buffer << "\n"
      << "//\n"
      << "#include \"BaseKernel.h\"  // struct generated_kernels\n"
      << "\n"
      << "V3DLib::generated_kernels kernels = {\n"
      << "{\n"
      << "  // kernel hex output for vc4\n";

  std::unique_ptr<Compile> compile;

  Platform::compile::start(VCType::vc4);
  compile.reset(new vc4::Compile);
  compile->compile(f);
  ret << compile->dump_kernel_hex();
  m_typelist.clear();                 // typelist is filled 3 times here, need to clear the interim values

  ret << "}, {\n"
      << "  // kernel hex output for vc6\n";

  Platform::compile::start(VCType::vc6);
  compile.reset(new v3d::Compile);
  compile->compile(f);
  ret << compile->dump_kernel_hex();
  m_typelist.clear();

  ret << "}, {\n"
      << "  // kernel hex output for vc7\n";

  Platform::compile::start(VCType::vc7);
  compile.reset(new v3d::Compile);
  compile->compile(f);
  ret << compile->dump_kernel_hex();

  Platform::compile::done();

  ret << "}, {\n";

  //
  // Generate the typelist
  //
  Log::info << "Types: " << dump_typelist(m_typelist);

  ret << "  // Generated typelist\n"
      << dump_typelist(m_typelist, true)
      << "}\n};\n";

  m_typelist.clear();
  Platform::use_main_memory(false);
  m_generated_kernels = ret;
}


std::string BaseKernel::generated_kernels() const {
  if (m_generated_kernels.empty()) {
    return "m_generated_kernels is empty";
  }

  return m_generated_kernels;
}


void BaseKernel::load_kernel(struct generated_kernels const &kernels) {
  VCType select_kernel =  init_compile_struct();
  auto &code = compile().code_struct().code();

  warn << "code size pre: " << code.size() << ", "
       << "typelist pre: "  << m_typelist.size();

  switch (select_kernel) {
    case VCType::vc4:
      code.copyFrom(kernels.vc4, true);
      break;
    case VCType::vc6:
      code.copyFrom(kernels.vc6, true);
      break;
    case VCType::vc7:
      code.copyFrom(kernels.vc7, true);
      break;
    case VCType::UNKNOWN:
    default:
      cerr << "load_kernel() Unknown VCType" << thrw;
  }

  assert(!kernels.typelist.empty());
  m_typelist = str_to_type(kernels.typelist);

  warn << "code size post: " << code.size() << ", "
       << "typelist post: "  << m_typelist.size();
}

}  // namespace V3DLib
