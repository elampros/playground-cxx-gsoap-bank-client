// bank/cli/Table.hpp - fixed-width tables of records.
#ifndef BANK_CLI_TABLE_HPP
#define BANK_CLI_TABLE_HPP

#include <functional>
#include <ostream>
#include <string>
#include <vector>

#include "bank/cli/Format.hpp"

namespace bank {
namespace cli {

template <class T>
struct Column {
    std::string header;
    std::size_t width;
    bool alignRight;
    std::function<std::string(const T&)> value;
};

template <class T>
Column<T> left(const std::string& header, std::size_t width,
               std::function<std::string(const T&)> value) {
    Column<T> column = {header, width, false, value};
    return column;
}

template <class T>
Column<T> right(const std::string& header, std::size_t width,
                std::function<std::string(const T&)> value) {
    Column<T> column = {header, width, true, value};
    return column;
}

template <class T>
void printTable(std::ostream& out, const std::vector<Column<T> >& columns,
                const std::vector<T>& rows) {
    std::string line;
    std::size_t total = 0;
    for (std::size_t c = 0; c < columns.size(); ++c) {
        const Column<T>& column = columns[c];
        line += (c == 0 ? "" : "  ") +
                (column.alignRight ? padLeft(column.header, column.width)
                                   : padRight(column.header, column.width));
        total += column.width + (c == 0 ? 0 : 2);
    }
    out << line << "\n" << std::string(total, '-') << "\n";

    for (std::size_t r = 0; r < rows.size(); ++r) {
        line.clear();
        for (std::size_t c = 0; c < columns.size(); ++c) {
            const Column<T>& column = columns[c];
            const std::string cell = column.value(rows[r]);
            line += (c == 0 ? "" : "  ") +
                    (column.alignRight ? padLeft(cell, column.width)
                                       : padRight(cell, column.width));
        }
        out << line << "\n";
    }
    if (rows.empty()) { out << "(nothing)\n"; }
}

inline void printDetails(std::ostream& out, const std::vector<DetailLine>& lines) {
    std::size_t width = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (displayWidth(lines[i].label) > width) { width = displayWidth(lines[i].label); }
    }
    for (std::size_t i = 0; i < lines.size(); ++i) {
        out << "  " << padRight(lines[i].label, width) << " : " << lines[i].value << "\n";
    }
}

} // namespace cli
} // namespace bank

#endif
