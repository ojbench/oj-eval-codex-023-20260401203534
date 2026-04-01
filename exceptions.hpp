#ifndef SJTU_EXCEPTIONS_HPP
#define SJTU_EXCEPTIONS_HPP
#include <string>
namespace sjtu {
class exception {
protected:
    const std::string variant = ;
    std::string detail = ;
public:
    exception() {}
    exception(const exception &ec) : variant(ec.variant), detail(ec.detail) {}
    virtual std::string what() { return variant + 
