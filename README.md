# gsoap-bank-play1

A menu-driven command line client for the [sondahub Bank SOAP service](https://api.sondahub.com/soap/bank?wsdl),
built on gSOAP, in C++11.

The point of the design: **gSOAP stays in one library**. Services and the CLI
work with our own DTOs (`bank::Customer`, `bank::Account`, ...) and our own
errors, and never see a generated type.

```
Bank
====
https://api.sondahub.com/soap/bank · session: 1 write kept
  1. Customers …
  2. Accounts …
  3. Cards …
  4. Transactions …
  5. Transfers …
  6. FX rates …
  7. Session …
  0. Exit
>
```

## Build and run

Needs gSOAP 2.8 with SSL (`wsdl2h`, `soapcpp2`, `libgsoapssl++`), OpenSSL,
zlib, json-c and CMake 3.14+.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure

./build/app/bank-client
./build/app/bank-client --trace bank.trace        # every SOAP request/answer appended to a file
./build/app/bank-client --sample-config > bank-client.json
```

Settings are optional: with no file the client talks to the public service.
`./bank-client.json` is read when it exists, or pass `--config FILE`.

## Using it

Menus are numbered; `0` goes back. Lists page through the service's data:

| command          | does                                                         |
|------------------|--------------------------------------------------------------|
| `n` / `p`        | next / previous page                                         |
| `g 7`            | go to page 7                                                 |
| `/garcia`        | free-text search (`/` alone clears it)                       |
| `f status=active`| add a filter; operator suffixes work: `amount_lt=0`, `status_in=active,frozen` |
| `s -booked_at`   | sort (`-` for descending; `s` alone clears it)               |
| `c`              | clear search, filters and sort                               |
| `42`             | open record 42                                               |

A record opens with links to what it relates to (a customer's accounts, an
account's transactions and cards, a transfer's accounts ...) and with what can
be done to it: `e` edit, `d` delete, and per kind `x` close an account, `b`
block a card, `r` reverse a transaction, `i` issue a card, `r` record a
transaction on an account.

Editing shows each current value; Enter keeps it. Only what you change is
sent, after a "before → after" confirmation. Deleting asks you to type the id.

### The rules

The service itself checks little (it will set a balance or delete a customer
who holds accounts), so the services hold the bank's rules:

| record      | create                                         | change                                              | delete                         |
|-------------|------------------------------------------------|-----------------------------------------------------|--------------------------------|
| customer    | name, email required; formats checked          | the same checks; name/email cannot be emptied       | only without accounts          |
| account     | customer, type required; ISO currency          | nickname, status, interest, credit limit (credit only); never balances; closes only at zero; closed is final | only closed, without cards |
| card        | to the account's holder; credit card needs a credit account; defaults: holder's name, 4-year expiry, active | status, daily limit, contactless, holder name; lost/expired never active again | only when not active (block first) |
| transaction | on an active account; account's currency; card must be on the account; booked now by default | description, merchant, category; reverse a posted one | only pending                   |
| transfer    | both accounts active, same currency, enough available | description only                              | only pending or failed         |
| FX rate     | new pair only; BASE/QUOTE; bid ≤ rate ≤ ask    | rate, bid, ask, 24h change; as_of becomes now       | yes                            |

**About writes.** The service is a test server: it never stores what you
write. It answers each write with a session token carrying every change so far,
and the client sends the token back on every call, so you see your own new
customers, accounts and transfers. *Session → Start over* drops the token.

## Layout

```
wsdl/bank.wsdl            the WSDL, vendored: builds do not fetch it
include/bank/             bank_core: DTOs, Nullable, Error, Enums, BankGateway (interface)
soap/                     bank_soap: the only place gSOAP exists
  typemap.dat               wsdl2h: prefix "bank"
  bank_service.h            soapcpp2 input: adds the Session SOAP header the WSDL leaves out
  include/bank/soap/        SoapGateway.hpp: makeSoapGateway(options) -> BankGateway (no gSOAP in it)
  src/                      SoapClient (context, TLS, session token, fault -> exception),
                            Mapping (generated types <-> DTOs), SoapGateway (6 entities x 5 ops)
services/                 bank_services: one service per record kind, with the rules above
cli/                      bank_cli: Console, Menu, ListBrowser, Editing, Views,
                            BankApp (menus) + one *Screens.cpp per record kind
app/                      bank-client: settings (app-config-cxx) and wiring
tests/                    unit (fake gateway), soap (mapping), live, isolation check
```

Dependencies point one way: `app → cli → services → core ← soap`. Only `app`
links `bank_soap`.

### The SOAP layer

- Code is generated at build time from `wsdl/bank.wsdl` into `build/soap/generated/`;
  nothing generated is committed.
- The 30 operations are 5 shapes over 6 record kinds. Each kind is described once
  by a traits struct in `soap/src/SoapGateway.cpp`; one template implements the five
  operations for all of them.
- Every call goes through `SoapClient::invoke`: send the session token, call,
  turn failures into `bank::Error`, keep the new token, copy the answer out, free
  all gSOAP memory. No DTO points into gSOAP memory.
- A `ServiceFault` becomes `ValidationError` (with the per-field errors),
  `NotFoundError`, `ConflictError`, `PreconditionError` ...; HTTP 429 becomes
  `RateLimitedError`; network and TLS problems become `TransportError` /
  `TimeoutError`.
- Absent fields are left out of requests, not sent as `xsi:nil`, so an update
  changes only what it carries.

### Keeping gSOAP in its box

1. `soap_isolation` (ctest) scans everything outside `soap/src` for gSOAP names
   (`soapH.h`, `struct soap`, `bank__*`, `SOAP_*`, `*_USCORE*` ...).
2. Structurally: no target but `bank_soap` (and its own tests) gets gSOAP's
   include path, so an `#include "soapH.h"` elsewhere does not compile.
3. A test checks our enumeration lists (`bank/Enums.hpp`) against the generated
   ones, so they cannot drift from the WSDL.

## Tests

| suite            | what                                                  | needs        |
|------------------|-------------------------------------------------------|--------------|
| `unit`           | core, services and the CLI (scripted) over a fake gateway | nothing  |
| `soap`           | mapping both ways, enums vs WSDL, list requests        | nothing      |
| `live`           | the real service: paging, session, faults, unreachable | `BANK_LIVE_TESTS=1` |
| `soap_isolation` | no gSOAP outside the SOAP layer                        | nothing      |

## Reused from our other projects

- [mysql-cpp-wrapper](https://github.com/elampros/mysql-cpp-wrapper): `Nullable<T>`,
  the error hierarchy's shape, the test harness (`tests/Test.hpp`), the isolation check.
- [app-vault-cxx](https://github.com/elampros/app-vault-cxx): the transport behind
  an interface, so everything above it is testable without a socket.
- [app-config-cxx](https://github.com/elampros/app-config-cxx) and
  [jsonw](https://github.com/elampros/jsonw): the settings file (FetchContent, pinned).

## Notes

- The public service rate-limits (HTTP 429, Cloudflare). The client says so
  and the menu stays usable; wait a minute and retry.
- Server-set fields the test service leaves empty on new records (a new
  card's masked number, a new transaction's reference and balance after) show
  as `-`; the client does not invent them.
