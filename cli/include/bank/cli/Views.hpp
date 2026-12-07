// bank/cli/Views.hpp - how each record kind looks: its table columns, its
// detail lines, and its name. One specialisation of View<T> per kind.
#ifndef BANK_CLI_VIEWS_HPP
#define BANK_CLI_VIEWS_HPP

#include <vector>

#include "bank/Dto.hpp"
#include "bank/cli/Table.hpp"

namespace bank {
namespace cli {

template <class T>
struct View;

#define BANK_CLI_DECLARE_VIEW(Type)                                  \
    template <>                                                      \
    struct View<Type> {                                              \
        static const char* singular();                               \
        static const char* plural();                                 \
        static std::vector<Column<Type> > columns();                 \
        static std::vector<DetailLine> details(const Type& record);  \
    };

BANK_CLI_DECLARE_VIEW(Customer)
BANK_CLI_DECLARE_VIEW(Account)
BANK_CLI_DECLARE_VIEW(Card)
BANK_CLI_DECLARE_VIEW(Transaction)
BANK_CLI_DECLARE_VIEW(Transfer)
BANK_CLI_DECLARE_VIEW(FxRate)

#undef BANK_CLI_DECLARE_VIEW

} // namespace cli
} // namespace bank

#endif
