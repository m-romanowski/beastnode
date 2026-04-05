#ifndef BEASTNODE_TYPE_TYPEDEF_H_
#define BEASTNODE_TYPE_TYPEDEF_H_

#include <boost/multiprecision/number.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>

namespace beastnode
{
    typedef unsigned long long quint64_t;
    typedef unsigned int quint32_t;
    typedef unsigned char qbyte_t;
    typedef unsigned long qdword_t;
    typedef boost::multiprecision::number<boost::multiprecision::cpp_dec_float<0>> qdecimal_t;
    typedef std::vector<qbyte_t> qbytearray_t;
    typedef std::shared_ptr<std::string> qstring_ptr_t;
    typedef std::shared_ptr<qbytearray_t> qbytearray_ptr_t;
}

#endif // BEASTNODE_TYPE_TYPEDEF_H_
