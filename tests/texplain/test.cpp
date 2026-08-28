#define SOUFFLE_GENERATOR_VERSION "d5ef3257e"
#include "souffle/CompiledSouffle.h"
#include "souffle/Derivation.h"
#include "souffle/SignalHandler.h"
#include "souffle/SouffleInterface.h"
#include "souffle/datastructure/BTree.h"
#include "souffle/datastructure/BTreeDelete.h"
#include "souffle/io/IOSystem.h"
#include "souffle/problog/Atom.h"
#include "souffle/problog/Pipeline.h"
#include "souffle/problog/Query.h"
#include "souffle/problog/QueryManager.h"
#include "souffle/problog/Rule.h"
#include "souffle/problog/RuleManager.h"
#include "souffle/problog/debug/Debugger.h"
#include "souffle/utility/MiscUtil.h"
#include <any>
namespace functors {
extern "C" {
}
} //namespace functors
namespace souffle::t_btree_100_i__0__2__1 {
using namespace souffle;
struct Type {
static constexpr Relation::arity_type Arity = 1;
using t_tuple = Tuple<RamDomain, 1>;
struct t_comparator_0{
 int operator()(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0])) ? -1 : (ramBitCast<RamSigned>(a[0]) > ramBitCast<RamSigned>(b[0])) ? 1 :(0);
 }
bool less(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0]));
 }
bool equal(const t_tuple& a, const t_tuple& b) const {
return (ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0]));
 }
};
using t_ind_0 = btree_delete_set<t_tuple,t_comparator_0>;
t_ind_0 ind_0;
using iterator = t_ind_0::iterator;
struct context {
t_ind_0::operation_hints hints_0_lower;
t_ind_0::operation_hints hints_0_upper;
};
context createContext() { return context(); }
bool erase(const t_tuple& t);
bool insert(const t_tuple& t);
bool insert(const t_tuple& t, context& h);
bool insert(const RamDomain* ramDomain);
bool insert(RamDomain a0);
bool contains(const t_tuple& t, context& h) const;
bool contains(const t_tuple& t) const;
std::size_t size() const;
iterator find(const t_tuple& t, context& h) const;
iterator find(const t_tuple& t) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const;
range<t_ind_0::iterator> lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const;
bool empty() const;
std::vector<range<iterator>> partition() const;
void purge();
iterator begin() const;
iterator end() const;
void printStatistics(std::ostream& o) const;
};
} // namespace souffle::t_btree_100_i__0__2__1 
namespace souffle::t_btree_100_i__0__2__1 {
using namespace souffle;
using t_ind_0 = Type::t_ind_0;
using iterator = Type::iterator;
using context = Type::context;
bool Type::erase(const t_tuple& t) {
if (ind_0.erase(t) > 0) {
return true;
} else return false;
}
bool Type::insert(const t_tuple& t) {
context h;
return insert(t, h);
}
bool Type::insert(const t_tuple& t, context& h) {
if (ind_0.insert(t, h.hints_0_lower)) {
return true;
} else return false;
}
bool Type::insert(const RamDomain* ramDomain) {
RamDomain data[1];
std::copy(ramDomain, ramDomain + 1, data);
const t_tuple& tuple = reinterpret_cast<const t_tuple&>(data);
context h;
return insert(tuple, h);
}
bool Type::insert(RamDomain a0) {
RamDomain data[1] = {a0};
return insert(data);
}
bool Type::contains(const t_tuple& t, context& h) const {
return ind_0.contains(t, h.hints_0_lower);
}
bool Type::contains(const t_tuple& t) const {
context h;
return contains(t, h);
}
std::size_t Type::size() const {
return ind_0.size();
}
iterator Type::find(const t_tuple& t, context& h) const {
return ind_0.find(t, h.hints_0_lower);
}
iterator Type::find(const t_tuple& t) const {
context h;
return find(t, h);
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<t_ind_0::iterator> Type::lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_2(lower,upper,h);
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp == 0) {
    auto pos = ind_0.find(lower, h.hints_0_lower);
    auto fin = ind_0.end();
    if (pos != fin) {fin = pos; ++fin;}
    return make_range(pos, fin);
}
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_1(lower,upper,h);
}
bool Type::empty() const {
return ind_0.empty();
}
std::vector<range<iterator>> Type::partition() const {
return ind_0.getChunks(400);
}
void Type::purge() {
ind_0.clear();
}
iterator Type::begin() const {
return ind_0.begin();
}
iterator Type::end() const {
return ind_0.end();
}
void Type::printStatistics(std::ostream& o) const {
o << " arity 1 direct b-tree index 0 lex-order [0]\n";
ind_0.printStats(o);
}
} // namespace souffle::t_btree_100_i__0__2__1 
namespace souffle::t_btree_000_i__0__2__1 {
using namespace souffle;
struct Type {
static constexpr Relation::arity_type Arity = 1;
using t_tuple = Tuple<RamDomain, 1>;
struct t_comparator_0{
 int operator()(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0])) ? -1 : (ramBitCast<RamSigned>(a[0]) > ramBitCast<RamSigned>(b[0])) ? 1 :(0);
 }
bool less(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0]));
 }
bool equal(const t_tuple& a, const t_tuple& b) const {
return (ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0]));
 }
};
using t_ind_0 = btree_set<t_tuple,t_comparator_0>;
t_ind_0 ind_0;
using iterator = t_ind_0::iterator;
struct context {
t_ind_0::operation_hints hints_0_lower;
t_ind_0::operation_hints hints_0_upper;
};
context createContext() { return context(); }
bool insert(const t_tuple& t);
bool insert(const t_tuple& t, context& h);
bool insert(const RamDomain* ramDomain);
bool insert(RamDomain a0);
bool contains(const t_tuple& t, context& h) const;
bool contains(const t_tuple& t) const;
std::size_t size() const;
iterator find(const t_tuple& t, context& h) const;
iterator find(const t_tuple& t) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const;
range<t_ind_0::iterator> lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const;
bool empty() const;
std::vector<range<iterator>> partition() const;
void purge();
iterator begin() const;
iterator end() const;
void printStatistics(std::ostream& o) const;
};
} // namespace souffle::t_btree_000_i__0__2__1 
namespace souffle::t_btree_000_i__0__2__1 {
using namespace souffle;
using t_ind_0 = Type::t_ind_0;
using iterator = Type::iterator;
using context = Type::context;
bool Type::insert(const t_tuple& t) {
context h;
return insert(t, h);
}
bool Type::insert(const t_tuple& t, context& h) {
if (ind_0.insert(t, h.hints_0_lower)) {
return true;
} else return false;
}
bool Type::insert(const RamDomain* ramDomain) {
RamDomain data[1];
std::copy(ramDomain, ramDomain + 1, data);
const t_tuple& tuple = reinterpret_cast<const t_tuple&>(data);
context h;
return insert(tuple, h);
}
bool Type::insert(RamDomain a0) {
RamDomain data[1] = {a0};
return insert(data);
}
bool Type::contains(const t_tuple& t, context& h) const {
return ind_0.contains(t, h.hints_0_lower);
}
bool Type::contains(const t_tuple& t) const {
context h;
return contains(t, h);
}
std::size_t Type::size() const {
return ind_0.size();
}
iterator Type::find(const t_tuple& t, context& h) const {
return ind_0.find(t, h.hints_0_lower);
}
iterator Type::find(const t_tuple& t) const {
context h;
return find(t, h);
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<t_ind_0::iterator> Type::lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_2(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_2(lower,upper,h);
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp == 0) {
    auto pos = ind_0.find(lower, h.hints_0_lower);
    auto fin = ind_0.end();
    if (pos != fin) {fin = pos; ++fin;}
    return make_range(pos, fin);
}
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_1(lower,upper,h);
}
bool Type::empty() const {
return ind_0.empty();
}
std::vector<range<iterator>> Type::partition() const {
return ind_0.getChunks(400);
}
void Type::purge() {
ind_0.clear();
}
iterator Type::begin() const {
return ind_0.begin();
}
iterator Type::end() const {
return ind_0.end();
}
void Type::printStatistics(std::ostream& o) const {
o << " arity 1 direct b-tree index 0 lex-order [0]\n";
ind_0.printStats(o);
}
} // namespace souffle::t_btree_000_i__0__2__1 
namespace souffle::t_btree_000_i__0__1 {
using namespace souffle;
struct Type {
static constexpr Relation::arity_type Arity = 1;
using t_tuple = Tuple<RamDomain, 1>;
struct t_comparator_0{
 int operator()(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0])) ? -1 : (ramBitCast<RamSigned>(a[0]) > ramBitCast<RamSigned>(b[0])) ? 1 :(0);
 }
bool less(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0]));
 }
bool equal(const t_tuple& a, const t_tuple& b) const {
return (ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0]));
 }
};
using t_ind_0 = btree_set<t_tuple,t_comparator_0>;
t_ind_0 ind_0;
using iterator = t_ind_0::iterator;
struct context {
t_ind_0::operation_hints hints_0_lower;
t_ind_0::operation_hints hints_0_upper;
};
context createContext() { return context(); }
bool insert(const t_tuple& t);
bool insert(const t_tuple& t, context& h);
bool insert(const RamDomain* ramDomain);
bool insert(RamDomain a0);
bool contains(const t_tuple& t, context& h) const;
bool contains(const t_tuple& t) const;
std::size_t size() const;
iterator find(const t_tuple& t, context& h) const;
iterator find(const t_tuple& t) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const;
bool empty() const;
std::vector<range<iterator>> partition() const;
void purge();
iterator begin() const;
iterator end() const;
void printStatistics(std::ostream& o) const;
};
} // namespace souffle::t_btree_000_i__0__1 
namespace souffle::t_btree_000_i__0__1 {
using namespace souffle;
using t_ind_0 = Type::t_ind_0;
using iterator = Type::iterator;
using context = Type::context;
bool Type::insert(const t_tuple& t) {
context h;
return insert(t, h);
}
bool Type::insert(const t_tuple& t, context& h) {
if (ind_0.insert(t, h.hints_0_lower)) {
return true;
} else return false;
}
bool Type::insert(const RamDomain* ramDomain) {
RamDomain data[1];
std::copy(ramDomain, ramDomain + 1, data);
const t_tuple& tuple = reinterpret_cast<const t_tuple&>(data);
context h;
return insert(tuple, h);
}
bool Type::insert(RamDomain a0) {
RamDomain data[1] = {a0};
return insert(data);
}
bool Type::contains(const t_tuple& t, context& h) const {
return ind_0.contains(t, h.hints_0_lower);
}
bool Type::contains(const t_tuple& t) const {
context h;
return contains(t, h);
}
std::size_t Type::size() const {
return ind_0.size();
}
iterator Type::find(const t_tuple& t, context& h) const {
return ind_0.find(t, h.hints_0_lower);
}
iterator Type::find(const t_tuple& t) const {
context h;
return find(t, h);
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp == 0) {
    auto pos = ind_0.find(lower, h.hints_0_lower);
    auto fin = ind_0.end();
    if (pos != fin) {fin = pos; ++fin;}
    return make_range(pos, fin);
}
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_1(lower,upper,h);
}
bool Type::empty() const {
return ind_0.empty();
}
std::vector<range<iterator>> Type::partition() const {
return ind_0.getChunks(400);
}
void Type::purge() {
ind_0.clear();
}
iterator Type::begin() const {
return ind_0.begin();
}
iterator Type::end() const {
return ind_0.end();
}
void Type::printStatistics(std::ostream& o) const {
o << " arity 1 direct b-tree index 0 lex-order [0]\n";
ind_0.printStats(o);
}
} // namespace souffle::t_btree_000_i__0__1 
namespace souffle::t_btree_100_i__0__1 {
using namespace souffle;
struct Type {
static constexpr Relation::arity_type Arity = 1;
using t_tuple = Tuple<RamDomain, 1>;
struct t_comparator_0{
 int operator()(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0])) ? -1 : (ramBitCast<RamSigned>(a[0]) > ramBitCast<RamSigned>(b[0])) ? 1 :(0);
 }
bool less(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0]));
 }
bool equal(const t_tuple& a, const t_tuple& b) const {
return (ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0]));
 }
};
using t_ind_0 = btree_delete_set<t_tuple,t_comparator_0>;
t_ind_0 ind_0;
using iterator = t_ind_0::iterator;
struct context {
t_ind_0::operation_hints hints_0_lower;
t_ind_0::operation_hints hints_0_upper;
};
context createContext() { return context(); }
bool erase(const t_tuple& t);
bool insert(const t_tuple& t);
bool insert(const t_tuple& t, context& h);
bool insert(const RamDomain* ramDomain);
bool insert(RamDomain a0);
bool contains(const t_tuple& t, context& h) const;
bool contains(const t_tuple& t) const;
std::size_t size() const;
iterator find(const t_tuple& t, context& h) const;
iterator find(const t_tuple& t) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const;
range<iterator> lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const;
bool empty() const;
std::vector<range<iterator>> partition() const;
void purge();
iterator begin() const;
iterator end() const;
void printStatistics(std::ostream& o) const;
};
} // namespace souffle::t_btree_100_i__0__1 
namespace souffle::t_btree_100_i__0__1 {
using namespace souffle;
using t_ind_0 = Type::t_ind_0;
using iterator = Type::iterator;
using context = Type::context;
bool Type::erase(const t_tuple& t) {
if (ind_0.erase(t) > 0) {
return true;
} else return false;
}
bool Type::insert(const t_tuple& t) {
context h;
return insert(t, h);
}
bool Type::insert(const t_tuple& t, context& h) {
if (ind_0.insert(t, h.hints_0_lower)) {
return true;
} else return false;
}
bool Type::insert(const RamDomain* ramDomain) {
RamDomain data[1];
std::copy(ramDomain, ramDomain + 1, data);
const t_tuple& tuple = reinterpret_cast<const t_tuple&>(data);
context h;
return insert(tuple, h);
}
bool Type::insert(RamDomain a0) {
RamDomain data[1] = {a0};
return insert(data);
}
bool Type::contains(const t_tuple& t, context& h) const {
return ind_0.contains(t, h.hints_0_lower);
}
bool Type::contains(const t_tuple& t) const {
context h;
return contains(t, h);
}
std::size_t Type::size() const {
return ind_0.size();
}
iterator Type::find(const t_tuple& t, context& h) const {
return ind_0.find(t, h.hints_0_lower);
}
iterator Type::find(const t_tuple& t) const {
context h;
return find(t, h);
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<iterator> Type::lowerUpperRange_0(const t_tuple& /* lower */, const t_tuple& /* upper */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp == 0) {
    auto pos = ind_0.find(lower, h.hints_0_lower);
    auto fin = ind_0.end();
    if (pos != fin) {fin = pos; ++fin;}
    return make_range(pos, fin);
}
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_1(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_1(lower,upper,h);
}
bool Type::empty() const {
return ind_0.empty();
}
std::vector<range<iterator>> Type::partition() const {
return ind_0.getChunks(400);
}
void Type::purge() {
ind_0.clear();
}
iterator Type::begin() const {
return ind_0.begin();
}
iterator Type::end() const {
return ind_0.end();
}
void Type::printStatistics(std::ostream& o) const {
o << " arity 1 direct b-tree index 0 lex-order [0]\n";
ind_0.printStats(o);
}
} // namespace souffle::t_btree_100_i__0__1 
namespace souffle::t_btree_100_iii__0_1_2__111 {
using namespace souffle;
struct Type {
static constexpr Relation::arity_type Arity = 3;
using t_tuple = Tuple<RamDomain, 3>;
struct t_comparator_0{
 int operator()(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0])) ? -1 : (ramBitCast<RamSigned>(a[0]) > ramBitCast<RamSigned>(b[0])) ? 1 :((ramBitCast<RamSigned>(a[1]) < ramBitCast<RamSigned>(b[1])) ? -1 : (ramBitCast<RamSigned>(a[1]) > ramBitCast<RamSigned>(b[1])) ? 1 :((ramBitCast<RamSigned>(a[2]) < ramBitCast<RamSigned>(b[2])) ? -1 : (ramBitCast<RamSigned>(a[2]) > ramBitCast<RamSigned>(b[2])) ? 1 :(0)));
 }
bool less(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0]))|| ((ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0])) && ((ramBitCast<RamSigned>(a[1]) < ramBitCast<RamSigned>(b[1]))|| ((ramBitCast<RamSigned>(a[1]) == ramBitCast<RamSigned>(b[1])) && ((ramBitCast<RamSigned>(a[2]) < ramBitCast<RamSigned>(b[2]))))));
 }
bool equal(const t_tuple& a, const t_tuple& b) const {
return (ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0]))&&(ramBitCast<RamSigned>(a[1]) == ramBitCast<RamSigned>(b[1]))&&(ramBitCast<RamSigned>(a[2]) == ramBitCast<RamSigned>(b[2]));
 }
};
using t_ind_0 = btree_delete_set<t_tuple,t_comparator_0>;
t_ind_0 ind_0;
using iterator = t_ind_0::iterator;
struct context {
t_ind_0::operation_hints hints_0_lower;
t_ind_0::operation_hints hints_0_upper;
};
context createContext() { return context(); }
bool erase(const t_tuple& t);
bool insert(const t_tuple& t);
bool insert(const t_tuple& t, context& h);
bool insert(const RamDomain* ramDomain);
bool insert(RamDomain a0,RamDomain a1,RamDomain a2);
bool contains(const t_tuple& t, context& h) const;
bool contains(const t_tuple& t) const;
std::size_t size() const;
iterator find(const t_tuple& t, context& h) const;
iterator find(const t_tuple& t) const;
range<iterator> lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const;
range<iterator> lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */) const;
range<t_ind_0::iterator> lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper) const;
bool empty() const;
std::vector<range<iterator>> partition() const;
void purge();
iterator begin() const;
iterator end() const;
void printStatistics(std::ostream& o) const;
};
} // namespace souffle::t_btree_100_iii__0_1_2__111 
namespace souffle::t_btree_100_iii__0_1_2__111 {
using namespace souffle;
using t_ind_0 = Type::t_ind_0;
using iterator = Type::iterator;
using context = Type::context;
bool Type::erase(const t_tuple& t) {
if (ind_0.erase(t) > 0) {
return true;
} else return false;
}
bool Type::insert(const t_tuple& t) {
context h;
return insert(t, h);
}
bool Type::insert(const t_tuple& t, context& h) {
if (ind_0.insert(t, h.hints_0_lower)) {
return true;
} else return false;
}
bool Type::insert(const RamDomain* ramDomain) {
RamDomain data[3];
std::copy(ramDomain, ramDomain + 3, data);
const t_tuple& tuple = reinterpret_cast<const t_tuple&>(data);
context h;
return insert(tuple, h);
}
bool Type::insert(RamDomain a0,RamDomain a1,RamDomain a2) {
RamDomain data[3] = {a0,a1,a2};
return insert(data);
}
bool Type::contains(const t_tuple& t, context& h) const {
return ind_0.contains(t, h.hints_0_lower);
}
bool Type::contains(const t_tuple& t) const {
context h;
return contains(t, h);
}
std::size_t Type::size() const {
return ind_0.size();
}
iterator Type::find(const t_tuple& t, context& h) const {
return ind_0.find(t, h.hints_0_lower);
}
iterator Type::find(const t_tuple& t) const {
context h;
return find(t, h);
}
range<iterator> Type::lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<iterator> Type::lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<t_ind_0::iterator> Type::lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp == 0) {
    auto pos = ind_0.find(lower, h.hints_0_lower);
    auto fin = ind_0.end();
    if (pos != fin) {fin = pos; ++fin;}
    return make_range(pos, fin);
}
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_111(lower,upper,h);
}
bool Type::empty() const {
return ind_0.empty();
}
std::vector<range<iterator>> Type::partition() const {
return ind_0.getChunks(400);
}
void Type::purge() {
ind_0.clear();
}
iterator Type::begin() const {
return ind_0.begin();
}
iterator Type::end() const {
return ind_0.end();
}
void Type::printStatistics(std::ostream& o) const {
o << " arity 3 direct b-tree index 0 lex-order [0,1,2]\n";
ind_0.printStats(o);
}
} // namespace souffle::t_btree_100_iii__0_1_2__111 
namespace souffle::t_btree_000_iii__0_1_2__111 {
using namespace souffle;
struct Type {
static constexpr Relation::arity_type Arity = 3;
using t_tuple = Tuple<RamDomain, 3>;
struct t_comparator_0{
 int operator()(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0])) ? -1 : (ramBitCast<RamSigned>(a[0]) > ramBitCast<RamSigned>(b[0])) ? 1 :((ramBitCast<RamSigned>(a[1]) < ramBitCast<RamSigned>(b[1])) ? -1 : (ramBitCast<RamSigned>(a[1]) > ramBitCast<RamSigned>(b[1])) ? 1 :((ramBitCast<RamSigned>(a[2]) < ramBitCast<RamSigned>(b[2])) ? -1 : (ramBitCast<RamSigned>(a[2]) > ramBitCast<RamSigned>(b[2])) ? 1 :(0)));
 }
bool less(const t_tuple& a, const t_tuple& b) const {
  return (ramBitCast<RamSigned>(a[0]) < ramBitCast<RamSigned>(b[0]))|| ((ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0])) && ((ramBitCast<RamSigned>(a[1]) < ramBitCast<RamSigned>(b[1]))|| ((ramBitCast<RamSigned>(a[1]) == ramBitCast<RamSigned>(b[1])) && ((ramBitCast<RamSigned>(a[2]) < ramBitCast<RamSigned>(b[2]))))));
 }
bool equal(const t_tuple& a, const t_tuple& b) const {
return (ramBitCast<RamSigned>(a[0]) == ramBitCast<RamSigned>(b[0]))&&(ramBitCast<RamSigned>(a[1]) == ramBitCast<RamSigned>(b[1]))&&(ramBitCast<RamSigned>(a[2]) == ramBitCast<RamSigned>(b[2]));
 }
};
using t_ind_0 = btree_set<t_tuple,t_comparator_0>;
t_ind_0 ind_0;
using iterator = t_ind_0::iterator;
struct context {
t_ind_0::operation_hints hints_0_lower;
t_ind_0::operation_hints hints_0_upper;
};
context createContext() { return context(); }
bool insert(const t_tuple& t);
bool insert(const t_tuple& t, context& h);
bool insert(const RamDomain* ramDomain);
bool insert(RamDomain a0,RamDomain a1,RamDomain a2);
bool contains(const t_tuple& t, context& h) const;
bool contains(const t_tuple& t) const;
std::size_t size() const;
iterator find(const t_tuple& t, context& h) const;
iterator find(const t_tuple& t) const;
range<iterator> lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const;
range<iterator> lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */) const;
range<t_ind_0::iterator> lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper, context& h) const;
range<t_ind_0::iterator> lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper) const;
bool empty() const;
std::vector<range<iterator>> partition() const;
void purge();
iterator begin() const;
iterator end() const;
void printStatistics(std::ostream& o) const;
};
} // namespace souffle::t_btree_000_iii__0_1_2__111 
namespace souffle::t_btree_000_iii__0_1_2__111 {
using namespace souffle;
using t_ind_0 = Type::t_ind_0;
using iterator = Type::iterator;
using context = Type::context;
bool Type::insert(const t_tuple& t) {
context h;
return insert(t, h);
}
bool Type::insert(const t_tuple& t, context& h) {
if (ind_0.insert(t, h.hints_0_lower)) {
return true;
} else return false;
}
bool Type::insert(const RamDomain* ramDomain) {
RamDomain data[3];
std::copy(ramDomain, ramDomain + 3, data);
const t_tuple& tuple = reinterpret_cast<const t_tuple&>(data);
context h;
return insert(tuple, h);
}
bool Type::insert(RamDomain a0,RamDomain a1,RamDomain a2) {
RamDomain data[3] = {a0,a1,a2};
return insert(data);
}
bool Type::contains(const t_tuple& t, context& h) const {
return ind_0.contains(t, h.hints_0_lower);
}
bool Type::contains(const t_tuple& t) const {
context h;
return contains(t, h);
}
std::size_t Type::size() const {
return ind_0.size();
}
iterator Type::find(const t_tuple& t, context& h) const {
return ind_0.find(t, h.hints_0_lower);
}
iterator Type::find(const t_tuple& t) const {
context h;
return find(t, h);
}
range<iterator> Type::lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */, context& /* h */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<iterator> Type::lowerUpperRange_000(const t_tuple& /* lower */, const t_tuple& /* upper */) const {
return range<iterator>(ind_0.begin(),ind_0.end());
}
range<t_ind_0::iterator> Type::lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper, context& h) const {
t_comparator_0 comparator;
int cmp = comparator(lower, upper);
if (cmp == 0) {
    auto pos = ind_0.find(lower, h.hints_0_lower);
    auto fin = ind_0.end();
    if (pos != fin) {fin = pos; ++fin;}
    return make_range(pos, fin);
}
if (cmp > 0) {
    return make_range(ind_0.end(), ind_0.end());
}
return make_range(ind_0.lower_bound(lower, h.hints_0_lower), ind_0.upper_bound(upper, h.hints_0_upper));
}
range<t_ind_0::iterator> Type::lowerUpperRange_111(const t_tuple& lower, const t_tuple& upper) const {
context h;
return lowerUpperRange_111(lower,upper,h);
}
bool Type::empty() const {
return ind_0.empty();
}
std::vector<range<iterator>> Type::partition() const {
return ind_0.getChunks(400);
}
void Type::purge() {
ind_0.clear();
}
iterator Type::begin() const {
return ind_0.begin();
}
iterator Type::end() const {
return ind_0.end();
}
void Type::printStatistics(std::ostream& o) const {
o << " arity 3 direct b-tree index 0 lex-order [0,1,2]\n";
ind_0.printStats(o);
}
} // namespace souffle::t_btree_000_iii__0_1_2__111 
namespace  souffle {
using namespace souffle;
class Stratum_inc_table_update_8edbd431ea6611a3 {
public:
 Stratum_inc_table_update_8edbd431ea6611a3(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_derv_delete_link_f141c04e8f1208be,t_btree_000_i__0__1::Type& rel_inc_delta_derv_delete_node_08ae8c77909e6d75,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,t_btree_000_iii__0_1_2__111::Type& rel_inc_derv_overdelete_link_e96f34b0e42c754f,t_btree_000_i__0__1::Type& rel_inc_derv_overdelete_node_5bfac9a630719a4b,t_btree_100_iii__0_1_2__111::Type& rel_inc_tuple_overdelete_link_613a4765fa6ab38f,t_btree_100_i__0__1::Type& rel_inc_tuple_overdelete_node_935497e64d4f6141,t_btree_000_iii__0_1_2__111::Type& rel_old_link_f7dde17a98a706a7,t_btree_000_i__0__2__1::Type& rel_old_node_0871815e1594a9df,t_btree_100_iii__0_1_2__111::Type& rel_link_25780aa98023adee,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a);
void run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret);
private:
SymbolTable& symTable;
RecordTable& recordTable;
ConcurrentCache<std::string,std::regex>& regexCache;
bool& pruneImdtRels;
bool& performIO;
SignalHandler*& signalHandler;
std::atomic<std::size_t>& iter;
std::atomic<RamDomain>& ctr;
std::string& inputDirectory;
std::string& outputDirectory;
t_btree_000_iii__0_1_2__111::Type* rel_inc_delta_derv_delete_link_f141c04e8f1208be;
t_btree_000_i__0__1::Type* rel_inc_delta_derv_delete_node_08ae8c77909e6d75;
t_btree_000_iii__0_1_2__111::Type* rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c;
t_btree_000_i__0__2__1::Type* rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91;
t_btree_000_iii__0_1_2__111::Type* rel_inc_derv_overdelete_link_e96f34b0e42c754f;
t_btree_000_i__0__1::Type* rel_inc_derv_overdelete_node_5bfac9a630719a4b;
t_btree_100_iii__0_1_2__111::Type* rel_inc_tuple_overdelete_link_613a4765fa6ab38f;
t_btree_100_i__0__1::Type* rel_inc_tuple_overdelete_node_935497e64d4f6141;
t_btree_000_iii__0_1_2__111::Type* rel_old_link_f7dde17a98a706a7;
t_btree_000_i__0__2__1::Type* rel_old_node_0871815e1594a9df;
t_btree_100_iii__0_1_2__111::Type* rel_link_25780aa98023adee;
t_btree_100_i__0__2__1::Type* rel_node_fe999ccddeb9a56a;
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
 Stratum_inc_table_update_8edbd431ea6611a3::Stratum_inc_table_update_8edbd431ea6611a3(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_derv_delete_link_f141c04e8f1208be,t_btree_000_i__0__1::Type& rel_inc_delta_derv_delete_node_08ae8c77909e6d75,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,t_btree_000_iii__0_1_2__111::Type& rel_inc_derv_overdelete_link_e96f34b0e42c754f,t_btree_000_i__0__1::Type& rel_inc_derv_overdelete_node_5bfac9a630719a4b,t_btree_100_iii__0_1_2__111::Type& rel_inc_tuple_overdelete_link_613a4765fa6ab38f,t_btree_100_i__0__1::Type& rel_inc_tuple_overdelete_node_935497e64d4f6141,t_btree_000_iii__0_1_2__111::Type& rel_old_link_f7dde17a98a706a7,t_btree_000_i__0__2__1::Type& rel_old_node_0871815e1594a9df,t_btree_100_iii__0_1_2__111::Type& rel_link_25780aa98023adee,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a):
symTable(symTable),
recordTable(recordTable),
regexCache(regexCache),
pruneImdtRels(pruneImdtRels),
performIO(performIO),
signalHandler(signalHandler),
iter(iter),
ctr(ctr),
inputDirectory(inputDirectory),
outputDirectory(outputDirectory),
rel_inc_delta_derv_delete_link_f141c04e8f1208be(&rel_inc_delta_derv_delete_link_f141c04e8f1208be),
rel_inc_delta_derv_delete_node_08ae8c77909e6d75(&rel_inc_delta_derv_delete_node_08ae8c77909e6d75),
rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c(&rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c),
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91(&rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91),
rel_inc_derv_overdelete_link_e96f34b0e42c754f(&rel_inc_derv_overdelete_link_e96f34b0e42c754f),
rel_inc_derv_overdelete_node_5bfac9a630719a4b(&rel_inc_derv_overdelete_node_5bfac9a630719a4b),
rel_inc_tuple_overdelete_link_613a4765fa6ab38f(&rel_inc_tuple_overdelete_link_613a4765fa6ab38f),
rel_inc_tuple_overdelete_node_935497e64d4f6141(&rel_inc_tuple_overdelete_node_935497e64d4f6141),
rel_old_link_f7dde17a98a706a7(&rel_old_link_f7dde17a98a706a7),
rel_old_node_0871815e1594a9df(&rel_old_node_0871815e1594a9df),
rel_link_25780aa98023adee(&rel_link_25780aa98023adee),
rel_node_fe999ccddeb9a56a(&rel_node_fe999ccddeb9a56a){
}

void Stratum_inc_table_update_8edbd431ea6611a3::run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret){
rel_old_node_0871815e1594a9df->purge();
[&](){
CREATE_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt,rel_old_node_0871815e1594a9df->createContext());
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
for(const auto& env0 : *rel_node_fe999ccddeb9a56a) {
Tuple<RamDomain,1> tuple{{ramBitCast(env0[0])}};
rel_old_node_0871815e1594a9df->insert(tuple,READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
}
}
();rel_inc_tuple_overdelete_node_935497e64d4f6141->purge();
rel_inc_derv_overdelete_node_5bfac9a630719a4b->purge();
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_delete_node_08ae8c77909e6d75_op_ctxt,rel_inc_delta_derv_delete_node_08ae8c77909e6d75->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt,rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->createContext());
for(const auto& env0 : *rel_inc_delta_derv_delete_node_08ae8c77909e6d75) {
Tuple<RamDomain,1> tuple{{ramBitCast(env0[0])}};
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt));
}
}
();rel_old_link_f7dde17a98a706a7->purge();
[&](){
CREATE_OP_CONTEXT(rel_old_link_f7dde17a98a706a7_op_ctxt,rel_old_link_f7dde17a98a706a7->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
for(const auto& env0 : *rel_link_25780aa98023adee) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env0[1]),ramBitCast(env0[2])}};
rel_old_link_f7dde17a98a706a7->insert(tuple,READ_OP_CONTEXT(rel_old_link_f7dde17a98a706a7_op_ctxt));
}
}
();rel_inc_tuple_overdelete_link_613a4765fa6ab38f->purge();
rel_inc_derv_overdelete_link_e96f34b0e42c754f->purge();
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt,rel_inc_delta_derv_delete_link_f141c04e8f1208be->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c_op_ctxt,rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c->createContext());
for(const auto& env0 : *rel_inc_delta_derv_delete_link_f141c04e8f1208be) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env0[1]),ramBitCast(env0[2])}};
rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c_op_ctxt));
}
}
();}

} // namespace  souffle

namespace  souffle {
using namespace souffle;
class Stratum_link_0e5ef0b0e5930000 {
public:
 Stratum_link_0e5ef0b0e5930000(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_100_iii__0_1_2__111::Type& rel_link_25780aa98023adee,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a);
void run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret);
private:
SymbolTable& symTable;
RecordTable& recordTable;
ConcurrentCache<std::string,std::regex>& regexCache;
bool& pruneImdtRels;
bool& performIO;
SignalHandler*& signalHandler;
std::atomic<std::size_t>& iter;
std::atomic<RamDomain>& ctr;
std::string& inputDirectory;
std::string& outputDirectory;
t_btree_100_iii__0_1_2__111::Type* rel_link_25780aa98023adee;
t_btree_100_i__0__2__1::Type* rel_node_fe999ccddeb9a56a;
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
 Stratum_link_0e5ef0b0e5930000::Stratum_link_0e5ef0b0e5930000(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_100_iii__0_1_2__111::Type& rel_link_25780aa98023adee,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a):
symTable(symTable),
recordTable(recordTable),
regexCache(regexCache),
pruneImdtRels(pruneImdtRels),
performIO(performIO),
signalHandler(signalHandler),
iter(iter),
ctr(ctr),
inputDirectory(inputDirectory),
outputDirectory(outputDirectory),
rel_link_25780aa98023adee(&rel_link_25780aa98023adee),
rel_node_fe999ccddeb9a56a(&rel_node_fe999ccddeb9a56a){
}

void Stratum_link_0e5ef0b0e5930000::run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret){
signalHandler->setMsg(R"_(link(x,y,z) :- 
   node(x),
   node(y),
   node(z),
   x < y,
   y < z.
in file test.dl [10:1-10:58])_");
if(!(rel_node_fe999ccddeb9a56a->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
for(const auto& env0 : *rel_node_fe999ccddeb9a56a) {
auto range = rel_node_fe999ccddeb9a56a->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_node_fe999ccddeb9a56a->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_link_25780aa98023adee->insert(tuple,READ_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
if (performIO) {
try {std::map<std::string, std::string> directiveMap({{"IO","file"},{"attributeNames","x\ty\tz"},{"auxArity","0"},{"inc-delete","false"},{"inc-insert","false"},{"incDelta","false"},{"name","link"},{"operation","output"},{"output-dir","."},{"params","{\"records\": {}, \"relation\": {\"arity\": 3, \"params\": [\"x\", \"y\", \"z\"]}}"},{"types","{\"ADTs\": {}, \"records\": {}, \"relation\": {\"arity\": 3, \"types\": [\"i:number\", \"i:number\", \"i:number\"]}}"}});
if (outputDirectory == "-"){directiveMap["IO"] = "stdout"; directiveMap["headers"] = "true";}
else if (!outputDirectory.empty()) {directiveMap["output-dir"] = outputDirectory;}
{
FunctionTimer timer("writing relation rel_link_25780aa98023adee");
IOSystem::getInstance().getWriter(directiveMap, symTable, recordTable)->writeAll(*rel_link_25780aa98023adee);
}
} catch (std::exception& e) {std::cerr << e.what();exit(1);}
}
}

} // namespace  souffle

namespace  souffle {
using namespace souffle;
class Stratum_link_inc_be29a7f985d100bf {
public:
 Stratum_link_inc_be29a7f985d100bf(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_derv_delete_link_f141c04e8f1208be,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_derv_insert_link_3e5413bf394bc7f5,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_tuple_insert_link_27f2434221834632,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd,t_btree_000_iii__0_1_2__111::Type& rel_old_link_f7dde17a98a706a7,t_btree_000_i__0__2__1::Type& rel_old_node_0871815e1594a9df,t_btree_100_iii__0_1_2__111::Type& rel_link_25780aa98023adee,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a);
void run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret);
private:
SymbolTable& symTable;
RecordTable& recordTable;
ConcurrentCache<std::string,std::regex>& regexCache;
bool& pruneImdtRels;
bool& performIO;
SignalHandler*& signalHandler;
std::atomic<std::size_t>& iter;
std::atomic<RamDomain>& ctr;
std::string& inputDirectory;
std::string& outputDirectory;
t_btree_000_iii__0_1_2__111::Type* rel_inc_delta_derv_delete_link_f141c04e8f1208be;
t_btree_000_iii__0_1_2__111::Type* rel_inc_delta_derv_insert_link_3e5413bf394bc7f5;
t_btree_000_iii__0_1_2__111::Type* rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c;
t_btree_000_i__0__2__1::Type* rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91;
t_btree_000_iii__0_1_2__111::Type* rel_inc_delta_tuple_insert_link_27f2434221834632;
t_btree_000_i__0__2__1::Type* rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd;
t_btree_000_iii__0_1_2__111::Type* rel_old_link_f7dde17a98a706a7;
t_btree_000_i__0__2__1::Type* rel_old_node_0871815e1594a9df;
t_btree_100_iii__0_1_2__111::Type* rel_link_25780aa98023adee;
t_btree_100_i__0__2__1::Type* rel_node_fe999ccddeb9a56a;
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
 Stratum_link_inc_be29a7f985d100bf::Stratum_link_inc_be29a7f985d100bf(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_derv_delete_link_f141c04e8f1208be,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_derv_insert_link_3e5413bf394bc7f5,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,t_btree_000_iii__0_1_2__111::Type& rel_inc_delta_tuple_insert_link_27f2434221834632,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd,t_btree_000_iii__0_1_2__111::Type& rel_old_link_f7dde17a98a706a7,t_btree_000_i__0__2__1::Type& rel_old_node_0871815e1594a9df,t_btree_100_iii__0_1_2__111::Type& rel_link_25780aa98023adee,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a):
symTable(symTable),
recordTable(recordTable),
regexCache(regexCache),
pruneImdtRels(pruneImdtRels),
performIO(performIO),
signalHandler(signalHandler),
iter(iter),
ctr(ctr),
inputDirectory(inputDirectory),
outputDirectory(outputDirectory),
rel_inc_delta_derv_delete_link_f141c04e8f1208be(&rel_inc_delta_derv_delete_link_f141c04e8f1208be),
rel_inc_delta_derv_insert_link_3e5413bf394bc7f5(&rel_inc_delta_derv_insert_link_3e5413bf394bc7f5),
rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c(&rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c),
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91(&rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91),
rel_inc_delta_tuple_insert_link_27f2434221834632(&rel_inc_delta_tuple_insert_link_27f2434221834632),
rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd(&rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd),
rel_old_link_f7dde17a98a706a7(&rel_old_link_f7dde17a98a706a7),
rel_old_node_0871815e1594a9df(&rel_old_node_0871815e1594a9df),
rel_link_25780aa98023adee(&rel_link_25780aa98023adee),
rel_node_fe999ccddeb9a56a(&rel_node_fe999ccddeb9a56a){
}

void Stratum_link_inc_be29a7f985d100bf::run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret){
signalHandler->setMsg(R"_(link(x,y,z) :- 
   node(x),
   node(y),
   node(z),
   x < y,
   y < z.
in file test.dl [10:1-10:58])_");
if(!(rel_old_node_0871815e1594a9df->empty()) && !(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_insert_link_3e5413bf394bc7f5_op_ctxt,rel_inc_delta_derv_insert_link_3e5413bf394bc7f5->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd_op_ctxt,rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->createContext());
CREATE_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt,rel_old_node_0871815e1594a9df->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
for(const auto& env0 : *rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd) {
auto range = rel_old_node_0871815e1594a9df->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_old_node_0871815e1594a9df->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_inc_delta_derv_insert_link_3e5413bf394bc7f5->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_derv_insert_link_3e5413bf394bc7f5_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2DeltaInsertRuleApplications[untypedTuple];
auto*& ruleSet2 = DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
if (ruleSet2 == nullptr) {
ruleSet2 = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_recorded++;
}
ruleSet2->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_delta_delta++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::InsRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
if(!(rel_old_node_0871815e1594a9df->empty()) && !(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt,rel_inc_delta_derv_delete_link_f141c04e8f1208be->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt,rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->createContext());
CREATE_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt,rel_old_node_0871815e1594a9df->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
for(const auto& env0 : *rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91) {
auto range = rel_old_node_0871815e1594a9df->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_old_node_0871815e1594a9df->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_inc_delta_derv_delete_link_f141c04e8f1208be->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2DeltaDeleteRuleApplications[untypedTuple];
auto*& ruleSet2 = DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
if (ruleSet2 == nullptr) {
ruleSet2 = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
ruleSet2->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
DerivationManager::dredStats.del_ruleapp_delta_delta++;
}
if (ruleManager.isInRecursiveStratum(ruleApplication.ruleId)) {
auto*& ruleSetComplete = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_complete_scan_calls++;
DerivationManager::bumpDredSccCompleteScanCalls();
if (ruleSetComplete != nullptr) {
DerivationManager::dredStats.del_complete_scan_elems += ruleSetComplete->size();
DerivationManager::bumpDredSccCompleteScanElems(ruleSetComplete->size());
}
}
std::uint64_t __dred_overdelete_start = 0;
if (dredProfileEnabled) { __dred_overdelete_start = DerivationManager::nowNanos(); }
if (ruleSetComplete != nullptr) {
for (const auto& ruleApp: *ruleSetComplete) {
if(ruleManager.isRecursive(ruleApp.ruleId)) {
ruleSet->insert(ruleApp);
ruleSet2->insert(ruleApp);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_overdelete++;
DerivationManager::bumpDredSccOverdelete();
}
}
}
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelOverdelete,
        DerivationManager::elapsedNanos(__dred_overdelete_start));
}
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
if(!(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->empty()) && !(rel_old_node_0871815e1594a9df->empty()) && !(rel_node_fe999ccddeb9a56a->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_insert_link_3e5413bf394bc7f5_op_ctxt,rel_inc_delta_derv_insert_link_3e5413bf394bc7f5->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd_op_ctxt,rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->createContext());
CREATE_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt,rel_old_node_0871815e1594a9df->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
for(const auto& env0 : *rel_node_fe999ccddeb9a56a) {
auto range = rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_old_node_0871815e1594a9df->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_inc_delta_derv_insert_link_3e5413bf394bc7f5->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_derv_insert_link_3e5413bf394bc7f5_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2DeltaInsertRuleApplications[untypedTuple];
auto*& ruleSet2 = DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
if (ruleSet2 == nullptr) {
ruleSet2 = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_recorded++;
}
ruleSet2->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_delta_delta++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::InsRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
if(!(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->empty()) && !(rel_old_node_0871815e1594a9df->empty()) && !(rel_node_fe999ccddeb9a56a->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt,rel_inc_delta_derv_delete_link_f141c04e8f1208be->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt,rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->createContext());
CREATE_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt,rel_old_node_0871815e1594a9df->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
for(const auto& env0 : *rel_node_fe999ccddeb9a56a) {
auto range = rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_old_node_0871815e1594a9df->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_old_node_0871815e1594a9df_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_inc_delta_derv_delete_link_f141c04e8f1208be->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2DeltaDeleteRuleApplications[untypedTuple];
auto*& ruleSet2 = DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
if (ruleSet2 == nullptr) {
ruleSet2 = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
ruleSet2->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
DerivationManager::dredStats.del_ruleapp_delta_delta++;
}
if (ruleManager.isInRecursiveStratum(ruleApplication.ruleId)) {
auto*& ruleSetComplete = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_complete_scan_calls++;
DerivationManager::bumpDredSccCompleteScanCalls();
if (ruleSetComplete != nullptr) {
DerivationManager::dredStats.del_complete_scan_elems += ruleSetComplete->size();
DerivationManager::bumpDredSccCompleteScanElems(ruleSetComplete->size());
}
}
std::uint64_t __dred_overdelete_start = 0;
if (dredProfileEnabled) { __dred_overdelete_start = DerivationManager::nowNanos(); }
if (ruleSetComplete != nullptr) {
for (const auto& ruleApp: *ruleSetComplete) {
if(ruleManager.isRecursive(ruleApp.ruleId)) {
ruleSet->insert(ruleApp);
ruleSet2->insert(ruleApp);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_overdelete++;
DerivationManager::bumpDredSccOverdelete();
}
}
}
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelOverdelete,
        DerivationManager::elapsedNanos(__dred_overdelete_start));
}
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
if(!(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->empty()) && !(rel_node_fe999ccddeb9a56a->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_insert_link_3e5413bf394bc7f5_op_ctxt,rel_inc_delta_derv_insert_link_3e5413bf394bc7f5->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd_op_ctxt,rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
for(const auto& env0 : *rel_node_fe999ccddeb9a56a) {
auto range = rel_node_fe999ccddeb9a56a->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_inc_delta_derv_insert_link_3e5413bf394bc7f5->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_derv_insert_link_3e5413bf394bc7f5_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2DeltaInsertRuleApplications[untypedTuple];
auto*& ruleSet2 = DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
if (ruleSet2 == nullptr) {
ruleSet2 = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_recorded++;
}
ruleSet2->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_delta_delta++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::InsRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
if(!(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->empty()) && !(rel_node_fe999ccddeb9a56a->empty())) {
[&](){
CREATE_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt,rel_inc_delta_derv_delete_link_f141c04e8f1208be->createContext());
CREATE_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt,rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->createContext());
CREATE_OP_CONTEXT(rel_link_25780aa98023adee_op_ctxt,rel_link_25780aa98023adee->createContext());
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
for(const auto& env0 : *rel_node_fe999ccddeb9a56a) {
auto range = rel_node_fe999ccddeb9a56a->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env0[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
for(const auto& env1 : range) {
if( (ramBitCast<RamDomain>(env0[0]) != ramBitCast<RamDomain>(env1[0]))) {
auto range = rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->lowerUpperRange_2(Tuple<RamDomain,1>{{ramBitCast(env1[0])}},Tuple<RamDomain,1>{{ramBitCast<RamDomain>(MAX_RAM_SIGNED)}},READ_OP_CONTEXT(rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91_op_ctxt));
for(const auto& env2 : range) {
if( (ramBitCast<RamDomain>(env1[0]) != ramBitCast<RamDomain>(env2[0]))) {
Tuple<RamDomain,3> tuple{{ramBitCast(env0[0]),ramBitCast(env1[0]),ramBitCast(env2[0])}};
rel_inc_delta_derv_delete_link_f141c04e8f1208be->insert(tuple,READ_OP_CONTEXT(rel_inc_delta_derv_delete_link_f141c04e8f1208be_op_ctxt));
if (!detOptEnabled || !isDetRelation("link")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("link",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2DeltaDeleteRuleApplications[untypedTuple];
auto*& ruleSet2 = DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
if (ruleSet2 == nullptr) {
ruleSet2 = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
varValues.emplace_back(ramBitCast(env0[0]));
varValues.emplace_back(ramBitCast(env1[0]));
varValues.emplace_back(ramBitCast(env2[0]));
RuleApplication ruleApplication{1, varValues};
ruleSet->insert(ruleApplication);
ruleSet2->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
DerivationManager::dredStats.del_ruleapp_delta_delta++;
}
if (ruleManager.isInRecursiveStratum(ruleApplication.ruleId)) {
auto*& ruleSetComplete = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_complete_scan_calls++;
DerivationManager::bumpDredSccCompleteScanCalls();
if (ruleSetComplete != nullptr) {
DerivationManager::dredStats.del_complete_scan_elems += ruleSetComplete->size();
DerivationManager::bumpDredSccCompleteScanElems(ruleSetComplete->size());
}
}
std::uint64_t __dred_overdelete_start = 0;
if (dredProfileEnabled) { __dred_overdelete_start = DerivationManager::nowNanos(); }
if (ruleSetComplete != nullptr) {
for (const auto& ruleApp: *ruleSetComplete) {
if(ruleManager.isRecursive(ruleApp.ruleId)) {
ruleSet->insert(ruleApp);
ruleSet2->insert(ruleApp);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_overdelete++;
DerivationManager::bumpDredSccOverdelete();
}
}
}
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelOverdelete,
        DerivationManager::elapsedNanos(__dred_overdelete_start));
}
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
}
}
}
}
}
();}
{
const bool detRel = detOptEnabled && isDetRelation("link");
{
std::uint64_t __dred_delta_ins_start = 0;
if (dredProfileEnabled) { __dred_delta_ins_start = DerivationManager::nowNanos(); }
if (detRel) {
for(const auto& tupleDeltaDervInsert: *rel_inc_delta_derv_insert_link_3e5413bf394bc7f5) {
auto untypedDeltaDervTupleInsert = UntypedTuple::fromTypedTuple("link",tupleDeltaDervInsert);
std::size_t deltaInsertRuleAppCount = 0;
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_delta_tuples++;
DerivationManager::dredStats.ins_delta_ruleapps += deltaInsertRuleAppCount;
}
DerivationManager::recordDetDeltaInsert(untypedDeltaDervTupleInsert);
if(!isInputFact(untypedDeltaDervTupleInsert)) {
rel_inc_delta_tuple_insert_link_27f2434221834632->insert(tupleDeltaDervInsert);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_tuple_inserts++;
}
}
}
} else {
for(const auto& tupleDeltaDervInsert: *rel_inc_delta_derv_insert_link_3e5413bf394bc7f5) {
auto untypedDeltaDervTupleInsert = UntypedTuple::fromTypedTuple("link",tupleDeltaDervInsert);
std::size_t deltaInsertRuleAppCount = 0;
std::unordered_set<RuleApplication>* untypedDeltaDervTupleInsertRuleSet = nullptr;
if (!detRel) {
auto*& untypedDeltaDervTupleInsertRuleSetRef = DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications[untypedDeltaDervTupleInsert];
untypedDeltaDervTupleInsertRuleSet = untypedDeltaDervTupleInsertRuleSetRef;
if (untypedDeltaDervTupleInsertRuleSet != nullptr) { deltaInsertRuleAppCount = untypedDeltaDervTupleInsertRuleSet->size(); }
}
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_delta_tuples++;
DerivationManager::dredStats.ins_delta_ruleapps += deltaInsertRuleAppCount;
}
if (detRel) {
DerivationManager::recordDetDeltaInsert(untypedDeltaDervTupleInsert);
if(!isInputFact(untypedDeltaDervTupleInsert)) {
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_tuple_inserts++;
}
}
continue;
}
auto*& untypedDeltaDervTupleRuleSet = DerivationManager::untypedTuple2RuleApplications[untypedDeltaDervTupleInsert];

if (untypedDeltaDervTupleRuleSet == nullptr) {
untypedDeltaDervTupleRuleSet = untypedDeltaDervTupleInsertRuleSet;

if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_complete_sets_attached++;
}
if(!isInputFact(untypedDeltaDervTupleInsert)) {
rel_inc_delta_tuple_insert_link_27f2434221834632->insert(tupleDeltaDervInsert);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_tuple_inserts++;
}
}
} else {
untypedDeltaDervTupleRuleSet->insert(untypedDeltaDervTupleInsertRuleSet->begin(), untypedDeltaDervTupleInsertRuleSet->end());

if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_merges += deltaInsertRuleAppCount;
}
}
}
DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications.clear();
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::InsDeltaUnion,
        DerivationManager::elapsedNanos(__dred_delta_ins_start));
}
}
}
{
std::uint64_t __dred_delta_del_start = 0;
if (dredProfileEnabled) { __dred_delta_del_start = DerivationManager::nowNanos(); }
if (detRel) {
for(const auto& tupleDeltaDervDelete: *rel_inc_delta_derv_delete_link_f141c04e8f1208be) {
auto untypedDeltaDervTupleDelete = UntypedTuple::fromTypedTuple("link",tupleDeltaDervDelete);
std::size_t deltaDeleteRuleAppCount = 0;
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_delta_tuples++;
DerivationManager::dredStats.del_delta_ruleapps += deltaDeleteRuleAppCount;
DerivationManager::dredStats.del_ruleapp_erases += deltaDeleteRuleAppCount;
}
DerivationManager::recordDetDeltaDelete(untypedDeltaDervTupleDelete);
if(!isInputFact(untypedDeltaDervTupleDelete)) {
rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c->insert(tupleDeltaDervDelete);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_tuple_deletes++;
}
}
}
} else {
for(const auto& tupleDeltaDervDelete: *rel_inc_delta_derv_delete_link_f141c04e8f1208be) {
auto untypedDeltaDervTupleDelete = UntypedTuple::fromTypedTuple("link",tupleDeltaDervDelete);
std::size_t deltaDeleteRuleAppCount = 0;
std::unordered_set<RuleApplication>* untypedDeltaDervTupleDeleteRuleSet = nullptr;
if (!detRel) {
auto*& untypedDeltaDervTupleDeleteRuleSetRef = DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications[untypedDeltaDervTupleDelete];

untypedDeltaDervTupleDeleteRuleSet = untypedDeltaDervTupleDeleteRuleSetRef;
if (untypedDeltaDervTupleDeleteRuleSet != nullptr) { deltaDeleteRuleAppCount = untypedDeltaDervTupleDeleteRuleSet->size(); }
}
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_delta_tuples++;
DerivationManager::dredStats.del_delta_ruleapps += deltaDeleteRuleAppCount;
DerivationManager::dredStats.del_ruleapp_erases += deltaDeleteRuleAppCount;
}
if (detRel) {
DerivationManager::recordDetDeltaDelete(untypedDeltaDervTupleDelete);
if(!isInputFact(untypedDeltaDervTupleDelete)) {
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_tuple_deletes++;
}
}
continue;
}
auto*& untypedDeltaDervTupleRuleSet = DerivationManager::untypedTuple2RuleApplications[untypedDeltaDervTupleDelete];

std::uint64_t __dred_ruleapp_erase_start = 0;
if (dredProfileEnabled) { __dred_ruleapp_erase_start = DerivationManager::nowNanos(); }
for(const auto& deletedRuleAppl: *untypedDeltaDervTupleDeleteRuleSet) {
untypedDeltaDervTupleRuleSet->erase(deletedRuleAppl);

}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRuleappErase,
        DerivationManager::elapsedNanos(__dred_ruleapp_erase_start));
}
if (untypedDeltaDervTupleRuleSet->empty()) {
delete untypedDeltaDervTupleRuleSet;

DerivationManager::untypedTuple2RuleApplications.erase(untypedDeltaDervTupleDelete);

if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_complete_sets_freed++;
}
if(!isInputFact(untypedDeltaDervTupleDelete)) {
rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c->insert(tupleDeltaDervDelete);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_tuple_deletes++;
}
}
}
}
DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications.clear();
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelDeltaUnion,
        DerivationManager::elapsedNanos(__dred_delta_del_start));
}
}
}
for(const auto& deletedTuple: *rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c) {

rel_link_25780aa98023adee->erase(deletedTuple);

}

for(const auto& insertedTuple: *rel_inc_delta_tuple_insert_link_27f2434221834632) {

rel_link_25780aa98023adee->insert(insertedTuple);

}

}
if (performIO) {
try {std::map<std::string, std::string> directiveMap({{"IO","file"},{"attributeNames","x\ty\tz"},{"auxArity","0"},{"inc-delete","false"},{"inc-insert","false"},{"incDelta","false"},{"name","link"},{"operation","output"},{"output-dir","."},{"params","{\"records\": {}, \"relation\": {\"arity\": 3, \"params\": [\"x\", \"y\", \"z\"]}}"},{"types","{\"ADTs\": {}, \"records\": {}, \"relation\": {\"arity\": 3, \"types\": [\"i:number\", \"i:number\", \"i:number\"]}}"}});
if (outputDirectory == "-"){directiveMap["IO"] = "stdout"; directiveMap["headers"] = "true";}
else if (!outputDirectory.empty()) {directiveMap["output-dir"] = outputDirectory;}
{
FunctionTimer timer("writing relation rel_link_25780aa98023adee");
IOSystem::getInstance().getWriter(directiveMap, symTable, recordTable)->writeAll(*rel_link_25780aa98023adee);
}
} catch (std::exception& e) {std::cerr << e.what();exit(1);}
}
}

} // namespace  souffle

namespace  souffle {
using namespace souffle;
class Stratum_node_929b1c756d4c6a16 {
public:
 Stratum_node_929b1c756d4c6a16(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a);
void run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret);
private:
SymbolTable& symTable;
RecordTable& recordTable;
ConcurrentCache<std::string,std::regex>& regexCache;
bool& pruneImdtRels;
bool& performIO;
SignalHandler*& signalHandler;
std::atomic<std::size_t>& iter;
std::atomic<RamDomain>& ctr;
std::string& inputDirectory;
std::string& outputDirectory;
t_btree_100_i__0__2__1::Type* rel_node_fe999ccddeb9a56a;
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
 Stratum_node_929b1c756d4c6a16::Stratum_node_929b1c756d4c6a16(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a):
symTable(symTable),
recordTable(recordTable),
regexCache(regexCache),
pruneImdtRels(pruneImdtRels),
performIO(performIO),
signalHandler(signalHandler),
iter(iter),
ctr(ctr),
inputDirectory(inputDirectory),
outputDirectory(outputDirectory),
rel_node_fe999ccddeb9a56a(&rel_node_fe999ccddeb9a56a){
}

void Stratum_node_929b1c756d4c6a16::run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret){
signalHandler->setMsg(R"_(node(1).
in file test.dl [6:1-6:9])_");
[&](){
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
Tuple<RamDomain,1> tuple{{ramBitCast(RamSigned(1))}};
rel_node_fe999ccddeb9a56a->insert(tuple,READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
if (!detOptEnabled || !isDetRelation("node")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("node",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
RuleApplication ruleApplication{2, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
();signalHandler->setMsg(R"_(node(2).
in file test.dl [7:1-7:9])_");
[&](){
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
Tuple<RamDomain,1> tuple{{ramBitCast(RamSigned(2))}};
rel_node_fe999ccddeb9a56a->insert(tuple,READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
if (!detOptEnabled || !isDetRelation("node")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("node",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
RuleApplication ruleApplication{3, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
();signalHandler->setMsg(R"_(node(3).
in file test.dl [8:1-8:9])_");
[&](){
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
Tuple<RamDomain,1> tuple{{ramBitCast(RamSigned(3))}};
rel_node_fe999ccddeb9a56a->insert(tuple,READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
if (!detOptEnabled || !isDetRelation("node")) {
std::uint64_t __dred_record_start = 0;
if (dredProfileEnabled) { __dred_record_start = DerivationManager::nowNanos(); }
auto untypedTuple = UntypedTuple::fromTypedTuple("node",tuple);
auto*& ruleSet = DerivationManager::untypedTuple2RuleApplications[untypedTuple];
if (ruleSet == nullptr) {
ruleSet = new std::unordered_set<RuleApplication>();
}
std::vector<souffle::RamDomain> varValues{};
RuleApplication ruleApplication{4, varValues};
ruleSet->insert(ruleApplication);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_ruleapp_recorded++;
}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRecord, DerivationManager::elapsedNanos(__dred_record_start));
}
}
}
();}

} // namespace  souffle

namespace  souffle {
using namespace souffle;
class Stratum_node_inc_58e99e58c869190e {
public:
 Stratum_node_inc_58e99e58c869190e(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_000_i__0__1::Type& rel_inc_delta_derv_delete_node_08ae8c77909e6d75,t_btree_000_i__0__1::Type& rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd,t_btree_000_i__0__2__1::Type& rel_old_node_0871815e1594a9df,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a);
void run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret);
private:
SymbolTable& symTable;
RecordTable& recordTable;
ConcurrentCache<std::string,std::regex>& regexCache;
bool& pruneImdtRels;
bool& performIO;
SignalHandler*& signalHandler;
std::atomic<std::size_t>& iter;
std::atomic<RamDomain>& ctr;
std::string& inputDirectory;
std::string& outputDirectory;
t_btree_000_i__0__1::Type* rel_inc_delta_derv_delete_node_08ae8c77909e6d75;
t_btree_000_i__0__1::Type* rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5;
t_btree_000_i__0__2__1::Type* rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91;
t_btree_000_i__0__2__1::Type* rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd;
t_btree_000_i__0__2__1::Type* rel_old_node_0871815e1594a9df;
t_btree_100_i__0__2__1::Type* rel_node_fe999ccddeb9a56a;
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
 Stratum_node_inc_58e99e58c869190e::Stratum_node_inc_58e99e58c869190e(SymbolTable& symTable,RecordTable& recordTable,ConcurrentCache<std::string,std::regex>& regexCache,bool& pruneImdtRels,bool& performIO,SignalHandler*& signalHandler,std::atomic<std::size_t>& iter,std::atomic<RamDomain>& ctr,std::string& inputDirectory,std::string& outputDirectory,t_btree_000_i__0__1::Type& rel_inc_delta_derv_delete_node_08ae8c77909e6d75,t_btree_000_i__0__1::Type& rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,t_btree_000_i__0__2__1::Type& rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd,t_btree_000_i__0__2__1::Type& rel_old_node_0871815e1594a9df,t_btree_100_i__0__2__1::Type& rel_node_fe999ccddeb9a56a):
symTable(symTable),
recordTable(recordTable),
regexCache(regexCache),
pruneImdtRels(pruneImdtRels),
performIO(performIO),
signalHandler(signalHandler),
iter(iter),
ctr(ctr),
inputDirectory(inputDirectory),
outputDirectory(outputDirectory),
rel_inc_delta_derv_delete_node_08ae8c77909e6d75(&rel_inc_delta_derv_delete_node_08ae8c77909e6d75),
rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5(&rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5),
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91(&rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91),
rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd(&rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd),
rel_old_node_0871815e1594a9df(&rel_old_node_0871815e1594a9df),
rel_node_fe999ccddeb9a56a(&rel_node_fe999ccddeb9a56a){
}

void Stratum_node_inc_58e99e58c869190e::run([[maybe_unused]] const std::vector<RamDomain>& args,[[maybe_unused]] std::vector<RamDomain>& ret){
signalHandler->setMsg(R"_(node(1).
in file test.dl [6:1-6:9])_");
[&](){
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
Tuple<RamDomain,1> tuple{{ramBitCast(RamSigned(1))}};
rel_node_fe999ccddeb9a56a->insert(tuple,READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
}
();signalHandler->setMsg(R"_(node(2).
in file test.dl [7:1-7:9])_");
[&](){
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
Tuple<RamDomain,1> tuple{{ramBitCast(RamSigned(2))}};
rel_node_fe999ccddeb9a56a->insert(tuple,READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
}
();signalHandler->setMsg(R"_(node(3).
in file test.dl [8:1-8:9])_");
[&](){
CREATE_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt,rel_node_fe999ccddeb9a56a->createContext());
Tuple<RamDomain,1> tuple{{ramBitCast(RamSigned(3))}};
rel_node_fe999ccddeb9a56a->insert(tuple,READ_OP_CONTEXT(rel_node_fe999ccddeb9a56a_op_ctxt));
}
();{
const bool detRel = detOptEnabled && isDetRelation("node");
{
std::uint64_t __dred_delta_ins_start = 0;
if (dredProfileEnabled) { __dred_delta_ins_start = DerivationManager::nowNanos(); }
if (detRel) {
for(const auto& tupleDeltaDervInsert: *rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5) {
auto untypedDeltaDervTupleInsert = UntypedTuple::fromTypedTuple("node",tupleDeltaDervInsert);
std::size_t deltaInsertRuleAppCount = 0;
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_delta_tuples++;
DerivationManager::dredStats.ins_delta_ruleapps += deltaInsertRuleAppCount;
}
DerivationManager::recordDetDeltaInsert(untypedDeltaDervTupleInsert);
if(!isInputFact(untypedDeltaDervTupleInsert)) {
rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->insert(tupleDeltaDervInsert);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_tuple_inserts++;
}
}
}
} else {
for(const auto& tupleDeltaDervInsert: *rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5) {
auto untypedDeltaDervTupleInsert = UntypedTuple::fromTypedTuple("node",tupleDeltaDervInsert);
std::size_t deltaInsertRuleAppCount = 0;
std::unordered_set<RuleApplication>* untypedDeltaDervTupleInsertRuleSet = nullptr;
if (!detRel) {
auto*& untypedDeltaDervTupleInsertRuleSetRef = DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications[untypedDeltaDervTupleInsert];
untypedDeltaDervTupleInsertRuleSet = untypedDeltaDervTupleInsertRuleSetRef;
if (untypedDeltaDervTupleInsertRuleSet != nullptr) { deltaInsertRuleAppCount = untypedDeltaDervTupleInsertRuleSet->size(); }
}
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_delta_tuples++;
DerivationManager::dredStats.ins_delta_ruleapps += deltaInsertRuleAppCount;
}
if (detRel) {
DerivationManager::recordDetDeltaInsert(untypedDeltaDervTupleInsert);
if(!isInputFact(untypedDeltaDervTupleInsert)) {
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_tuple_inserts++;
}
}
continue;
}
auto*& untypedDeltaDervTupleRuleSet = DerivationManager::untypedTuple2RuleApplications[untypedDeltaDervTupleInsert];

if (untypedDeltaDervTupleRuleSet == nullptr) {
untypedDeltaDervTupleRuleSet = untypedDeltaDervTupleInsertRuleSet;

if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_complete_sets_attached++;
}
if(!isInputFact(untypedDeltaDervTupleInsert)) {
rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd->insert(tupleDeltaDervInsert);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_tuple_inserts++;
}
}
} else {
untypedDeltaDervTupleRuleSet->insert(untypedDeltaDervTupleInsertRuleSet->begin(), untypedDeltaDervTupleInsertRuleSet->end());

if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.ins_ruleapp_merges += deltaInsertRuleAppCount;
}
}
}
DerivationManager::untypedTuple2DeltaDeltaInsertRuleApplications.clear();
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::InsDeltaUnion,
        DerivationManager::elapsedNanos(__dred_delta_ins_start));
}
}
}
{
std::uint64_t __dred_delta_del_start = 0;
if (dredProfileEnabled) { __dred_delta_del_start = DerivationManager::nowNanos(); }
if (detRel) {
for(const auto& tupleDeltaDervDelete: *rel_inc_delta_derv_delete_node_08ae8c77909e6d75) {
auto untypedDeltaDervTupleDelete = UntypedTuple::fromTypedTuple("node",tupleDeltaDervDelete);
std::size_t deltaDeleteRuleAppCount = 0;
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_delta_tuples++;
DerivationManager::dredStats.del_delta_ruleapps += deltaDeleteRuleAppCount;
DerivationManager::dredStats.del_ruleapp_erases += deltaDeleteRuleAppCount;
}
DerivationManager::recordDetDeltaDelete(untypedDeltaDervTupleDelete);
if(!isInputFact(untypedDeltaDervTupleDelete)) {
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->insert(tupleDeltaDervDelete);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_tuple_deletes++;
}
}
}
} else {
for(const auto& tupleDeltaDervDelete: *rel_inc_delta_derv_delete_node_08ae8c77909e6d75) {
auto untypedDeltaDervTupleDelete = UntypedTuple::fromTypedTuple("node",tupleDeltaDervDelete);
std::size_t deltaDeleteRuleAppCount = 0;
std::unordered_set<RuleApplication>* untypedDeltaDervTupleDeleteRuleSet = nullptr;
if (!detRel) {
auto*& untypedDeltaDervTupleDeleteRuleSetRef = DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications[untypedDeltaDervTupleDelete];

untypedDeltaDervTupleDeleteRuleSet = untypedDeltaDervTupleDeleteRuleSetRef;
if (untypedDeltaDervTupleDeleteRuleSet != nullptr) { deltaDeleteRuleAppCount = untypedDeltaDervTupleDeleteRuleSet->size(); }
}
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_delta_tuples++;
DerivationManager::dredStats.del_delta_ruleapps += deltaDeleteRuleAppCount;
DerivationManager::dredStats.del_ruleapp_erases += deltaDeleteRuleAppCount;
}
if (detRel) {
DerivationManager::recordDetDeltaDelete(untypedDeltaDervTupleDelete);
if(!isInputFact(untypedDeltaDervTupleDelete)) {
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_tuple_deletes++;
}
}
continue;
}
auto*& untypedDeltaDervTupleRuleSet = DerivationManager::untypedTuple2RuleApplications[untypedDeltaDervTupleDelete];

std::uint64_t __dred_ruleapp_erase_start = 0;
if (dredProfileEnabled) { __dred_ruleapp_erase_start = DerivationManager::nowNanos(); }
for(const auto& deletedRuleAppl: *untypedDeltaDervTupleDeleteRuleSet) {
untypedDeltaDervTupleRuleSet->erase(deletedRuleAppl);

}
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelRuleappErase,
        DerivationManager::elapsedNanos(__dred_ruleapp_erase_start));
}
if (untypedDeltaDervTupleRuleSet->empty()) {
delete untypedDeltaDervTupleRuleSet;

DerivationManager::untypedTuple2RuleApplications.erase(untypedDeltaDervTupleDelete);

if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_complete_sets_freed++;
}
if(!isInputFact(untypedDeltaDervTupleDelete)) {
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91->insert(tupleDeltaDervDelete);
if (DerivationManager::isSemStatsEnabled()) {
DerivationManager::dredStats.del_tuple_deletes++;
}
}
}
}
DerivationManager::untypedTuple2DeltaDeltaDeleteRuleApplications.clear();
if (dredProfileEnabled) {
DerivationManager::addDredTime(DerivationManager::DredTimeBucket::DelDeltaUnion,
        DerivationManager::elapsedNanos(__dred_delta_del_start));
}
}
}
for(const auto& deletedTuple: *rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91) {

rel_node_fe999ccddeb9a56a->erase(deletedTuple);

}

for(const auto& insertedTuple: *rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd) {

rel_node_fe999ccddeb9a56a->insert(insertedTuple);

}

}
}

} // namespace  souffle

namespace  souffle {
using namespace souffle;
class Sf_test: public SouffleProgram {
public:
 Sf_test();
 ~Sf_test();
void run();
void runInc();
void runAll(std::string inputDirectoryArg = "",std::string outputDirectoryArg = "",bool performIOArg = true,bool pruneImdtRelsArg = false);
void runAllInc(std::string inputDirectoryArg = "",std::string outputDirectoryArg = "",bool performIOArg = true,bool pruneImdtRelsArg = false);
void printAll([[maybe_unused]] std::string outputDirectoryArg = "");
void loadAll([[maybe_unused]] std::string inputDirectoryArg = "");
void loadAllExcept([[maybe_unused]] std::string inputDirectoryArg = "");
void dumpInputs();
void dumpOutputs();
SymbolTable& getSymbolTable();
RecordTable& getRecordTable();
void setNumThreads(std::size_t numThreadsValue);
void executeSubroutine(std::string name,const std::vector<RamDomain>& args,std::vector<RamDomain>& ret);
private:
void runFunction(std::string inputDirectoryArg,std::string outputDirectoryArg,bool performIOArg,bool pruneImdtRelsArg);
void runFunctionInc(std::string inputDirectoryArg,std::string outputDirectoryArg,bool performIOArg,bool pruneImdtRelsArg);
SymbolTableImpl symTable;
SpecializedRecordTable<0> recordTable;
ConcurrentCache<std::string,std::regex> regexCache;
Own<t_btree_100_i__0__2__1::Type> rel_node_fe999ccddeb9a56a;
souffle::RelationWrapper<t_btree_100_i__0__2__1::Type> wrapper_rel_node_fe999ccddeb9a56a;
Own<t_btree_000_i__0__2__1::Type> rel_old_node_0871815e1594a9df;
Own<t_btree_000_i__0__1::Type> rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5;
souffle::RelationWrapper<t_btree_000_i__0__1::Type> wrapper_rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5;
Own<t_btree_000_i__0__1::Type> rel_inc_delta_derv_delete_node_08ae8c77909e6d75;
souffle::RelationWrapper<t_btree_000_i__0__1::Type> wrapper_rel_inc_delta_derv_delete_node_08ae8c77909e6d75;
Own<t_btree_000_i__0__2__1::Type> rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd;
souffle::RelationWrapper<t_btree_000_i__0__2__1::Type> wrapper_rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd;
Own<t_btree_000_i__0__2__1::Type> rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91;
souffle::RelationWrapper<t_btree_000_i__0__2__1::Type> wrapper_rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91;
Own<t_btree_000_i__0__1::Type> rel_tmp_node_615455c25cf239c0;
Own<t_btree_000_i__0__1::Type> rel_tmp2_node_67a4921d221b0e99;
Own<t_btree_000_i__0__1::Type> rel_tmp3_node_2af7ace367e60536;
Own<t_btree_000_i__0__1::Type> rel_tmp4_node_d3ce0ef40b24cf9b;
Own<t_btree_100_i__0__1::Type> rel_inc_tuple_overdelete_node_935497e64d4f6141;
Own<t_btree_000_i__0__1::Type> rel_inc_derv_overdelete_node_5bfac9a630719a4b;
Own<t_btree_000_i__0__1::Type> rel_inc_new_derv_rederive_node_a3160f62dd84ea25;
Own<t_btree_000_i__0__1::Type> rel_inc_delta_tuple_rederive_node_d2483722fe85af64;
Own<t_btree_000_i__0__1::Type> rel_delta_tuple_delete_node_d0828ab82e75248b;
Own<t_btree_000_i__0__1::Type> rel_delta_tuple_insert_node_6a9e9ba7c8706d38;
Own<t_btree_000_i__0__1::Type> rel_new_derv_delete_node_5e82f3dda20adb99;
Own<t_btree_000_i__0__1::Type> rel_new_derv_insert_node_58363a5f26853b50;
Own<t_btree_100_iii__0_1_2__111::Type> rel_link_25780aa98023adee;
souffle::RelationWrapper<t_btree_100_iii__0_1_2__111::Type> wrapper_rel_link_25780aa98023adee;
Own<t_btree_000_iii__0_1_2__111::Type> rel_old_link_f7dde17a98a706a7;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_delta_derv_insert_link_3e5413bf394bc7f5;
souffle::RelationWrapper<t_btree_000_iii__0_1_2__111::Type> wrapper_rel_inc_delta_derv_insert_link_3e5413bf394bc7f5;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_delta_derv_delete_link_f141c04e8f1208be;
souffle::RelationWrapper<t_btree_000_iii__0_1_2__111::Type> wrapper_rel_inc_delta_derv_delete_link_f141c04e8f1208be;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_delta_tuple_insert_link_27f2434221834632;
souffle::RelationWrapper<t_btree_000_iii__0_1_2__111::Type> wrapper_rel_inc_delta_tuple_insert_link_27f2434221834632;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c;
souffle::RelationWrapper<t_btree_000_iii__0_1_2__111::Type> wrapper_rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c;
Own<t_btree_000_iii__0_1_2__111::Type> rel_tmp_link_648ca9bec3d584ed;
Own<t_btree_000_iii__0_1_2__111::Type> rel_tmp2_link_e87e7f02657a4edd;
Own<t_btree_000_iii__0_1_2__111::Type> rel_tmp3_link_fea9602bee6e2fa3;
Own<t_btree_000_iii__0_1_2__111::Type> rel_tmp4_link_999487ffca8e7f9c;
Own<t_btree_100_iii__0_1_2__111::Type> rel_inc_tuple_overdelete_link_613a4765fa6ab38f;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_derv_overdelete_link_e96f34b0e42c754f;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_new_derv_rederive_link_da137fdb370ece83;
Own<t_btree_000_iii__0_1_2__111::Type> rel_inc_delta_tuple_rederive_link_c8e3007a59c285a9;
Own<t_btree_000_iii__0_1_2__111::Type> rel_delta_tuple_delete_link_c3b47b6cf1417955;
Own<t_btree_000_iii__0_1_2__111::Type> rel_delta_tuple_insert_link_241a6e2abfec590a;
Own<t_btree_000_iii__0_1_2__111::Type> rel_new_derv_delete_link_aa9dac1f3efdf68f;
Own<t_btree_000_iii__0_1_2__111::Type> rel_new_derv_insert_link_44bc07d33d636980;
Stratum_inc_table_update_8edbd431ea6611a3 stratum_inc_table_update_da18684048fa1d45;
Stratum_link_0e5ef0b0e5930000 stratum_link_058c17a5670637e1;
Stratum_link_inc_be29a7f985d100bf stratum_link_inc_1b7de9e795133f05;
Stratum_node_929b1c756d4c6a16 stratum_node_eb7ddbbf6867d2a8;
Stratum_node_inc_58e99e58c869190e stratum_node_inc_27f88db9dd399f2c;
SignalHandler* signalHandler{SignalHandler::instance()};
std::atomic<RamDomain> ctr{};
std::atomic<std::size_t> iter{};
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
 Sf_test::Sf_test():
symTable(),
recordTable(),
regexCache(),
rel_node_fe999ccddeb9a56a(mk<t_btree_100_i__0__2__1::Type>()),
wrapper_rel_node_fe999ccddeb9a56a(0, *rel_node_fe999ccddeb9a56a, *this, "node", std::array<const char *,1>{{"i:number"}}, std::array<const char *,1>{{"x"}}, 0),
rel_old_node_0871815e1594a9df(mk<t_btree_000_i__0__2__1::Type>()),
rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5(mk<t_btree_000_i__0__1::Type>()),
wrapper_rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5(1, *rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5, *this, "$inc_delta_derv_insert_node", std::array<const char *,1>{{"i:number"}}, std::array<const char *,1>{{"x"}}, 0),
rel_inc_delta_derv_delete_node_08ae8c77909e6d75(mk<t_btree_000_i__0__1::Type>()),
wrapper_rel_inc_delta_derv_delete_node_08ae8c77909e6d75(2, *rel_inc_delta_derv_delete_node_08ae8c77909e6d75, *this, "$inc_delta_derv_delete_node", std::array<const char *,1>{{"i:number"}}, std::array<const char *,1>{{"x"}}, 0),
rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd(mk<t_btree_000_i__0__2__1::Type>()),
wrapper_rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd(3, *rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd, *this, "$inc_delta_tuple_insert_node", std::array<const char *,1>{{"i:number"}}, std::array<const char *,1>{{"x"}}, 0),
rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91(mk<t_btree_000_i__0__2__1::Type>()),
wrapper_rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91(4, *rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91, *this, "$inc_delta_tuple_delete_node", std::array<const char *,1>{{"i:number"}}, std::array<const char *,1>{{"x"}}, 0),
rel_tmp_node_615455c25cf239c0(mk<t_btree_000_i__0__1::Type>()),
rel_tmp2_node_67a4921d221b0e99(mk<t_btree_000_i__0__1::Type>()),
rel_tmp3_node_2af7ace367e60536(mk<t_btree_000_i__0__1::Type>()),
rel_tmp4_node_d3ce0ef40b24cf9b(mk<t_btree_000_i__0__1::Type>()),
rel_inc_tuple_overdelete_node_935497e64d4f6141(mk<t_btree_100_i__0__1::Type>()),
rel_inc_derv_overdelete_node_5bfac9a630719a4b(mk<t_btree_000_i__0__1::Type>()),
rel_inc_new_derv_rederive_node_a3160f62dd84ea25(mk<t_btree_000_i__0__1::Type>()),
rel_inc_delta_tuple_rederive_node_d2483722fe85af64(mk<t_btree_000_i__0__1::Type>()),
rel_delta_tuple_delete_node_d0828ab82e75248b(mk<t_btree_000_i__0__1::Type>()),
rel_delta_tuple_insert_node_6a9e9ba7c8706d38(mk<t_btree_000_i__0__1::Type>()),
rel_new_derv_delete_node_5e82f3dda20adb99(mk<t_btree_000_i__0__1::Type>()),
rel_new_derv_insert_node_58363a5f26853b50(mk<t_btree_000_i__0__1::Type>()),
rel_link_25780aa98023adee(mk<t_btree_100_iii__0_1_2__111::Type>()),
wrapper_rel_link_25780aa98023adee(5, *rel_link_25780aa98023adee, *this, "link", std::array<const char *,3>{{"i:number","i:number","i:number"}}, std::array<const char *,3>{{"x","y","z"}}, 0),
rel_old_link_f7dde17a98a706a7(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_inc_delta_derv_insert_link_3e5413bf394bc7f5(mk<t_btree_000_iii__0_1_2__111::Type>()),
wrapper_rel_inc_delta_derv_insert_link_3e5413bf394bc7f5(6, *rel_inc_delta_derv_insert_link_3e5413bf394bc7f5, *this, "$inc_delta_derv_insert_link", std::array<const char *,3>{{"i:number","i:number","i:number"}}, std::array<const char *,3>{{"x","y","z"}}, 0),
rel_inc_delta_derv_delete_link_f141c04e8f1208be(mk<t_btree_000_iii__0_1_2__111::Type>()),
wrapper_rel_inc_delta_derv_delete_link_f141c04e8f1208be(7, *rel_inc_delta_derv_delete_link_f141c04e8f1208be, *this, "$inc_delta_derv_delete_link", std::array<const char *,3>{{"i:number","i:number","i:number"}}, std::array<const char *,3>{{"x","y","z"}}, 0),
rel_inc_delta_tuple_insert_link_27f2434221834632(mk<t_btree_000_iii__0_1_2__111::Type>()),
wrapper_rel_inc_delta_tuple_insert_link_27f2434221834632(8, *rel_inc_delta_tuple_insert_link_27f2434221834632, *this, "$inc_delta_tuple_insert_link", std::array<const char *,3>{{"i:number","i:number","i:number"}}, std::array<const char *,3>{{"x","y","z"}}, 0),
rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c(mk<t_btree_000_iii__0_1_2__111::Type>()),
wrapper_rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c(9, *rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c, *this, "$inc_delta_tuple_delete_link", std::array<const char *,3>{{"i:number","i:number","i:number"}}, std::array<const char *,3>{{"x","y","z"}}, 0),
rel_tmp_link_648ca9bec3d584ed(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_tmp2_link_e87e7f02657a4edd(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_tmp3_link_fea9602bee6e2fa3(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_tmp4_link_999487ffca8e7f9c(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_inc_tuple_overdelete_link_613a4765fa6ab38f(mk<t_btree_100_iii__0_1_2__111::Type>()),
rel_inc_derv_overdelete_link_e96f34b0e42c754f(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_inc_new_derv_rederive_link_da137fdb370ece83(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_inc_delta_tuple_rederive_link_c8e3007a59c285a9(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_delta_tuple_delete_link_c3b47b6cf1417955(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_delta_tuple_insert_link_241a6e2abfec590a(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_new_derv_delete_link_aa9dac1f3efdf68f(mk<t_btree_000_iii__0_1_2__111::Type>()),
rel_new_derv_insert_link_44bc07d33d636980(mk<t_btree_000_iii__0_1_2__111::Type>()),
stratum_inc_table_update_da18684048fa1d45(symTable,recordTable,regexCache,pruneImdtRels,performIO,signalHandler,iter,ctr,inputDirectory,outputDirectory,*rel_inc_delta_derv_delete_link_f141c04e8f1208be,*rel_inc_delta_derv_delete_node_08ae8c77909e6d75,*rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c,*rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,*rel_inc_derv_overdelete_link_e96f34b0e42c754f,*rel_inc_derv_overdelete_node_5bfac9a630719a4b,*rel_inc_tuple_overdelete_link_613a4765fa6ab38f,*rel_inc_tuple_overdelete_node_935497e64d4f6141,*rel_old_link_f7dde17a98a706a7,*rel_old_node_0871815e1594a9df,*rel_link_25780aa98023adee,*rel_node_fe999ccddeb9a56a),
stratum_link_058c17a5670637e1(symTable,recordTable,regexCache,pruneImdtRels,performIO,signalHandler,iter,ctr,inputDirectory,outputDirectory,*rel_link_25780aa98023adee,*rel_node_fe999ccddeb9a56a),
stratum_link_inc_1b7de9e795133f05(symTable,recordTable,regexCache,pruneImdtRels,performIO,signalHandler,iter,ctr,inputDirectory,outputDirectory,*rel_inc_delta_derv_delete_link_f141c04e8f1208be,*rel_inc_delta_derv_insert_link_3e5413bf394bc7f5,*rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c,*rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,*rel_inc_delta_tuple_insert_link_27f2434221834632,*rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd,*rel_old_link_f7dde17a98a706a7,*rel_old_node_0871815e1594a9df,*rel_link_25780aa98023adee,*rel_node_fe999ccddeb9a56a),
stratum_node_eb7ddbbf6867d2a8(symTable,recordTable,regexCache,pruneImdtRels,performIO,signalHandler,iter,ctr,inputDirectory,outputDirectory,*rel_node_fe999ccddeb9a56a),
stratum_node_inc_27f88db9dd399f2c(symTable,recordTable,regexCache,pruneImdtRels,performIO,signalHandler,iter,ctr,inputDirectory,outputDirectory,*rel_inc_delta_derv_delete_node_08ae8c77909e6d75,*rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5,*rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91,*rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd,*rel_old_node_0871815e1594a9df,*rel_node_fe999ccddeb9a56a){
addRelation("node", wrapper_rel_node_fe999ccddeb9a56a, false, false);
addRelation("$inc_delta_derv_insert_node", wrapper_rel_inc_delta_derv_insert_node_a28fa9d5afe2f8b5, false, false);
addRelation("$inc_delta_derv_delete_node", wrapper_rel_inc_delta_derv_delete_node_08ae8c77909e6d75, false, false);
addRelation("$inc_delta_tuple_insert_node", wrapper_rel_inc_delta_tuple_insert_node_4ffdd34c37ee8fdd, false, false);
addRelation("$inc_delta_tuple_delete_node", wrapper_rel_inc_delta_tuple_delete_node_3b23f496e3ef0d91, false, false);
addRelation("link", wrapper_rel_link_25780aa98023adee, false, true);
addRelation("$inc_delta_derv_insert_link", wrapper_rel_inc_delta_derv_insert_link_3e5413bf394bc7f5, false, false);
addRelation("$inc_delta_derv_delete_link", wrapper_rel_inc_delta_derv_delete_link_f141c04e8f1208be, false, false);
addRelation("$inc_delta_tuple_insert_link", wrapper_rel_inc_delta_tuple_insert_link_27f2434221834632, false, false);
addRelation("$inc_delta_tuple_delete_link", wrapper_rel_inc_delta_tuple_delete_link_8a4e396f3fdea13c, false, false);
}

 Sf_test::~Sf_test(){
}

void Sf_test::runFunction(std::string inputDirectoryArg,std::string outputDirectoryArg,bool performIOArg,bool pruneImdtRelsArg){

    this->inputDirectory  = std::move(inputDirectoryArg);
    this->outputDirectory = std::move(outputDirectoryArg);
    this->performIO       = performIOArg;
    this->pruneImdtRels   = pruneImdtRelsArg;

    // set default threads (in embedded mode)
    // if this is not set, and omp is used, the default omp setting of number of cores is used.
#if defined(_OPENMP)
    if (0 < getNumThreads()) { omp_set_num_threads(static_cast<int>(getNumThreads())); }
#endif

    signalHandler->set();
// -- query evaluation --
{
FunctionTimer timer("stratum_node");
 std::vector<RamDomain> args, ret;
stratum_node_eb7ddbbf6867d2a8.run(args, ret);
}
{
FunctionTimer timer("stratum_link");
 std::vector<RamDomain> args, ret;
stratum_link_058c17a5670637e1.run(args, ret);
}

// -- relation hint statistics --
signalHandler->reset();
}

void Sf_test::runFunctionInc(std::string inputDirectoryArg,std::string outputDirectoryArg,bool performIOArg,bool pruneImdtRelsArg){

    this->inputDirectory  = std::move(inputDirectoryArg);
    this->outputDirectory = std::move(outputDirectoryArg);
    this->performIO       = performIOArg;
    this->pruneImdtRels   = pruneImdtRelsArg;

    // set default threads (in embedded mode)
    // if this is not set, and omp is used, the default omp setting of number of cores is used.
#if defined(_OPENMP)
    if (0 < getNumThreads()) { omp_set_num_threads(static_cast<int>(getNumThreads())); }
#endif

    signalHandler->set();
// -- query evaluation --
{
FunctionTimer timer("stratum_inc_table_update");
 std::vector<RamDomain> args, ret;
stratum_inc_table_update_da18684048fa1d45.run(args, ret);
}
{
FunctionTimer timer("stratum_node_inc");
 std::vector<RamDomain> args, ret;
stratum_node_inc_27f88db9dd399f2c.run(args, ret);
}
{
FunctionTimer timer("stratum_link_inc");
 std::vector<RamDomain> args, ret;
stratum_link_inc_1b7de9e795133f05.run(args, ret);
}

// -- relation hint statistics --
signalHandler->reset();
}

void Sf_test::run(){
runFunction("", "", false, false);
}

void Sf_test::runInc(){
runFunctionInc("", "", false, false);
}

void Sf_test::runAll(std::string inputDirectoryArg,std::string outputDirectoryArg,bool performIOArg,bool pruneImdtRelsArg){
runFunction(inputDirectoryArg, outputDirectoryArg, performIOArg, pruneImdtRelsArg);
}

void Sf_test::runAllInc(std::string inputDirectoryArg,std::string outputDirectoryArg,bool performIOArg,bool pruneImdtRelsArg){
runFunctionInc(inputDirectoryArg, outputDirectoryArg, performIOArg, pruneImdtRelsArg);
}

void Sf_test::printAll([[maybe_unused]] std::string outputDirectoryArg){
try {std::map<std::string, std::string> directiveMap({{"IO","file"},{"attributeNames","x\ty\tz"},{"auxArity","0"},{"inc-delete","false"},{"inc-insert","false"},{"incDelta","false"},{"name","link"},{"operation","output"},{"output-dir","."},{"params","{\"records\": {}, \"relation\": {\"arity\": 3, \"params\": [\"x\", \"y\", \"z\"]}}"},{"types","{\"ADTs\": {}, \"records\": {}, \"relation\": {\"arity\": 3, \"types\": [\"i:number\", \"i:number\", \"i:number\"]}}"}});
if (!outputDirectoryArg.empty()) {directiveMap["output-dir"] = outputDirectoryArg;}
IOSystem::getInstance().getWriter(directiveMap, symTable, recordTable)->writeAll(*rel_link_25780aa98023adee);
} catch (std::exception& e) {std::cerr << e.what();exit(1);}
try {std::map<std::string, std::string> directiveMap({{"IO","file"},{"attributeNames","x\ty\tz"},{"auxArity","0"},{"inc-delete","false"},{"inc-insert","false"},{"incDelta","false"},{"name","link"},{"operation","output"},{"output-dir","."},{"params","{\"records\": {}, \"relation\": {\"arity\": 3, \"params\": [\"x\", \"y\", \"z\"]}}"},{"types","{\"ADTs\": {}, \"records\": {}, \"relation\": {\"arity\": 3, \"types\": [\"i:number\", \"i:number\", \"i:number\"]}}"}});
if (!outputDirectoryArg.empty()) {directiveMap["output-dir"] = outputDirectoryArg;}
IOSystem::getInstance().getWriter(directiveMap, symTable, recordTable)->writeAll(*rel_link_25780aa98023adee);
} catch (std::exception& e) {std::cerr << e.what();exit(1);}
}

void Sf_test::loadAll([[maybe_unused]] std::string inputDirectoryArg){
}

void Sf_test::loadAllExcept([[maybe_unused]] std::string inputDirectoryArg){
}

void Sf_test::dumpInputs(){
}

void Sf_test::dumpOutputs(){
try {std::map<std::string, std::string> rwOperation;
rwOperation["IO"] = "stdout";
rwOperation["name"] = "link";
rwOperation["types"] = "{\"relation\": {\"arity\": 3, \"auxArity\": 0, \"types\": [\"i:number\", \"i:number\", \"i:number\"]}}";
IOSystem::getInstance().getWriter(rwOperation, symTable, recordTable)->writeAll(*rel_link_25780aa98023adee);
} catch (std::exception& e) {std::cerr << e.what();exit(1);}
try {std::map<std::string, std::string> rwOperation;
rwOperation["IO"] = "stdout";
rwOperation["name"] = "link";
rwOperation["types"] = "{\"relation\": {\"arity\": 3, \"auxArity\": 0, \"types\": [\"i:number\", \"i:number\", \"i:number\"]}}";
IOSystem::getInstance().getWriter(rwOperation, symTable, recordTable)->writeAll(*rel_link_25780aa98023adee);
} catch (std::exception& e) {std::cerr << e.what();exit(1);}
}

SymbolTable& Sf_test::getSymbolTable(){
return symTable;
}

RecordTable& Sf_test::getRecordTable(){
return recordTable;
}

void Sf_test::setNumThreads(std::size_t numThreadsValue){
SouffleProgram::setNumThreads(numThreadsValue);
symTable.setNumLanes(getNumThreads());
recordTable.setNumLanes(getNumThreads());
regexCache.setNumLanes(getNumThreads());
}

void Sf_test::executeSubroutine(std::string name,const std::vector<RamDomain>& args,std::vector<RamDomain>& ret){
if (name == "inc_table_update") {
stratum_inc_table_update_da18684048fa1d45.run(args, ret);
return;}
if (name == "link") {
stratum_link_058c17a5670637e1.run(args, ret);
return;}
if (name == "link_inc") {
stratum_link_inc_1b7de9e795133f05.run(args, ret);
return;}
if (name == "node") {
stratum_node_eb7ddbbf6867d2a8.run(args, ret);
return;}
if (name == "node_inc") {
stratum_node_inc_27f88db9dd399f2c.run(args, ret);
return;}
fatal(("unknown subroutine " + name).c_str());
}

} // namespace  souffle
std::vector<std::pair<UntypedTuple,bool>> evidences;
namespace souffle {
SouffleProgram *newInstance_test(){return new  souffle::Sf_test;}
SymbolTable *getST_test(SouffleProgram *p){return &reinterpret_cast<souffle::Sf_test*>(p)->getSymbolTable();}
} // namespace souffle

#ifndef __EMBEDDED_SOUFFLE__
#include "souffle/CompiledOptions.h"
static const std::vector<std::string> det_rel_names = {"link","node"};
static const std::vector<std::size_t> det_rel_to_scc = {1,0};
static const std::vector<std::vector<std::size_t>> det_scc_succ = {{1},{}};
static const std::vector<std::size_t> det_scc_topo = {0,1};
static const std::vector<int> det_rule_seed = {0,0};
static const std::vector<std::string> det_evidence_rels = {};
int main(int argc, char** argv)
{
try{
souffle::CmdOptions opt(R"(test.dl)",
R"(.)",
R"(.)",
false,
R"()",
1);
opt.setLogFileName(R"(log.txt)");
opt.setDerivationOnly(false);
opt.setMergeBiImpEnabled(false);
opt.setPruneExtraEnabled(false);
opt.setStripMagicEnabled(true);
opt.setConstFoldEnabled(false);
opt.setSemModeToken("inc");
opt.setFcModeToken("inc-naive");
opt.setKnowledgeRepresentationToken("bdd");
opt.setFullEvaluatorToken("exact");
opt.setRewriteEngineToken("off");
opt.setRewriteSplitModeToken("naive");
opt.setRewriteDetectModeToken("dirty-frontier");
opt.setDetModeToken("auto");
opt.setDumpJsonEnabled(false);
opt.setDumpDotEnabled(false);
opt.setDumpStatEnabled(false);
opt.setDumpConstEnabled(false);
opt.setProfileStageToken("dred", false);
opt.setProfileStageToken("inc", false);
opt.setProfileStageToken("fc", false);
opt.setProfileStageToken("wmc", false);
opt.setProfileStageToken("inc-delete", false);
opt.setProfileStageToken("inc-regional", false);
opt.setProfileStageToken("inc-regional-heavy", false);
opt.setProfileStageToken("dep-graph", false);
opt.setApproxBackendToken("none");
opt.setIncRegionalTraceTuples(R"()");
if (!opt.parse(argc,argv)) return 1;
detOptEnabled = opt.isDetOptEnabled();
detForceEnabled = opt.isDetForceEnabled();
dredProfileEnabled = opt.isDredProfileEnabled();
incProfileEnabled = opt.isIncProfileEnabled();
incRegionalProfileEnabled = opt.isIncRegionalProfileEnabled();
incRegionalProfileHeavyEnabled = opt.isIncRegionalProfileHeavyEnabled();
incRegionalTraceTuples = opt.getIncRegionalTraceTuples();
depGraphProfileEnabled = opt.isDepGraphProfileEnabled();
reuseVarIndexEnabled = opt.isReuseVarIndexEnabled();
incReorderEnabled = opt.isIncReorderEnabled();
souffle::Sf_test obj;
if (opt.getKnowledgeRepresentation() == "bdd") {
obj.setKnowledge(souffle::Knowledge::BDD);
} else if (opt.getKnowledgeRepresentation() == "sdd") {
obj.setKnowledge(souffle::Knowledge::SDD);
} else { std::cout << "opt.getKnowledgeRepresentation()" << opt.getKnowledgeRepresentation() << std::endl;
 assert(false && "unknown knowledge representation"); }
#if defined(_OPENMP) 
obj.setNumThreads(opt.getNumJobs());

#endif
Debugger& debugger = Debugger::getInstance();
std::string logBase = basenameFromPath(opt.getLogFileName());
std::string reportFileName = generateFilename(logBase, ".json");
std::string reportFile = souffle::problog::makeOutputPath(opt, reportFileName);
std::string reportTerminationFile = reportFile + ".termination";
debugger.setReportOutputFile(reportFile);
debugger.setRunStatus("running");
souffle::SignalHandler::instance()->setTerminationStatusFile(reportTerminationFile);
souffle::SignalHandler::instance()->set();
debugger.startTurn();
auto parseProbFast = [](const std::string& line, double& probOut) {
    const char* p = line.c_str();
    while (*p != '\0' && std::isspace(static_cast<unsigned char>(*p))) { ++p; }
    if (*p == '\0') {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    double parsed = std::strtod(p, &end);
    if (p == end || errno == ERANGE || parsed < 0.0 || parsed > 1.0) {
        return false;
    }
    probOut = parsed;
    return true;
};
auto parseFactFieldsFast = [](const std::string& line, std::vector<souffle::RamDomain>& fields) {
    fields.clear();
    const char* p = line.c_str();
    while (*p != '\0') {
        while (*p != '\0' && std::isspace(static_cast<unsigned char>(*p))) { ++p; }
        if (*p == '\0') {
            break;
        }
        errno = 0;
        char* end = nullptr;
        long long value = std::strtoll(p, &end, 10);
        if (p == end || errno == ERANGE) {
            break;
        }
        if (value < static_cast<long long>(std::numeric_limits<souffle::RamDomain>::min()) ||
                value > static_cast<long long>(std::numeric_limits<souffle::RamDomain>::max())) {
            break;
        }
        fields.push_back(static_cast<souffle::RamDomain>(value));
        p = end;
    }
};
try {
if (detOptEnabled) {
auto* detStage = debugger.startStage(StageKind::IO_LOAD_FULL);
auto detNowMs = [](auto start) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start).count();
};
{
auto preStart = std::chrono::steady_clock::now();
fact_prob.clear();
relationHasProbFact.clear();
auto preMs = detNowMs(preStart);
std::cout << "[det-opt] prepass took " << preMs << " ms" << std::endl;
if (detStage) detStage->logMessage(Level::INFO, "prepass_ms=" + std::to_string(preMs));
}
{
auto analyzeStart = std::chrono::steady_clock::now();
std::unordered_map<std::string, std::size_t> detRelIndex;
detRelIndex.reserve(det_rel_names.size());
for (std::size_t i = 0; i < det_rel_names.size(); ++i) {
    detRelIndex.emplace(det_rel_names[i], i);
}
std::vector<bool> probScc(det_scc_succ.size(), false);
for (std::size_t i = 0; i < det_rel_names.size(); ++i) {
    if (det_rule_seed[i]) { probScc[det_rel_to_scc[i]] = true; }
    auto it = relationHasProbFact.find(det_rel_names[i]);
    if (it != relationHasProbFact.end() && it->second) {
        probScc[det_rel_to_scc[i]] = true;
    }
}
for (auto sccId : det_scc_topo) {
    if (!probScc[sccId]) continue;
    for (auto succ : det_scc_succ[sccId]) {
        probScc[succ] = true;
    }
}
std::vector<bool> relIsDet(det_rel_names.size(), false);
for (std::size_t i = 0; i < det_rel_names.size(); ++i) {
    relIsDet[i] = !probScc[det_rel_to_scc[i]];
}
for (const auto& rel : det_evidence_rels) {
    auto it = detRelIndex.find(rel);
    if (it != detRelIndex.end()) {
        relIsDet[it->second] = true;
    }
}
relationIsDet.clear();
relationIsDet.reserve(det_rel_names.size());
for (std::size_t i = 0; i < det_rel_names.size(); ++i) {
    relationIsDet[det_rel_names[i]] = relIsDet[i];
}
auto analyzeMs = detNowMs(analyzeStart);
std::cout << "[det-opt] analyze took " << analyzeMs << " ms" << std::endl;
if (detStage) detStage->logMessage(Level::INFO, "analyze_ms=" + std::to_string(analyzeMs));

auto dumpStart = std::chrono::steady_clock::now();
std::string detPath = souffle::problog::makeOutputPath(opt, "det-relations.txt");
std::ofstream detOut(detPath);
detOut << "relation\tscc\trule_seed\tfact_seed\tprob_scc\tdet\n";
for (std::size_t i = 0; i < det_rel_names.size(); ++i) {
    bool factSeed = false;
    auto it = relationHasProbFact.find(det_rel_names[i]);
    if (it != relationHasProbFact.end() && it->second) { factSeed = true; }
    std::size_t sccId = det_rel_to_scc[i];
    detOut << det_rel_names[i] << "\t" << sccId << "\t" << det_rule_seed[i]
           << "\t" << (factSeed ? 1 : 0) << "\t" << (probScc[sccId] ? 1 : 0)
           << "\t" << (relIsDet[i] ? 1 : 0) << "\n";
}
std::string detSccPath = souffle::problog::makeOutputPath(opt, "det-scc.txt");
std::ofstream detSccOut(detSccPath);
detSccOut << "scc\tprob\trelations\n";
for (std::size_t sccId = 0; sccId < det_scc_succ.size(); ++sccId) {
    detSccOut << sccId << "\t" << (probScc[sccId] ? 1 : 0) << "\t";
    bool first = true;
    for (std::size_t i = 0; i < det_rel_names.size(); ++i) {
        if (det_rel_to_scc[i] != sccId) continue;
        if (!first) detSccOut << ",";
        detSccOut << det_rel_names[i];
        first = false;
    }
    detSccOut << "\n";
}
auto dumpMs = detNowMs(dumpStart);
std::cout << "[det-opt] dump took " << dumpMs << " ms" << std::endl;
if (detStage) detStage->logMessage(Level::INFO, "dump_ms=" + std::to_string(dumpMs));
}
debugger.endStage();
}
debugger.startStage(StageKind::SEMINAIVE_FULL);
obj.runAll(opt.getInputFileDir(), opt.getOutputFileDir());
debugger.endStage();
souffle::SignalHandler::instance()->setTerminationStatusFile(reportTerminationFile);
souffle::SignalHandler::instance()->set();
if (!detOptEnabled) {
debugger.startStage(StageKind::IO_LOAD_FULL);
{
FunctionTimer timer("Reading fact probability from " + opt.getInputFileDir());
}
debugger.endStage();
}
debugger.startStage(StageKind::CONSTRUCT_RULE_FULL);
const Atom rule1_head = Atom("link", std::vector<SymbolicField>{SymbolicField::makeVariable("x"), SymbolicField::makeVariable("y"), SymbolicField::makeVariable("z")});
const Atom atom_1_1 = Atom{"node", {SymbolicField::makeVariable("x")}};
const Atom atom_1_2 = Atom{"node", {SymbolicField::makeVariable("y")}};
const Atom atom_1_3 = Atom{"node", {SymbolicField::makeVariable("z")}};
const Rule rule1 = Rule(1,rule1_head, {atom_1_1, atom_1_2, atom_1_3}, {"x", "y", "z"}, 1.000000, 0, 0, false);
const Atom rule2_head = Atom("node", std::vector<SymbolicField>{SymbolicField{1}});
const Rule rule2 = Rule(2,rule2_head, {}, {}, 1.000000, 0, 0, false);
const Atom rule3_head = Atom("node", std::vector<SymbolicField>{SymbolicField{2}});
const Rule rule3 = Rule(3,rule3_head, {}, {}, 1.000000, 0, 0, false);
const Atom rule4_head = Atom("node", std::vector<SymbolicField>{SymbolicField{3}});
const Rule rule4 = Rule(4,rule4_head, {}, {}, 1.000000, 0, 0, false);
ruleManager = RuleManager({rule1, rule2, rule3, rule4}, {});
QueryManager queryManager = QueryManager({});
debugger.endStage();
souffle::problog::setFullOnlyMode(false);
souffle::problog::runPipeline(opt, obj, ruleManager, queryManager, fact_prob, evidences, true);
debugger.setRunStatus("completed");
debugger.dumpReportJsonToFile();
std::cout << "[pipeline] debugger log: " << reportFileName << std::endl;
souffle::SignalHandler::instance()->reset();
// debugger.printReport(std::cout);
} catch (std::exception& e) { debugger.setRunStatus("exception"); debugger.dumpReportJsonToFile(); souffle::SignalHandler::instance()->reset(); std::cerr << "Problog calc failed" << e.what() << std::endl;}
return 0;
} catch(std::exception &e) { souffle::SignalHandler::instance()->error(e.what());}
}
#endif

namespace  souffle {
using namespace souffle;
class factory_Sf_test: souffle::ProgramFactory {
public:
souffle::SouffleProgram* newInstance();
 factory_Sf_test();
private:
};
} // namespace  souffle
namespace  souffle {
using namespace souffle;
souffle::SouffleProgram* factory_Sf_test::newInstance(){
return new  souffle::Sf_test();
}

 factory_Sf_test::factory_Sf_test():
souffle::ProgramFactory("test"){
}

} // namespace  souffle
namespace souffle {

#ifdef __EMBEDDED_SOUFFLE__
extern "C" {
souffle::factory_Sf_test __factory_Sf_test_instance;
}
#endif
} // namespace souffle

