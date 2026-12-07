// bank/cli/ListBrowser.hpp - paging through a list, with search, filters,
// sorting, and opening a record by its id.
//
//   n / p          next / previous page
//   g 7            go to page 7
//   /text          free-text search ("/" alone clears it)
//   f field=value  add a filter, e.g. f status=active, f amount_lt=0, f status_in=active,frozen
//   s field        sort ascending, s -field descending ("s" alone clears it)
//   c              clear search, filters and sort
//   <id>           open the record with that id
//   0              back
#ifndef BANK_CLI_LIST_BROWSER_HPP
#define BANK_CLI_LIST_BROWSER_HPP

#include <functional>
#include <sstream>
#include <string>

#include "bank/Dto.hpp"
#include "bank/cli/Console.hpp"
#include "bank/cli/Menu.hpp"
#include "bank/cli/Table.hpp"
#include "bank/cli/Views.hpp"

namespace bank {
namespace cli {

template <class T>
class ListBrowser {
public:
    typedef std::function<Page<T>(const ListQuery&)> Fetch;
    typedef std::function<void(Console&, Id)> Open;

    ListBrowser(const std::string& title, Fetch fetch, Open open, int pageSize)
        : title_(title), fetch_(fetch), open_(open), pageSize_(pageSize) {}

    void run(Console& console) {
        ListQuery query;
        query.page = 1;
        query.limit = pageSize_;
        ListQuery lastGood = query;
        bool everShown = false;

        for (;;) {
            Page<T> page;
            const bool fetched = guarded(console, [&]() { page = fetch_(query); });
            if (!fetched) {
                if (!everShown) { return; }   // the very first page failed: nothing to browse
                query = lastGood;             // undo what made it fail
                continue;
            }
            everShown = true;
            lastGood = query;

            show(console, query, page);
            if (!command(console, query, page)) { return; }
        }
    }

private:
    void show(Console& console, const ListQuery& query, const Page<T>& page) {
        console.heading(title_);
        std::ostringstream status;
        status << "page " << page.page << "/" << (page.pages > 0 ? page.pages : 1) << " \xC2\xB7 "
               << page.total << " " << View<T>::plural();
        if (query.search) { status << " \xC2\xB7 search \"" << *query.search << "\""; }
        if (query.sort) { status << " \xC2\xB7 sort " << *query.sort; }
        for (std::size_t index = 0; index < query.filters.size(); ++index) {
            status << " \xC2\xB7 " << query.filters[index].field << "="
                   << query.filters[index].value.valueOr("null");
        }
        console.dim(status.str());
        printTable(console.out(), View<T>::columns(), page.items);
    }

    /// Reads one command and applies it to `query`. False: leave.
    bool command(Console& console, ListQuery& query, const Page<T>& page) {
        console.dim("n/p page \xC2\xB7 g N goto \xC2\xB7 /text search \xC2\xB7 f field=value filter "
                    "\xC2\xB7 s [-]field sort \xC2\xB7 c clear \xC2\xB7 <id> open \xC2\xB7 0 back");
        for (;;) {
            const std::string answer = console.readLine("> ");
            if (answer.empty()) { continue; }
            if (answer == "0" || answer == "q") { return false; }

            if (answer == "n") {
                if (page.page >= page.pages) { console.warning("This is the last page."); continue; }
                query.page = page.page + 1;
                return true;
            }
            if (answer == "p") {
                if (page.page <= 1) { console.warning("This is the first page."); continue; }
                query.page = page.page - 1;
                return true;
            }
            if (answer[0] == 'g' && answer.size() > 1 && answer[1] == ' ') {
                int target = 0;
                if (!parseInt(trim(answer.substr(2)), target) || target < 1 ||
                    target > (page.pages > 0 ? page.pages : 1)) {
                    console.warning("No such page.");
                    continue;
                }
                query.page = target;
                return true;
            }
            if (answer[0] == '/') {
                const std::string text = trim(answer.substr(1));
                if (text.empty()) { query.search = null; } else { query.search = text; }
                query.page = 1;
                return true;
            }
            if (answer[0] == 'f' && answer.size() > 1 && answer[1] == ' ') {
                const std::string spec = trim(answer.substr(2));
                const std::string::size_type equals = spec.find('=');
                if (equals == std::string::npos || equals == 0) {
                    console.warning("Write it as field=value, e.g. f status=active");
                    continue;
                }
                query.filters.push_back(
                    Filter(trim(spec.substr(0, equals)), trim(spec.substr(equals + 1))));
                query.page = 1;
                return true;
            }
            if (answer == "s" || (answer[0] == 's' && answer.size() > 1 && answer[1] == ' ')) {
                const std::string field = answer.size() > 1 ? trim(answer.substr(2)) : std::string();
                if (field.empty()) { query.sort = null; } else { query.sort = field; }
                query.page = 1;
                return true;
            }
            if (answer == "c") {
                query.search = null;
                query.sort = null;
                query.filters.clear();
                query.page = 1;
                return true;
            }

            Id id = 0;
            if (parseId(answer, id) && id > 0) {
                if (open_) {
                    guarded(console, [&]() { open_(console, id); });
                } else {
                    console.warning("Records here cannot be opened.");
                    continue;
                }
                return true;  // redraw the page
            }
            console.warning("Unknown command.");
        }
    }

    std::string title_;
    Fetch fetch_;
    Open open_;
    int pageSize_;
};

} // namespace cli
} // namespace bank

#endif
