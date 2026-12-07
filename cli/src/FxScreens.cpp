#include "bank/cli/BankApp.hpp"

#include "Screens.hpp"
#include "bank/cli/Editing.hpp"
#include "bank/cli/ListBrowser.hpp"

namespace bank {
namespace cli {

void BankApp::browseFxRates(Console& console) {
    ListBrowser<FxRate>(
        "FX rates", [this](const ListQuery& q) { return services_.fxRates.list(q); },
        [this](Console& c, Id id) { openFxRate(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::openFxRate(Console& console, Id id) {
    for (;;) {
        showRecord(console, services_.fxRates.get(id), "FX rate " + idText(id));
        const std::string action = askAction(console, "e update \xC2\xB7 d delete");
        if (action.empty()) { return; }
        if (action == "e") {
            guarded(console, [&]() { editRate(console, id); });
        } else if (action == "d") {
            bool deleted = false;
            guarded(console, [&]() { deleted = deleteRate(console, id); });
            if (deleted) { return; }
        }
    }
}

void BankApp::convertCurrency(Console& console) {
    console.heading("Convert");
    const double amount = console.askAmount("Amount");
    const std::string from = console.askText("From currency, e.g. USD");
    const std::string to = console.askText("To currency, e.g. EUR");

    const services::Conversion result = services_.fxRates.convert(amount, from, to);
    std::ostringstream rate;
    rate << "1 " << result.from << " = " << decimal(result.rate, 6) << " " << result.to;
    if (result.inverted) { rate << " (inverse of the " << result.to << "/" << result.from << " quote)"; }

    console.blank();
    console.success(money(result.amount, result.from) + " = " + money(result.result, result.to));
    console.dim(rate.str() + (result.asOf ? ", as of " + shortTime(result.asOf) : std::string()));
    console.pause();
}

void BankApp::quoteRate(Console& console) {
    console.heading("New FX pair");
    FxRate draft;
    draft.base = console.askText("Base currency, e.g. EUR");
    draft.quote = console.askText("Quote currency, e.g. JPY");
    draft.rate = console.askAmount("Rate (1 base = rate quote)");
    draft.bid = console.askOptionalAmount("Bid");
    draft.ask = console.askOptionalAmount("Ask");

    if (!console.confirm("Quote this pair?")) {
        console.warning("Nothing was quoted.");
        return;
    }
    const FxRate quoted = services_.fxRates.quote(draft);
    console.success("Quoted " + text(quoted.pair) + " as rate " + number(quoted.id) + ".");
    showRecord(console, quoted, "FX rate " + number(quoted.id));
    console.pause();
}

void BankApp::editRate(Console& console, Id id) {
    const FxRate current = services_.fxRates.get(id);
    console.heading("Update " + text(current.pair) + " \xC2\xB7 Enter keeps a value");
    FxRate changes;
    ChangeSet changeSet;
    editAmount(console, changeSet, "Rate", current.rate, changes.rate);
    editAmount(console, changeSet, "Bid", current.bid, changes.bid);
    editAmount(console, changeSet, "Ask", current.ask, changes.ask);
    editAmount(console, changeSet, "Change 24h %", current.change24hPct, changes.change24hPct);
    if (!confirmChanges(console, changeSet)) { return; }

    services_.fxRates.update(id, changes);
    console.success(text(current.pair) + " updated.");
}

bool BankApp::deleteRate(Console& console, Id id) {
    const FxRate current = services_.fxRates.get(id);
    showRecord(console, current, "Delete FX rate " + idText(id));
    if (!confirmDelete(console, text(current.pair), id)) { return false; }
    services_.fxRates.remove(id);
    console.success(text(current.pair) + " deleted.");
    return true;
}

} // namespace cli
} // namespace bank
