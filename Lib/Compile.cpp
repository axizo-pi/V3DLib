#include "Compile.h"
#include "Source/Lang.h"         // comment()
#include "Support/Platform.h"
#include <sstream>
#include <iomanip>

namespace V3DLib {

using ::operator<<;  // C++ weirdness

Compile::Compile() {
  m_code_struct = new CodeStruct;
}


/**
 * @brief class dtor
 *
 * Thankfully, this is also called after derived virtual dtor's.
 */
Compile::~Compile() {
  //warn << "Called Compile base dtor";
  delete m_code_struct;
}


std::string Compile::kernel_type_str() const {
  return Platform::vc_type_str(kernel_type());
}


CodeStruct &Compile::code_struct() {
  assert(m_code_struct != nullptr);
  return *m_code_struct;
}


CodeStruct const &Compile::code_struct() const {
  assert(m_code_struct != nullptr);
  return *m_code_struct;
}


/**
 * @brief Entry point for compilation of source code to target code.
 *
 * This method exists to handle thrown exceptions.
 */
void Compile::compile(std::function<void()> create_ast) {
  try {
    cdebug << "Compile::compile() compiling for: " << kernel_type_str();
    create_ast();
    compile_intern();

    m_numVars = VarGen::count();
  } catch (Exception const &e) {
    // Catches (at least) "FATAL: Failed to allocate vc4 shared memory."

    std::string e_msg = e.what();
    Log::warn << "Exception caught: " << e_msg;

    std::string msg = "Exception occurred during compilation: ";
    msg << e_msg;

    clearStack();

    if (e_msg.compare(0, 5, "ERROR") == 0) {
      m_errors << msg;
    } else {
      throw;  // Must be a fatal()
    }
  } catch (std::runtime_error const &e) {
    clearStack();
    m_errors << e.what();
  } catch (...) {
    std::string msg = "Unknown exception occurred during compilation";
    Log::cerr << msg;
    m_errors << msg;
  }

  handle_errors();
}


/**
 * Reset the state for compilation
 *
 */
void Compile::init_compile() {
  auto &cs = code_struct();

  cs.init();
  VarGen::reset();
  resetFreshLabelGen();

  // Initialize reserved general-purpose variables.
  // Assignment to Int are required; unit tests fail otherwise.
  Int qpuId    = getUniformInt();  comment("QPU id");
  Int qpuCount = getUniformInt();  comment("Num QPUs");
  
  init_uniforms();  // v3d only
}


std::string Compile::compile_info() const {
  std::string ret;

  ret << "  compile num generated variables: " << numVars() << "\n"
      << "  num compile errors             : " << m_errors.size();

  return ret;
}


/**
 * @return true if errors present, false otherwise
 */
bool Compile::handle_errors() {
  if (m_errors.empty()) return false;
  Log::cout_timestamp ts(false);

  std::string buf;
  buf << "\n\nErrors encountered during compilation and/or encoding:\n";

  for (auto const &err : m_errors) {
    buf << "  * " << err << "\n";
  }

  buf << "Not running the kernel\n";

  cerr << buf;

  return true;      
}


/**
* @brief Output a human-readable representation of the source and target code.
*
* @param filename  if specified, print the output to this file. Otherwise, print to stdout
*/
std::string Compile::dump() {
  auto &cs = code_struct();
  std::string ret;

  if (has_errors()) {
    ret << "=== There were errors during compilation, the output here is likely incorrect or incomplete  ===\n"
        << "=== Encoding and displaying output as best as possible                                       ===\n"
        << "\n\n";
  }

  ret << "Opcodes for " << kernel_type_str() << "\n"
      << "===============\n"
      << emit_opcodes()
      << "\n";

  ret << "Source for " << kernel_type_str() << "\n"
      << "===============\n"
      << cs.m_body.dump()
      << "\n"

      << "Target for " << kernel_type_str() << "\n"
      << "===============\n";

  if (cs.m_targetCode.empty()) {
    ret << "<Empty>\n";
  } else {
    ret << cs.m_targetCode.dump();
  }

  return ret;
}


std::string Compile::dump_kernel_hex() {
  assert(!has_errors());
  assert(m_code_struct != nullptr);

  allocate(); // For v3d
  auto const &code = m_code_struct->code();

  std::stringstream ret;

  for (int i = 0; i < (int) code.size(); ++i) {
    auto val = code[i];
    ret << "  0x" << std::setfill('0') << std::setw(16) << std::hex << val;

    bool is_last = (i == (int) (code.size() - 1));
    if (!is_last) ret << ",";

    auto o = opcode(i);
    if (!o.empty()) {
      if (is_last) ret << " ";
      ret << "  // " << o;
    }

    ret << "\n";
  }

  return ret.str();
}

}  // namespace V3DLib
