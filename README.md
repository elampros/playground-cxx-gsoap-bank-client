# gsoap-bank-play1

[![ci](https://github.com/elampros/playground-cxx-gsoap-bank-client/actions/workflows/ci.yml/badge.svg)](https://github.com/elampros/playground-cxx-gsoap-bank-client/actions/workflows/ci.yml)
![C++11](https://img.shields.io/badge/C%2B%2B-11-blue)
![gSOAP](https://img.shields.io/badge/gSOAP-2.8-blue)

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

Build options: `-DBANK_WERROR=ON` (warnings in our code are errors),
`-DBANK_SANITIZE=ON` (AddressSanitizer + UndefinedBehaviorSanitizer),
`-DBANK_BUILD_TESTS=OFF`.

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
| account     | customer, type required; ISO currency; opens active, empty, dated today | nickname, status, interest, credit limit (credit only); never balances; closes only at zero; closed is final | only closed, without cards |
| card        | to the account's holder; credit card needs a credit account; defaults: holder's name, 4-year expiry, active | status, daily limit, contactless, holder name; lost/expired never active again | only when not active (block first) |
| transaction | on an active account; account's currency; card must be on the account; booked now by default | description, merchant, category; reverse a posted one | only pending                   |
| transfer    | both accounts active, same currency, enough available | description only                              | only pending or failed         |
| FX rate     | new pair only; BASE/QUOTE; bid ≤ rate ≤ ask    | rate, bid, ask, 24h change; as_of becomes now       | yes                            |

**About writes.** The service is a test server: it never stores what you
write. It answers each write with a session token carrying every change so far,
and the client sends the token back on every call, so you see your own new
customers, accounts and transfers. *Session → Start over* drops the token.

## A full session

One cycle through the client, against the live service, recorded through a
terminal (`--no-colour`) and not edited: what you see after a prompt is what was
typed. In order:

1. **Customers → Create**: Ελένη Παπαδοπούλου, premium. The main menu now
   counts *1 write kept*: the session token at work.
2. **Accounts → Open**: a GBP checking account for her (id 641). It opens
   active, with a zero balance, dated today.
3. **Transfers → Make**: 150.75 GBP (typed `150,75`) from account 2 to the new
   account.
4. **Accounts → Show 641**: the balance is now 150.75. `t` lists the credit
   transaction the transfer wrote.
5. `x` (close) is **refused**: an account closes only at a zero balance.
6. `i` issues a debit card on the account, to its holder, expiring in four years.
7. **Session → Start over**: the 4 writes are forgotten and the data is
   pristine again.

```text
Bank
====
https://api.sondahub.com/soap/bank · session: none (pristine data)
  1. Customers …
  2. Accounts …
  3. Cards …
  4. Transactions …
  5. Transfers …
  6. FX rates …
  7. Session …
  0. Exit
> 1

Bank › Customers
================
  1. Browse customers
  2. Show a customer
  3. Accounts of a customer
  4. Create a customer
  5. Edit a customer
  6. Delete a customer
  0. Back
> 4

New customer
============
Fields marked optional may be left empty.
Name: Ελένη Παπαδοπούλου
Email: eleni@example.gr
Phone (optional):
Date of birth, YYYY-MM-DD (optional): 1985-04-12
  1) retail  2) premium  3) business  4) student
Segment (optional): 2

  id            : -
  name          : Ελένη Παπαδοπούλου
  email         : eleni@example.gr
  phone         : -
  date of birth : 1985-04-12
  address       : -
  segment       : premium
  kyc status    : -
  risk score    : -
  created       : -
  updated       : -
Create this customer? [y/n]: y
Created customer 401.

Customer 401
============
  id            : 401
  name          : Ελένη Παπαδοπούλου
  email         : eleni@example.gr
  phone         : -
  date of birth : 1985-04-12
  address       : -
  segment       : premium
  kyc status    : -
  risk score    : -
  created       : 2026-12-07 18:39
  updated       : 2026-12-07 18:39
(Enter to continue)

Bank › Customers
================
  1. Browse customers
  2. Show a customer
  3. Accounts of a customer
  4. Create a customer
  5. Edit a customer
  6. Delete a customer
  0. Back
> 0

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
> 2

Bank › Accounts
===============
  1. Browse accounts
  2. Show an account
  3. Transactions of an account
  4. Cards of an account
  5. Open an account
  6. Edit an account
  7. Close an account
  8. Delete an account
  0. Back
> 5

New account
===========
Customer id: 401
  for Ελένη Παπαδοπούλου <eleni@example.gr>
  1) checking  2) savings  3) credit  4) loan
Type: 1
Currency, e.g. EUR (optional): GBP
Nickname (optional): Καθημερινός

  id              : -
  number          : -
  iban            : -
  customer id     : 401
  type            : checking
  nickname        : Καθημερινός
  currency        : GBP
  balance         : -
  available       : -
  credit limit    : -
  interest rate % : -
  status          : -
  opened          : -
  created         : -
  updated         : -
Open this account? [y/n]: y
Opened account 641 (account 641).

Account 641
===========
  id              : 641
  number          : -
  iban            : -
  customer id     : 401
  type            : checking
  nickname        : Καθημερινός
  currency        : GBP
  balance         : 0.00 GBP
  available       : 0.00 GBP
  credit limit    : -
  interest rate % : -
  status          : active
  opened          : 2026-12-07
  created         : 2026-12-07 18:39
  updated         : 2026-12-07 18:39
(Enter to continue)

Bank › Accounts
===============
  1. Browse accounts
  2. Show an account
  3. Transactions of an account
  4. Cards of an account
  5. Open an account
  6. Edit an account
  7. Close an account
  8. Delete an account
  0. Back
> 0

Bank
====
https://api.sondahub.com/soap/bank · session: 2 writes kept
  1. Customers …
  2. Accounts …
  3. Cards …
  4. Transactions …
  5. Transfers …
  6. FX rates …
  7. Session …
  0. Exit
> 5

Bank › Transfers
================
  1. Browse transfers
  2. Show a transfer
  3. Make a transfer
  4. Edit a transfer's description
  5. Delete a pending or failed transfer
  0. Back
> 3

New transfer
============
From account id: 2
  SH-5239-6931-3680 · checking · available 3265.93 GBP
To account id: 641
  account 641 · checking · GBP
Amount in GBP: 150,75
Description (optional): Ενοίκιο Δεκεμβρίου

Move 150.75 GBP from SH-5239-6931-3680 to account 641?
Make the transfer? [y/n]: y
Transfer 801: completed.

Transfer 801
============
  id                 : 801
  from account       : 2
  to account         : 641
  amount             : 150.75 GBP
  description        : Ενοίκιο Δεκεμβρίου
  status             : completed
  debit transaction  : 7675
  credit transaction : 7676
  scheduled for      : -
  executed           : 2026-12-07 18:39
  created            : 2026-12-07 18:39
(Enter to continue)

Bank › Transfers
================
  1. Browse transfers
  2. Show a transfer
  3. Make a transfer
  4. Edit a transfer's description
  5. Delete a pending or failed transfer
  0. Back
> 0

Bank
====
https://api.sondahub.com/soap/bank · session: 3 writes kept
  1. Customers …
  2. Accounts …
  3. Cards …
  4. Transactions …
  5. Transfers …
  6. FX rates …
  7. Session …
  0. Exit
> 2

Bank › Accounts
===============
  1. Browse accounts
  2. Show an account
  3. Transactions of an account
  4. Cards of an account
  5. Open an account
  6. Edit an account
  7. Close an account
  8. Delete an account
  0. Back
> 2
Account id: 641

Account 641
===========
  id              : 641
  number          : -
  iban            : -
  customer id     : 401
  type            : checking
  nickname        : Καθημερινός
  currency        : GBP
  balance         : 150.75 GBP
  available       : 150.75 GBP
  credit limit    : -
  interest rate % : -
  status          : active
  opened          : 2026-12-07
  created         : 2026-12-07 18:39
  updated         : 2026-12-07 18:39
t transactions · c cards · o owner · r record a transaction · i issue a card · e edit · x close · d delete · Enter back
> t

Transactions of account 641
===========================
page 1/1 · 1 transactions
    id  booked             acct  type                 amount  description                   category       status
-------------------------------------------------------------------------------------------------------------------
  7676  2026-12-07 18:39    641  transfer         150.75 GBP  Ενοίκιο Δεκεμβρίου            transfer       posted
n/p page · g N goto · /text search · f field=value filter · s [-]field sort · c clear · <id> open · 0 back
> 0

Account 641
===========
  id              : 641
  number          : -
  iban            : -
  customer id     : 401
  type            : checking
  nickname        : Καθημερινός
  currency        : GBP
  balance         : 150.75 GBP
  available       : 150.75 GBP
  credit limit    : -
  interest rate % : -
  status          : active
  opened          : 2026-12-07
  created         : 2026-12-07 18:39
  updated         : 2026-12-07 18:39
t transactions · c cards · o owner · r record a transaction · i issue a card · e edit · x close · d delete · Enter back
> x
Close account 641 (balance 150.75 GBP)? [y/n]: y
Refused: account 641 still has a balance: bring it to zero before closing
(Enter to continue)

Account 641
===========
  id              : 641
  number          : -
  iban            : -
  customer id     : 401
  type            : checking
  nickname        : Καθημερινός
  currency        : GBP
  balance         : 150.75 GBP
  available       : 150.75 GBP
  credit limit    : -
  interest rate % : -
  status          : active
  opened          : 2026-12-07
  created         : 2026-12-07 18:39
  updated         : 2026-12-07 18:39
t transactions · c cards · o owner · r record a transaction · i issue a card · e edit · x close · d delete · Enter back
> i

New card
========
  account 641 · checking · GBP · customer 401
  1) visa  2) mastercard  3) amex
Brand: 1
  1) debit  2) credit  3) virtual
Type: 1
Name on the card (default: the customer's) (optional):
Daily limit (optional): 500
Expires MM/YY (default: in four years) (optional):
Issue this card? [y/n]: y
Issued card 506.

Card 506
========
  id          : 506
  account id  : 641
  customer id : 401
  number      : -
  last 4      : -
  brand       : visa
  type        : debit
  holder      : Ελένη Παπαδοπούλου
  expires     : 12/30
  status      : active
  contactless : yes
  daily limit : 500.00
  created     : 2026-12-07 18:40
(Enter to continue)

Account 641
===========
  id              : 641
  number          : -
  iban            : -
  customer id     : 401
  type            : checking
  nickname        : Καθημερινός
  currency        : GBP
  balance         : 150.75 GBP
  available       : 150.75 GBP
  credit limit    : -
  interest rate % : -
  status          : active
  opened          : 2026-12-07
  created         : 2026-12-07 18:39
  updated         : 2026-12-07 18:39
t transactions · c cards · o owner · r record a transaction · i issue a card · e edit · x close · d delete · Enter back
>

Bank › Accounts
===============
  1. Browse accounts
  2. Show an account
  3. Transactions of an account
  4. Cards of an account
  5. Open an account
  6. Edit an account
  7. Close an account
  8. Delete an account
  0. Back
> 0

Bank
====
https://api.sondahub.com/soap/bank · session: 4 writes kept
  1. Customers …
  2. Accounts …
  3. Cards …
  4. Transactions …
  5. Transfers …
  6. FX rates …
  7. Session …
  0. Exit
> 7

Bank › Session
==============
https://api.sondahub.com/soap/bank · session: 4 writes kept
  1. What is the session?
  2. Start over (forget my writes)
  0. Back
> 2
Forget your 4 write(s)? [y/n]: y
Started over.

Bank › Session
==============
https://api.sondahub.com/soap/bank · session: none (pristine data)
  1. What is the session?
  2. Start over (forget my writes)
  0. Back
> 0

Bank
====
https://api.sondahub.com/soap/bank · session: none (pristine data)
  1. Customers …
  2. Accounts …
  3. Cards …
  4. Transactions …
  5. Transfers …
  6. FX rates …
  7. Session …
  0. Exit
> 0
Bye.
```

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

## Tests

| suite            | what                                                  | needs        |
|------------------|-------------------------------------------------------|--------------|
| `unit`           | core, services and the CLI (scripted) over a fake gateway | nothing  |
| `soap`           | mapping both ways, enums vs WSDL, list requests        | nothing      |
| `live`           | the real service: paging, session, faults, unreachable | `BANK_LIVE_TESTS=1` |
| `soap_isolation` | no gSOAP outside the SOAP layer                        | nothing      |

## Technical documentation: why it is built this way

### 1. One rule: gSOAP stays in `bank_soap`

What gSOAP generates is correct but unfriendly to the rest of a program:
classes like `bank__Customer` whose optional fields are raw pointers into
memory owned by a `struct soap` context, names like `created_USCOREat`,
`LONG64` ids, enums as C enums, errors as integer codes on the context. If
those types reach the services, every caller has to know when gSOAP frees
memory, and every regeneration of the WSDL ripples through the whole program.

So the program is split in layers, and only one of them sees gSOAP:

```
app ──> cli ──> services ──> core <── soap
                                 (BankGateway interface)
```

- **core** (`include/bank`) defines our own types and the `BankGateway`
  interface. It depends on nothing.
- **soap** implements `BankGateway`. Its only public header,
  `bank/soap/SoapGateway.hpp`, returns a `std::unique_ptr<BankGateway>` and
  mentions no gSOAP type.
- **services** and **cli** know `BankGateway` and the DTOs, nothing else.
- **app** is the only place that knows every layer: it reads the settings,
  makes the SOAP gateway and hands it to the services.

This is the same boundary mysql-cpp-wrapper draws around `MYSQL*`, and it is
enforced the same two ways, because a rule nobody checks erodes:

1. *Structurally.* gSOAP's include directory and the generated directory are
   `PRIVATE` to `bank_soap`. Services, CLI, app and the unit tests are never
   given them, so `#include "soapH.h"` anywhere else does not compile.
2. *By a test.* `soap_isolation` (`cmake/CheckSoapIsolation.cmake`) scans every
   file outside `soap/src` for gSOAP names (`struct soap`, `soap_*`, `SOAP_*`,
   `bank__*`, `*_USCORE*`, `LONG64`, generated headers) and fails the build's
   tests if one appears.

The payoff shows in the tests: the services and the whole CLI are tested
against an in-memory `FakeGateway`, with no network and no gSOAP.

### 2. Our own DTOs, with `Nullable<T>`

Almost every field in the WSDL is `minOccurs="0"` and many are `nillable`. A
plain `std::string`/`double` cannot tell "absent" from "empty" or "zero", and
that difference matters (an absent balance is not a zero balance). C++11 has
no `std::optional`, so we take mysql-cpp-wrapper's `Nullable<T>`, which differs
from `std::optional` on purpose: reading an absent value **throws**
`NullValueError` instead of being undefined behaviour.

Representation choices, each a trade-off:

| on the wire        | in our DTOs            | why |
|--------------------|------------------------|-----|
| `xs:long`          | `Id` (`int64_t`)       | `LONG64` is gSOAP's macro; `int64_t` is ours |
| `xs:dateTime`      | `Timestamp`: ISO 8601 text, UTC | gSOAP gives `time_t`; text is what we show and what users type, and `Clock.hpp` converts when we need arithmetic |
| `xs:date`          | `Date`: `YYYY-MM-DD`   | gSOAP already gives it as text |
| enumerations       | `std::string` ("retail") | the CLI shows and reads text anyway; allowed values live in `bank/Enums.hpp`, and the `soap` tests check those lists against the generated enums, so they cannot drift from the WSDL |
| `xs:double` money  | `double`               | the service exchanges doubles; a decimal type in our DTOs would pretend to a precision the wire does not have. Amounts are checked for at most two decimals and printed with two |
| JSON-in-string (`address`, `counterparty`) | `std::string` | the WSDL defines them as text; parsing them is not this client's job yet |

### 3. Code generation at build time, from a vendored WSDL

`wsdl/bank.wsdl` is a copy in the repository. CMake runs `wsdl2h` and
`soapcpp2` into `build/soap/generated/` on every clean build. Why:

- **Reproducible and offline.** A build never downloads the WSDL. If the
  service changes its contract, that is a visible diff when we update the file,
  not a surprise during a build.
- **No generated noise in git.** Some 60 000 lines of generated code would
  drown every review; they are rebuilt from two small inputs instead.
- **Small inputs we own.** `soap/typemap.dat` gives the namespace the prefix
  `bank` (so `bank__Customer` and not `ns1__Customer`). `soap/bank_service.h` is
  the `soapcpp2` input: it imports what `wsdl2h` produced and adds the one thing
  the WSDL leaves out (section 5).
- `soapcpp2 -j -C -x -w -L`: proxy classes that share one context (`-j`),
  client side only (`-C`), and no sample XML, WSDL copies or client library we
  would not use.

### 4. Thirty operations, one template

The WSDL has 6 record kinds × 5 operations (List, Get, Create, Update,
Delete), and the generated names follow the pattern exactly
(`ListCustomers`, `_bank__GetCustomerResponse`, ...). Writing 30 near-identical
methods would mean 30 places to get the same thing slightly wrong.

Instead `soap/src/SoapGateway.cpp` describes each kind once, with a traits
struct made by a macro from the naming pattern (the singular, the plural and the
member names), and one template, `SoapEntityGateway<Traits>`, implements the five
operations for all of them. Everything is checked at compile time: a typo in a
name is a build error, not a runtime surprise. Adding a record kind is one line
in that file, plus its two mapping functions.

On our side, the same symmetry gives one interface, `EntityGateway<T>`, so
`ListBrowser<T>`, `Catalog<T>` and the fake gateway are also written once.

### 5. Every call through one door: `SoapClient::invoke`

All 30 operations go through the same steps, in the same order:

1. **Send the session token.** The test service never stores writes. It returns
   a token in the SOAP header `bank:Session` with every answer, carrying every
   change so far, and the next request must send it back. The WSDL declares the
   `Session` element but binds no `soap:header`, so `wsdl2h` would not generate
   one (a typemap entry does not help either: `wsdl2h` only emits headers that
   a binding declares). `bank_service.h` therefore declares
   `SOAP_ENV__Header { std::string *bank__Session; }` itself. The token stays
   inside `SoapClient`: no service or screen knows it exists. They see only
   `SessionInfo` (active? how many writes?) and `resetSession()`.
2. **Call.**
3. **Turn a failure into a `bank::Error`** (section 6).
4. **Keep the newest token** from the answer's header.
5. **Copy the answer out** into DTOs.
6. **Free everything gSOAP allocated** (`soap_destroy` + `soap_end`), whether
   the call succeeded or threw (an RAII guard).

Memory is the reason for steps 5 and 6. Answers live in the gSOAP context, so
a DTO that pointed into them would dangle after the next call. Copying out
makes the rule simple: **no DTO ever points into gSOAP memory**. Going the other
way, request objects point to values held by an `Arena` we own for the
duration of the call, so gSOAP never owns our memory either.

Other choices made here:

- **Absent means "not sent".** gSOAP omits a NULL optional element rather than
  sending `xsi:nil`. So an update carries only what changes, and the service
  keeps the rest. The cost: a field cannot be cleared through this client.
- **TLS verification is on by default**, using the system's trusted
  certificates (`SSL_CTX_set_default_verify_paths`) unless `ca_file` names
  others. Turning it off (`verify_tls: false`) prints a warning at start.
- **Keep-alive and timeouts.** Connect and I/O timeouts come from the settings,
  so a hung server becomes a `TimeoutError` and not a frozen menu.
- **`--trace FILE`** hooks gSOAP's send and receive functions and appends the
  plaintext HTTP and XML, after TLS decryption. This is the first thing to look
  at when the service and the client disagree.
- **SOAP 1.2.** The WSDL has both a SOAP 1.1 and a SOAP 1.2 binding; `wsdl2h`
  picked 1.2, the service accepts it, and nothing above `bank_soap` would notice
  a change.

### 6. Errors are exceptions, typed by what the caller does next

A return code can be ignored by forgetting to check it; an exception cannot.
The hierarchy (`bank/Error.hpp`) is cut along how callers react, not along
where the error came from:

| error | raised when | caller's reaction |
|-------|-------------|-------------------|
| `ValidationError` | `invalid_params`, or our own checks; carries the per-field errors | show the fields, ask again |
| `NotFoundError` | `not_found` | show it |
| `ConflictError` | the record's state forbids it (`conflict`) | explain what must happen first |
| `PreconditionError` | a rule is not met (funds, closed account ...) | explain |
| `RateLimitedError` | `rate_limited`, HTTP 429 | wait and retry |
| `TransportError` / `TimeoutError` | DNS, TCP, TLS, HTTP errors | retry later |
| `ProtocolError` | an answer we cannot read | report: a contract mismatch |
| `ServerError` | `server`, unknown codes, HTTP 503 | retry later |

`isRetryable()` is true exactly for the "retry" rows, so a retry loop never
pattern-matches messages. Our own checks throw **the same** `ValidationError`
type the service's `invalid_params` fault becomes, so the CLI handles both with
the same code. An unknown fault code becomes `ServerError`: nothing is
silently dropped.

### 7. The bank's rules live in the services

Probing the service showed that it checks almost nothing. It sets a balance
directly, deletes a customer who still holds accounts, issues a card to someone
who does not hold the account, and accepts an invalid email on update. A client
that relied on the server would let a user break the data. So each service
holds the rules for its record kind (the table under *The rules*), and:

- **Checks are gathered, not thrown one by one.** `Validator` collects every
  problem and throws once, so the user fixes all of them in one go.
- **Rules that need data fetch it first.** A transfer checks both accounts
  (active, same currency, enough available) before anything is sent. The user
  gets "insufficient funds: 50.01 EUR requested, 50.00 EUR available on …"
  instead of whatever the server would or would not say.
- **Server-set fields are never sent** (ids, timestamps, numbers, balances),
  even when a caller fills them in.
- **Money changes only through money operations.** An account update refuses
  `balance`, and a transaction update refuses `amount`. A posted transaction is
  history: it is reversed, not edited or deleted.
- **"Now" comes from a `Clock`.** Default `booked_at` and `as_of` values and
  card expiry need the current time. Services take a `Clock` (a
  `std::function<time_t()>`), so the tests fix it and their results never
  change.

`Conflict` and `Precondition` are kept apart on purpose. A precondition can be
met by acting on the same record (bring the balance to zero, block the card). A
conflict involves other records (the customer still holds accounts).

### 8. The CLI: plain streams, one place for errors

- **`Console` works on any `istream`/`ostream`.** The real program passes
  `std::cin`/`std::cout`; the tests pass string streams and drive whole
  sessions from a script (`tests/unit/CliTests.cpp`). Colours only when stdout
  is a terminal.
- **Errors are caught at the action boundary.** `Menu` and the record screens
  run every action through `guarded()`. A `bank::Error` is shown, and the menu
  comes back. Nothing below has to catch anything for the program to survive.
  End of input (Ctrl-D) is the one exception that passes through, and it ends
  the run cleanly.
- **Written once, used for every kind.** `ListBrowser<T>` does paging, search,
  filters, sort and opening records for any kind. `View<T>` specialisations say
  only which columns and detail lines a kind has.
- **Editing is safe by default.** Every prompt shows the current value and
  Enter keeps it. Only changed fields are sent, after a "before → after" list is
  confirmed. Deleting needs the id typed, not just `y`.
- **Rules are not duplicated in the CLI.** A screen may ask for confirmation
  and then show the service's refusal (e.g. reversing an already reversed
  transaction). Checking first in the screen would mean keeping two copies of
  every rule in step.
- **Text is UTF-8.** Column widths count characters, not bytes, so Greek names
  line up. Amounts accept a decimal comma (`150,75`).

### 9. Tests, by what each one can prove

| suite | proves | runs against |
|-------|--------|--------------|
| `unit` | the rules of every service, the screens and their scripts, formatting, the core types | `FakeGateway` |
| `soap` | mapping both ways keeps every field, values the wire cannot carry are refused, our enums equal the WSDL's | generated types, no network |
| `live` | the real service agrees: paging, the session token, partial update, delete, faults mapped to the right type, unreachable → `TransportError` | the public service, with `BANK_LIVE_TESTS=1` |
| `soap_isolation` | the boundary of section 1 holds | the source tree |

CI (`.github/workflows/ci.yml`, Ubuntu 24.04, the distribution's gSOAP 2.8.132)
runs on every push to `main` and every pull request:

- the offline suites with **gcc** and **clang**, warnings as errors in our
  code. The two compilers do not catch the same things: clang refused a name
  that gcc let pass (`soap` both as gSOAP's struct and as our namespace);
- the same suites under **ASan + UBSan** (leaks included);
- a smoke run of the client (`--help`, `--sample-config`, open and leave).

The **live** suite runs, under the sanitizers, only on request (*Run
workflow*) and every Monday, never on a push: the service is public and answers
HTTP 429 when pressed. There `BANK_FAIL_ON_SKIP=1`, so a run that skipped
everything counts as a failure, not a green run that tested nothing.

The unit tests deliberately do not reimplement the service's filtering. The
fake records the query a service built (`lastQuery`), and the tests check that
query. The live tests confirm the service reads it the same way.

### 10. Language level and dependencies

- **C++11**, like our other libraries, so the code builds on the same old
  toolchains (gcc 4.8.5 on CentOS 7). This is why there is `Nullable<T>` and
  not `std::optional`, and `std::unique_ptr(new …)` rather than `make_unique`.
- **Dependencies are ours and pinned.** jsonw and app-config-cxx come in through
  `FetchContent`, at a fixed commit and tag. Point
  `FETCHCONTENT_SOURCE_DIR_JSONW` / `_APPCONFIG` at a local checkout to work on
  them alongside this project.
- The test harness is the one from mysql-cpp-wrapper: one header, no
  framework to fetch.

### 11. Known limits

- A field cannot be cleared through an update (section 5: absent means "not
  sent").
- One gateway is not thread-safe (one gSOAP context, one session token): use
  one per thread.
- Money is `double` because the wire is. Fine for display and two-decimal
  checks; not for accounting arithmetic.
- The test service leaves some server-set fields empty on new records (a new
  account's number and IBAN, a new card's masked number, a new transaction's
  reference). The client shows `-`, or "account 641" where it needs a label,
  rather than inventing them. It does send an account's *opening* values
  (active, zero balance, opened today), because without them the service
  refuses transfers to the account; the session above was how we found out.
- Holder names on cards are put in capitals for Latin letters only; other
  scripts are kept as typed.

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
- Server-set fields the test service leaves empty on new records show as
  `-`; see *Known limits*.
