#ifndef DOMAIN_REPORT_EXPORTER_HPP
#define DOMAIN_REPORT_EXPORTER_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "domain/ports/IRangeAnalyticsPort.hpp"

namespace domain {

// Input payload supplied to ReportExporter (SR3).
struct ReportRequest {
    std::string reportTitle;
    std::int64_t periodStartEpoch = 0;
    std::int64_t periodEndEpoch = 0;
    std::vector<ports::PriceRangeItem> inventoryItems;
    std::vector<ports::OrderTimeRecord> orders;
};

// Validated, pre-aggregated snapshot produced during Step 1 (Collect) of the Template Method.
// Invariant: !reportTitle.empty() && periodStartEpoch <= periodEndEpoch &&
//            totalAvailableUnits >= 0 && totalInventoryValueCents >= 0 && periodRevenueCents >= 0.
struct ReportSnapshot {
    std::string reportTitle;
    std::int64_t periodStartEpoch = 0;
    std::int64_t periodEndEpoch = 0;
    std::vector<ports::PriceRangeItem> inventoryItems;
    std::vector<ports::OrderTimeRecord> orders;
    std::int64_t totalAvailableUnits = 0;
    std::int64_t totalInventoryValueCents = 0;
    std::int64_t periodRevenueCents = 0;

    bool keepsPromise() const;
};

// Invariant: Template Method base class enforcing a fixed 3-step operational report pipeline (SR3):
//   Step 1: Collect & aggregate ReportSnapshot (validate title, window, compute totals).
//   Step 2: Format sections & rows via polymorphic hooks.
//   Step 3: Render final format envelope.
// Subclasses cannot reorder or skip steps because exportReport() is non-virtual.
class ReportExporter {
public:
    virtual ~ReportExporter() = default;

    virtual std::string formatName() const = 0;

    // Non-virtual Template Method locking the 3-step sequence.
    std::string exportReport(const ReportRequest& request,
                             const ports::IRevenueRangeQuery* revenueIndex = nullptr) const;

protected:
    static bool isRevenueEligibleStatus(ports::OrderStatus status);

    virtual void onStepExecuted(int stepNumber) const { (void)stepNumber; }

    virtual std::string formatHeader(const ReportSnapshot& snapshot) const = 0;
    virtual std::string formatInventorySectionHeader() const = 0;
    virtual std::string formatInventoryRow(const ports::PriceRangeItem& item) const = 0;
    virtual std::string formatOrderSectionHeader() const = 0;
    virtual std::string formatOrderRow(const ports::OrderTimeRecord& order) const = 0;
    virtual std::string formatSummary(const ReportSnapshot& snapshot) const = 0;
    virtual std::string renderEnvelope(const ReportSnapshot& snapshot,
                                       const std::string& body) const = 0;

private:
    ReportSnapshot collectSnapshot(const ReportRequest& request,
                                   const ports::IRevenueRangeQuery* revenueIndex) const;
    std::string formatBody(const ReportSnapshot& snapshot) const;
};

// Concrete exporter producing readable plain-text operational reports.
class PlainTextReportExporter final : public ReportExporter {
public:
    std::string formatName() const override { return "PlainText"; }

protected:
    std::string formatHeader(const ReportSnapshot& snapshot) const override;
    std::string formatInventorySectionHeader() const override;
    std::string formatInventoryRow(const ports::PriceRangeItem& item) const override;
    std::string formatOrderSectionHeader() const override;
    std::string formatOrderRow(const ports::OrderTimeRecord& order) const override;
    std::string formatSummary(const ReportSnapshot& snapshot) const override;
    std::string renderEnvelope(const ReportSnapshot& snapshot,
                               const std::string& body) const override;
};

// Concrete exporter producing RFC-4180 escaped CSV output (zero <sstream>/<fstream>).
class CsvReportExporter final : public ReportExporter {
public:
    std::string formatName() const override { return "CSV"; }

protected:
    std::string formatHeader(const ReportSnapshot& snapshot) const override;
    std::string formatInventorySectionHeader() const override;
    std::string formatInventoryRow(const ports::PriceRangeItem& item) const override;
    std::string formatOrderSectionHeader() const override;
    std::string formatOrderRow(const ports::OrderTimeRecord& order) const override;
    std::string formatSummary(const ReportSnapshot& snapshot) const override;
    std::string renderEnvelope(const ReportSnapshot& snapshot,
                               const std::string& body) const override;

private:
    static std::string escapeCsvField(const std::string& field);
};

// Concrete exporter producing GitHub-Flavored Markdown tables and KPI summary.
class MarkdownReportExporter final : public ReportExporter {
public:
    std::string formatName() const override { return "Markdown"; }

protected:
    std::string formatHeader(const ReportSnapshot& snapshot) const override;
    std::string formatInventorySectionHeader() const override;
    std::string formatInventoryRow(const ports::PriceRangeItem& item) const override;
    std::string formatOrderSectionHeader() const override;
    std::string formatOrderRow(const ports::OrderTimeRecord& order) const override;
    std::string formatSummary(const ReportSnapshot& snapshot) const override;
    std::string renderEnvelope(const ReportSnapshot& snapshot,
                               const std::string& body) const override;

private:
    static std::string escapeMarkdownCell(const std::string& cell);
};

}  // namespace domain

#endif  // DOMAIN_REPORT_EXPORTER_HPP
