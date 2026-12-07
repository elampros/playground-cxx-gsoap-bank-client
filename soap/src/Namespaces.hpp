// Namespaces.hpp - the XML namespace table gSOAP needs. Internal to bank_soap.
//
// gSOAP's library refers to a global `namespaces` table, which the generated
// BankSoap.nsmap defines. It lives in exactly one object (Namespaces.cpp), and
// whoever makes a context takes it from here, so that object is always linked.
#ifndef BANK_SOAP_NAMESPACES_HPP
#define BANK_SOAP_NAMESPACES_HPP

#include "soapH.h"

namespace bank {
namespace soap {

const struct Namespace* bankNamespaces();

} // namespace soap
} // namespace bank

#endif
