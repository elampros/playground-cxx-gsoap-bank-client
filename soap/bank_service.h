// The soapcpp2 input: what wsdl2h made of the WSDL, plus the one thing the
// WSDL leaves out.
//
// The service sends a Session element in the SOAP Header of every answer and
// expects it back in the next request (it carries our simulated writes), but
// the WSDL binds no soap:header, so wsdl2h does not declare one. We do.

#import "bank.h"

struct SOAP_ENV__Header {
    std::string *bank__Session;  // optional: absent until the first write
};
