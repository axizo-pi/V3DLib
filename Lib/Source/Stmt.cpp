#include "Stmt.h"
#include "Support/basics.h"
#include "Support/Helpers.h"
#include "vc4/DMA/DMA.h"
#include "LibSettings.h"

namespace V3DLib {

using ::operator<<;  // C++ weirdness
using namespace string;

namespace {

typedef std::vector<std::pair<Stmt::Tag, std::string>> TagList;

TagList tag_list = {
  { Stmt::SEQ,              "SEQ" },
  { Stmt::WHERE,            "WHERE" },
  { Stmt::WHILE,            "WHILE" },
  { Stmt::FOR,              "FOR" },
  { Stmt::GATHER_PREFETCH,  "GATHER_PREFETCH" },
  { Stmt::LOAD_RECEIVE,     "LOAD_RECEIVE" },
  { Stmt::SET_READ_STRIDE,  "SET_READ_STRIDE" },
  { Stmt::SET_WRITE_STRIDE, "SET_WRITE_STRIDE" },
  { Stmt::SEND_IRQ_TO_HOST, "SEND_IRQ_TO_HOST" },
  { Stmt::SETUP_VPM_READ,   "SETUP_VPM_READ" },
  { Stmt::SETUP_VPM_WRITE,  "SETUP_VPM_WRITE" },
  { Stmt::SETUP_DMA_READ,   "SETUP_DMA_READ" },
  { Stmt::SETUP_DMA_WRITE,  "SETUP_DMA_WRITE" },
  { Stmt::DMA_READ_WAIT,    "DMA_READ_WAIT" },
  { Stmt::DMA_WRITE_WAIT,   "DMA_WRITE_WAIT" },
  { Stmt::DMA_START_READ,   "DMA_START_READ" },
  { Stmt::DMA_START_WRITE,  "DMA_START_WRITE" },

  { Stmt::SEMA_INC,         "SEMA_INC" },
  { Stmt::SEMA_DEC,         "SEMA_DEC" },
  { Stmt::BARRIER,          "BARRIER" }
};


/**
 * @brief Convert a statement tag to string representation
 */
std::string tag_to_string(Stmt::Tag tag) {
  for (auto const &p : tag_list) {
    if (tag == p.first) return p.second;
  }

  cerr << "tag_to_string() could not find string for tag " << tag << thrw;
  return "";
}

}  // anon namespace


// ============================================================================
// Class Stmt
// ============================================================================

Stmt::~Stmt() {}

std::string Stmt::dump() const { return disp_intern(0, false); }

std::string Stmt::dump(bool show_comments, int indent) const {
  return disp_intern(indent, show_comments);
}


void Stmt::append(Array const &rhs) {
  if (tag != SEQ) {
    Ptr s0;
    s0.reset(new Stmt(*this));
    auto tmp = Stmt::create(SEQ);
    tmp->m_stmts_a << s0;
    *this = *tmp;
  }

  m_stmts_a << rhs;
}


void Stmt::cond(CExpr::Ptr cond) {
  m_cond = cond;
}


BExpr::Ptr Stmt::where_cond() const {
  assert(tag == WHERE);
  assert(m_where_cond.get() != nullptr);
  return m_where_cond;
}


void Stmt::where_cond(BExpr::Ptr cond) {
  assert(tag == WHERE);
  assert(m_where_cond.get() == nullptr);  // Don't reassign
  m_where_cond = cond;
}


Expr::Ptr Stmt::lhs() const { return m_exp_a; }
void Stmt::lhs(Expr::Ptr val) { m_exp_a = val; }
Expr::Ptr Stmt::rhs() const { return m_exp_b; }
void Stmt::rhs(Expr::Ptr val) { m_exp_b = val; }


Expr::Ptr Stmt::assign_lhs() const {
  assert(tag == ASSIGN);
  assert(m_exp_a.get() != nullptr);
  return lhs();
}


Expr::Ptr Stmt::assign_rhs() const {
  assert(tag == ASSIGN);
  assert(m_exp_b.get() != nullptr);
  return rhs();
}


Expr::Ptr Stmt::address() {
  assert(tag == LOAD_RECEIVE);
  assert(m_exp_a.get() != nullptr);
  assert(m_exp_b.get() == nullptr);
  return m_exp_a;
}


bool Stmt::check_blocks() const {
  // then and else blocks may not both be empty
  if (m_stmts_a.empty() && m_stmts_b.empty()) {
    cerr << "check_blocks both a and b empty"; 
    return false;
  }

  if (!m_stmts_a.empty()) {
    for (int i = 0; i < (int) m_stmts_a.size(); i++) {
      if (!m_stmts_a[i]) {
        warn << "check_blocks a fails at i: " << i;
        return false;
      }
    }
  }

  if (!m_stmts_b.empty()) {
    for (int i = 0; i < (int) m_stmts_b.size(); i++) {
      if (!m_stmts_b[i]) {
        warn << "check_blocks b fails at i: " << i;
        return false;
      }
    }
  }

  return true;
}


/**
 * @brief Return then block, if any.
 */
Stmt::Array const &Stmt::then_block(bool do_assert) const {
  assert(!do_assert || check_blocks());
  return m_stmts_a;
}


bool Stmt::else_block_empty() const {
  return m_stmts_b.empty();
}


Stmt::Array const &Stmt::body() const {
  assertq(tag == SEQ || tag == WHILE || tag == FOR,
    "Body-statement only valid for SEQ, WHILE and FOR");

  if (m_stmts_a.empty() || !m_stmts_b.empty()) {
    warn << "body for tag " << tag_to_string(tag) << " must have then-block and no else-block"
         << thrw;
  }

  assert(check_blocks());  // Probably superfluous
  return m_stmts_a;
}


Stmt::Array const &Stmt::else_block() const {
  assertq(tag == IF || tag == WHERE, "Else-statement only valid for IF and WHERE");
  // where and else stmt may not both be empty
  assert(!m_stmts_a.empty() || !m_stmts_b.empty());

  return m_stmts_b;
}


/**
 * @return true if block successfully added, false otherwise
 */
bool Stmt::then_block(Array const &in_block) {
  if ((tag == Stmt::IF || tag == Stmt::WHERE ) && m_stmts_a.empty()) {
    //warn << "then_block adding in_block:" << in_block.dump();
    m_stmts_a << in_block;
    assert(!m_stmts_a.empty());
    return true;
  } else {
    assert(false);
  }

  return false;
}


/**
 * @return true if block successfully added, false otherwise
 */
bool Stmt::add_block(Array const &block) {
  bool then_is_empty = (m_stmts_a.empty());
  bool else_is_empty = (m_stmts_b.empty());

  switch (tag) {
    case Stmt::IF:
    case Stmt::WHERE:
      if (then_is_empty) {
        //warn << "add_block adding then-block for WHERE: " << block.empty();
        then_block(block);
        return true;
      } else if (else_is_empty) {
        //warn << "add_block adding else-block for WHERE: " << block.empty();
        m_stmts_b = block;
        return true;
      } else {
        assert(false);
      }
      break;

    case Stmt::WHILE:
      if (then_is_empty) {
        m_stmts_a = block;
        return true;
      }
      break;

    case FOR:
      if (then_is_empty) {
        // convert For to While
        //m_cond retained as is
        // m_stmts_b is inc
        tag = WHILE;

        m_stmts_a << block << m_stmts_b;
        m_stmts_b.clear();
        return true;
      }
      break;

    default: assert(false); break;  // Should really never happen
  }

  return false;
}


void Stmt::inc(Array const &arr) {
  assertq(tag == FOR, "Inc-statement only valid for FOR");
  assert(m_stmts_b.empty());  // Only assign once
  m_stmts_b = arr;
}

namespace {

/**
 * **TODO**: move to Helpers.cpp
 */
std::string indent(std::string const &src, int num_spaces) {
  if (src.empty()) return ""; 

  auto tmp = split(src, "\n", true);

  std::string out;
  for (int i = 0; i < (int) tmp.size(); i++) {
    auto const &line = tmp[i];

    if (!line.empty()) {
      out << tabs(num_spaces) << line;
    }

    out << "\n";

    //if (i < (int) tmp.size() - 1) {
    //  out << "\n";
    //}
  }

  //out << tabs(num_spaces);

  //if (!src.empty()) {
  //  out << "\n" ;
  //}

  return out;
}

} // anon namespace


/**
 * Dump output for current statement.
 *
 * @return Text representation of current statement.
 */
std::string Stmt::disp_intern(int seq_depth, bool show_comments) const {
  std::string ret;

  switch (tag) {
    case NOP: {
      std::string index = rhs()->dump();
      if (index == "Int 1") {
        ret << "NOP";
      } else {
        ret << "NOP(" << index << ")";
      }
    }
    break;

    case SKIP: ret << "SKIP"; break;

    case ASSIGN:
      ret << "ASSIGN " << assign_lhs()->dump() << " = " << assign_rhs()->dump();
    break;

    case SEQ:
      // At time of writing, only reached within DFT unit test [20260924]
      assert(!m_stmts_a.empty());
      assert(m_stmts_b.empty());
      ret << "SEQ\n"
          << m_stmts_a.dump(false, show_comments, 1);
    break;

    case WHERE:
      assert(m_where_cond.get() != nullptr);
      ret << "WHERE (" << m_where_cond->dump() << ")\n"
          << "THEN\n"
          << then_block(false).dump(false, show_comments, 1);

      if (!else_block_empty()) {
        ret << "\n"
            << "ELSE\n"
            << else_block().dump(false, show_comments, 1);
      }
    break;

    case IF:
      assert(m_cond.get() != nullptr);
      ret << "IF (" << m_cond->dump() << ") THEN\n"
          << "  ";

      if (then_block(false).empty()) {
        ret << "<<NO THEN-BLOCK PRESENT>>";
      } else {
        ret << then_block().dump(false, show_comments);
      }

      if (!else_block_empty()) {
        ret << "\nELSE\n"
            << "  " << else_block().dump(false, show_comments);
      }
    break;

    case WHILE:
      assert(m_cond.get() != nullptr);
      ret << "WHILE (" << m_cond->dump() << ")\n";

      if (then_block(false).empty()) {
        ret << "  <<NO THEN-BLOCK PRESENT>>";
      } else {
        ret << then_block().dump(false, show_comments, 1);
      }

      // There is no ELSE for while. TODO: check, code elsewhere says otherwise
    break;

    default: {
      std::string tmp = tag_to_string(tag);

      if (!tmp.empty()) {
        ret << tmp;
      } else {
        // Unknown tag
        std::string msg;
        msg << "Stmt::disp_intern() " << "Unknown tag '" << tag << "'";

        if (tag < 0 || tag >= NUM_TAGS) {
          msg << "; tag out of range";
        }

        assertq(false, msg);
      }
    }
    break;
  }

  assert(!ret.empty());

  if (show_comments) {
    ret = InstructionComment::emit_comments(ret, ";");
  }

  return indent(ret, 2*seq_depth);
}


Stmt::Ptr Stmt::create(Tag in_tag) {
  Ptr ret(new Stmt(in_tag));
  return ret;
}


Stmt::Ptr Stmt::create(Tag in_tag, Expr::Ptr e0, Expr::Ptr e1) {
  Ptr ret(new Stmt(in_tag));

  switch (in_tag) {
    case ASSIGN:
      if (e0 == nullptr) {
        cerr << "Stmt::create(): e0 is null, variable might not be initialized" << thrw;
      }
      if (e1 == nullptr) {
        cerr << "Stmt::create(): e1 is null, variable might not be initialized" << thrw;
      }
      ret->m_exp_a = e0;
      ret->m_exp_b = e1;
    break;

    case NOP:
      assertq(e0 == nullptr && e1 != nullptr, "create NOP");
      ret->m_exp_b = e1;
    break;

    case LOAD_RECEIVE:
      assertq(e0 != nullptr && e1 == nullptr, "create LOAD_RECEIVE");
      ret->m_exp_a = e0;
    break;

    case GATHER_PREFETCH:
      // Nothing to do
    break;

    default:
      if (!ret->dma.address(in_tag, e0)) {
        fatal("create(Expr,Expr): Tag not handled");
      }
    break;
  }

  return ret;
}


Stmt::Ptr Stmt::create_assign(Expr::Ptr lhs, Expr::Ptr rhs) {
  return create(ASSIGN, lhs, rhs);
}


CExpr::Ptr Stmt::if_cond() const {
  assert(tag == IF);
  assert(m_cond.get() != nullptr);
  return m_cond;
}


CExpr::Ptr Stmt::loop_cond() const {
  assert(tag == WHILE);
  assert(m_cond.get() != nullptr);
  return m_cond;
}


///////////////////////////////////////////////////////////////////////////////
// Class Stmt::Array
///////////////////////////////////////////////////////////////////////////////

/**
 * @brief Create a list of string opcodes per instruction, optionally adorned with
 *        comments and indent.
 */
std::vector<std::string> Stmt::Array::opcodes(bool show_comments, int indent) const {
  std::vector<std::string> ret;
  if (empty()) return ret; 

  // Count the number of endlines at end of string
  auto ending_newlines = [] (std::string const &s) -> int {
    int count = 0;

    for (int i = (int) s.size() - 1; i >= 0; i--) {
      if (s[i] == '\n') {
        ++count;
      } else {
        break;
      }
    }

    return count;
  };

  for (int i = 0; i < (int) size(); i++) {
    // a line can actually be multiple output lines if it contains arrays.
    // Internal arrays have their own newlines, which can result in multiple endlines per line
    auto const &line = *(*this)[i];
    auto tmp = line.dump(show_comments, indent);

    // Replace multiple ending newlines with a single newline
    int nl_count = ending_newlines(tmp);
    if (nl_count > 0) {
      tmp.erase(tmp.length() - nl_count);
    }

    ret << tmp;
  }

  return ret;
}


Stmt::Array &Stmt::Array::operator<<(Array const &b) {
  auto &a = *this;
  a.insert(a.end(), b.begin(), b.end());
  return *this;
}


/**
 * @brief Ouput a text dump for a Stmt instruction list.
 *
 * This instruction dump is different from the others, because
 * Stmt instances have internal structure, which is indented in the output.
 */
std::string Stmt::Array::dump(bool do_line_numbers, bool show_comments, int indent) const {
  if (empty()) return "<Empty>\n";

  auto lines = opcodes(show_comments, indent);

  int count = 0;
  std::string ret;
  std::string pre = ";";
  std::string sp = "  ";

  for (int i = 0; i < (int) lines.size(); i++) {
    auto const &line = lines[i];

    std::string count_str;
    if (do_line_numbers) {
      count_str << count << ": ";
    }

    // Skip empty lines
    if (trim(line).empty()) {
      continue;
    }

    // Skip line numbers for comment lines
    // Tests for indented lines starting with comment character
    if (trim(line).compare(0, pre.size(), pre) == 0) {
      ret << indentBy((int) count_str.size()) << line << "\n";
      continue;
    }

    ret << count_str << line << "\n";

    count++;
  }

  return ret;
}


/**
 * @return index of last uniform in initial uniforms list
 *
 * This is specific for the Source statements list.
 *
 * Returns -1 in the extremely unlikely event of no uniforms present.
 */
int Stmts::lastUniform(bool do_dump) {
  std::string buf;

  int i = 0;
  for (; i < (int) size(); ++i) {
    auto &item = *at(i);

    if (item.tag != Stmt::ASSIGN) break;

    auto rhs = item.rhs();
    if (rhs == nullptr) break;
    if (rhs->tag() != Expr::VAR) break; 

    Var var = rhs->var();
    if (var.tag() != UNIFORM) break; 

    buf << item.dump(true) << "\n";
  }

  if (do_dump) {
    warn << "lastUniform: \n" << buf;
  }
  return (i - 1);
}


std::string Stmts::dump() const {
  bool do_line_numbers = LibSettings::dump_line_numbers();
  return Parent::dump(do_line_numbers);
}


std::string Stmt::tag_str() const {
  return tag_to_string(tag);
}


int Stmt::semaId() const { return m_semaId; }

void Stmt::semaId(int val) {
  assert(0 <= val && val < 16);
  assert(tag == SEMA_INC || tag == SEMA_DEC);
  m_semaId = val;
}

}  // namespace V3DLib
