#include "domain/ReportExporter.hpp"

#include <cassert>
#include <limits>
#include <stdexcept>

namespace domain {

namespace {

std::int64_t checkedAddInt64(std::int64_t lhs, std::int64_t rhs, const char* context) {
    if (rhs > 0 && lhs > (std::numeric_limits<std::int64_t>::max)() - rhs) {
        throw std::overflow_error(context);
    }
    return lhs + rhs;
}

std::int64_t checkedMultiplyInt64(std::int64_t lhs, std::int64_t rhs, const char* context) {
    if (lhs == 0 || rhs == 0) {
        return 0;
    }
    if (lhs > (std::numeric_limits<std::int64_t>::max)() / rhs) {
        throw std::overflow_error(context);
    }
    return lhs * rhs;
}

}  // namespace

bool ReportSnapshot::keepsPromise() const {
    return !reportTitle.empty() && periodStartEpoch <= periodEndEpoch &&
           totalAvailableUnits >= 0 && totalInventoryValueCents >= 0 && periodRevenueCents >= 0;
}

// --- ReportExporter (Template Method Base) ---

bool ReportExporter::isRevenueEligibleStatus(ports::OrderStatus status) {
    return status != ports::OrderStatus::Cancelled && status != ports::OrderStatus::Expired;
}

std::string ReportExporter::exportReport(const ReportRequest& request,
                                         const ports::IRevenueRangeQuery* revenueIndex) const {
    // Fixed 3-step operational report pipeline (non-virtual Template Method).
    const ReportSnapshot snapshot = collectSnapshot(request, revenueIndex);
    onStepExecuted(1);

    const std::string body = formatBody(snapshot);
    onStepExecuted(2);

    std::string rendered = renderEnvelope(snapshot, body);
    onStepExecuted(3);
    return rendered;
}

ReportSnapshot ReportExporter::collectSnapshot(
    const ReportRequest& request,
    const ports::IRevenueRangeQuery* revenueIndex) const {
    if (request.reportTitle.empty()) {
        throw std::invalid_argument("Report title cannot be empty");
    }
    if (request.periodStartEpoch > request.periodEndEpoch) {
        throw std::invalid_argument("Report period start cannot exceed period end");
    }

    ReportSnapshot snapshot;
    snapshot.reportTitle = request.reportTitle;
    snapshot.periodStartEpoch = request.periodStartEpoch;
    snapshot.periodEndEpoch = request.periodEndEpoch;
    snapshot.inventoryItems = request.inventoryItems;
    snapshot.orders = request.orders;

    for (const auto& item : snapshot.inventoryItems) {
        if (item.priceCents < 0 || item.availableStock < 0) {
            throw std::invalid_argument("Inventory item price/stock cannot be negative in report");
        }
        snapshot.totalAvailableUnits =
            checkedAddInt64(snapshot.totalAvailableUnits,
                            static_cast<std::int64_t>(item.availableStock),
                            "Total available units overflows int64");
        const std::int64_t lineValue =
            checkedMultiplyInt64(item.priceCents, static_cast<std::int64_t>(item.availableStock),
                                 "Inventory item valuation overflows int64");
        snapshot.totalInventoryValueCents = checkedAddInt64(
            snapshot.totalInventoryValueCents, lineValue, "Total inventory value overflows int64");
    }

    if (revenueIndex != nullptr) {
        const std::int64_t indexedRevenue =
            revenueIndex->queryTotalRevenue(snapshot.periodStartEpoch, snapshot.periodEndEpoch);
        if (indexedRevenue < 0) {
            throw std::logic_error("Revenue range query returned negative total");
        }
        snapshot.periodRevenueCents = indexedRevenue;
    } else {
        for (const auto& order : snapshot.orders) {
            if (order.revenueCents < 0) {
                throw std::invalid_argument("Order revenue cannot be negative in report");
            }
            if (order.createdAtEpoch >= snapshot.periodStartEpoch &&
                order.createdAtEpoch <= snapshot.periodEndEpoch &&
                isRevenueEligibleStatus(order.status)) {
                snapshot.periodRevenueCents = checkedAddInt64(
                    snapshot.periodRevenueCents, order.revenueCents,
                    "Period revenue sum overflows int64");
            }
        }
    }

    assert(snapshot.keepsPromise());
    return snapshot;
}

std::string ReportExporter::formatBody(const ReportSnapshot& snapshot) const {
    std::string body = formatHeader(snapshot);
    body += formatInventorySectionHeader();
    for (const auto& item : snapshot.inventoryItems) {
        body += formatInventoryRow(item);
    }
    body += formatOrderSectionHeader();
    for (const auto& order : snapshot.orders) {
        body += formatOrderRow(order);
    }
    body += formatSummary(snapshot);
    return body;
}

// --- PlainTextReportExporter ---

std::string PlainTextReportExporter::formatHeader(const ReportSnapshot& snapshot) const {
    return "Title  : " + snapshot.reportTitle + "\n" +
           "Period : [" + std::to_string(snapshot.periodStartEpoch) + ", " +
           std::to_string(snapshot.periodEndEpoch) + "]\n";
}

std::string PlainTextReportExporter::formatInventorySectionHeader() const {
    return "\n[Inventory]\n";
}

std::string PlainTextReportExporter::formatInventoryRow(const ports::PriceRangeItem& item) const {
    return "  - " + item.sku + " | " + item.name +
           " | price=" + std::to_string(item.priceCents) +
           " | stock=" + std::to_string(item.availableStock) + "\n";
}

std::string PlainTextReportExporter::formatOrderSectionHeader() const {
    return "\n[Orders]\n";
}

std::string PlainTextReportExporter::formatOrderRow(const ports::OrderTimeRecord& order) const {
    return "  - " + order.orderId +
           " | t=" + std::to_string(order.createdAtEpoch) +
           " | status=" + ports::orderStatusToString(order.status) +
           " | revenue=" + std::to_string(order.revenueCents) + "\n";
}

std::string PlainTextReportExporter::formatSummary(const ReportSnapshot& snapshot) const {
    return "\n[Summary]\n"
           "  Total Available Units   : " + std::to_string(snapshot.totalAvailableUnits) + "\n" +
           "  Total Inventory Value   : " + std::to_string(snapshot.totalInventoryValueCents) + "\n" +
           "  Period Eligible Revenue : " + std::to_string(snapshot.periodRevenueCents) + "\n";
}

std::string PlainTextReportExporter::renderEnvelope(const ReportSnapshot& snapshot,
                                                    const std::string& body) const {
    (void)snapshot;
    return "=== OPERATIONAL REPORT (PlainText) ===\n" + body +
           "=== END OF REPORT ===\n";
}

// --- CsvReportExporter ---

std::string CsvReportExporter::escapeCsvField(const std::string& field) {
    bool needsQuotes = false;
    for (char ch : field) {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return field;
    }
    std::string escaped;
    escaped.reserve(field.size() + 2);
    escaped.push_back('"');
    for (char ch : field) {
        if (ch == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('"');
    return escaped;
}

std::string CsvReportExporter::formatHeader(const ReportSnapshot& snapshot) const {
    return "REPORT," + escapeCsvField(snapshot.reportTitle) + "," +
           std::to_string(snapshot.periodStartEpoch) + "," +
           std::to_string(snapshot.periodEndEpoch) + "\n";
}

std::string CsvReportExporter::formatInventorySectionHeader() const {
    return "SECTION,INVENTORY,sku,name,price_cents,available_stock\n";
}

std::string CsvReportExporter::formatInventoryRow(const ports::PriceRangeItem& item) const {
    return "INVENTORY," + escapeCsvField(item.sku) + "," + escapeCsvField(item.name) + "," +
           std::to_string(item.priceCents) + "," + std::to_string(item.availableStock) + "\n";
}

std::string CsvReportExporter::formatOrderSectionHeader() const {
    return "SECTION,ORDERS,order_id,created_at_epoch,status,revenue_cents\n";
}

std::string CsvReportExporter::formatOrderRow(const ports::OrderTimeRecord& order) const {
    return "ORDER," + escapeCsvField(order.orderId) + "," +
           std::to_string(order.createdAtEpoch) + "," +
           escapeCsvField(ports::orderStatusToString(order.status)) + "," +
           std::to_string(order.revenueCents) + "\n";
}

std::string CsvReportExporter::formatSummary(const ReportSnapshot& snapshot) const {
    return "SUMMARY," + std::to_string(snapshot.totalAvailableUnits) + "," +
           std::to_string(snapshot.totalInventoryValueCents) + "," +
           std::to_string(snapshot.periodRevenueCents) + "\n";
}

std::string CsvReportExporter::renderEnvelope(const ReportSnapshot& snapshot,
                                              const std::string& body) const {
    (void)snapshot;
    return "FORMAT,CSV\n" + body;
}

// --- MarkdownReportExporter ---

std::string MarkdownReportExporter::escapeMarkdownCell(const std::string& cell) {
    std::string out;
    out.reserve(cell.size());
    for (char ch : cell) {
        if (ch == '|') {
            out += "\\|";
        } else if (ch == '\n' || ch == '\r') {
            out.push_back(' ');
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

std::string MarkdownReportExporter::formatHeader(const ReportSnapshot& snapshot) const {
    return "# " + snapshot.reportTitle + "\n\n" +
           "- **Period:** `" + std::to_string(snapshot.periodStartEpoch) + "` .. `" +
           std::to_string(snapshot.periodEndEpoch) + "`\n";
}

std::string MarkdownReportExporter::formatInventorySectionHeader() const {
    return "\n## Inventory\n\n"
           "| SKU | Name | Price (cents) | Available |\n"
           "| :--- | :--- | ---: | ---: |\n";
}

std::string MarkdownReportExporter::formatInventoryRow(const ports::PriceRangeItem& item) const {
    return "| `" + escapeMarkdownCell(item.sku) + "` | " + escapeMarkdownCell(item.name) + " | " +
           std::to_string(item.priceCents) + " | " + std::to_string(item.availableStock) + " |\n";
}

std::string MarkdownReportExporter::formatOrderSectionHeader() const {
    return "\n## Orders\n\n"
           "| Order ID | Created At | Status | Revenue (cents) |\n"
           "| :--- | ---: | :--- | ---: |\n";
}

std::string MarkdownReportExporter::formatOrderRow(const ports::OrderTimeRecord& order) const {
    return "| `" + escapeMarkdownCell(order.orderId) + "` | " +
           std::to_string(order.createdAtEpoch) + " | " +
           escapeMarkdownCell(ports::orderStatusToString(order.status)) + " | " +
           std::to_string(order.revenueCents) + " |\n";
}

std::string MarkdownReportExporter::formatSummary(const ReportSnapshot& snapshot) const {
    return "\n## Summary\n\n"
           "- **Total Available Units:** " + std::to_string(snapshot.totalAvailableUnits) + "\n" +
           "- **Total Inventory Value:** " + std::to_string(snapshot.totalInventoryValueCents) + "\n" +
           "- **Period Eligible Revenue:** " + std::to_string(snapshot.periodRevenueCents) + "\n";
}

std::string MarkdownReportExporter::renderEnvelope(const ReportSnapshot& snapshot,
                                                   const std::string& body) const {
    (void)snapshot;
    return body + "\n---\n*Generated by ReportExporter (Markdown)*\n";
}

}  // namespace domain
