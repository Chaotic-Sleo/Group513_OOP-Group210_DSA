#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "domain/Money.hpp"
#include "domain/Order.hpp"
#include "domain/PolicyFactory.hpp"
#include "domain/PricingPolicies.hpp"
#include "domain/Quantity.hpp"
#include "domain/ReportExporter.hpp"
#include "domain/Sku.hpp"
#include "domain/ports/IPromotionPolicy.hpp"
#include "domain/ports/IShippingFeePolicy.hpp"
#include "dsa/adapters/SortedRangeAdapters.hpp"

namespace {

int gPassed = 0;
int gFailed = 0;

void check(bool condition, const char* expr, int line) {
    if (condition) {
        ++gPassed;
    } else {
        ++gFailed;
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

template <typename Fn>
void checkThrows(Fn&& fn, const char* desc, int line) {
    try {
        fn();
        ++gFailed;
        std::cerr << "[FAIL] Line " << line << ": Expected exception for " << desc << "\n";
    } catch (const std::exception&) {
        ++gPassed;
    }
}

// Local ad-hoc promotion policy proving OCP: Order works with zero changes.
class WeekendFlashPromo final : public domain::ports::IPromotionPolicy {
public:
    explicit WeekendFlashPromo(std::int64_t flatDiscount)
        : id_("WKND-FLASH"), flatDiscount_(flatDiscount) {}

    const std::string& policyId() const override { return id_; }
    std::string describe() const override { return "WeekendFlash"; }
    std::int64_t calculateDiscountCents(std::int64_t subtotalCents, int itemCount) const override {
        if (subtotalCents < 0 || itemCount < 0) {
            throw std::invalid_argument("Negative input");
        }
        return subtotalCents < flatDiscount_ ? subtotalCents : flatDiscount_;
    }

private:
    std::string id_;
    std::int64_t flatDiscount_;
};

// Spy subclass verifying ReportExporter Template Method executes fixed 1 -> 2 -> 3 order.
class StepRecordingExporter final : public domain::ReportExporter {
public:
    mutable std::vector<int> steps;

    std::string formatName() const override { return "StepSpy"; }

protected:
    void onStepExecuted(int stepNumber) const override { steps.push_back(stepNumber); }
    std::string formatHeader(const domain::ReportSnapshot&) const override { return "H\n"; }
    std::string formatInventorySectionHeader() const override { return "IH\n"; }
    std::string formatInventoryRow(const domain::ports::PriceRangeItem&) const override {
        return "IR\n";
    }
    std::string formatOrderSectionHeader() const override { return "OH\n"; }
    std::string formatOrderRow(const domain::ports::OrderTimeRecord&) const override {
        return "OR\n";
    }
    std::string formatSummary(const domain::ReportSnapshot&) const override { return "S\n"; }
    std::string renderEnvelope(const domain::ReportSnapshot&,
                               const std::string& body) const override {
        return "<ENV>" + body + "</ENV>";
    }
};

domain::Order makeSampleOrder(std::int64_t unitPrice, int qty) {
    std::vector<domain::OrderLine> lines;
    lines.emplace_back(domain::Sku("SKU-A"), domain::Quantity(qty), domain::Money(unitPrice, "VND"));
    return domain::Order("ORD-1", "CUST-1", 10, 1700000000LL, std::move(lines));
}

void testExtendedPolicyInvariants() {
    domain::CappedPercentagePromotionPolicy capped("CAP-20", 20, 50000);
    CHECK(capped.keepsPromise());
    CHECK(capped.category() == domain::ports::PolicyCategory::Promotion);
    CHECK(capped.calculateDiscountCents(100000, 1) == 20000);
    CHECK(capped.calculateAmountCents(1000000, 1) == 50000);
    CHECK(capped.calculateDiscountCents(10000, 1) == 2000);
    CHECK(capped.calculateDiscountCents(std::numeric_limits<std::int64_t>::max(), 1) == 50000);
    CHECK(!capped.describe().empty());
    checkThrows([&] { capped.calculateDiscountCents(-1, 1); }, "negative subtotal", __LINE__);
    checkThrows([&] { capped.calculateDiscountCents(100, -1); }, "negative itemCount", __LINE__);
    checkThrows([] { domain::CappedPercentagePromotionPolicy("", 10, 100); }, "empty id", __LINE__);
    checkThrows([] { domain::CappedPercentagePromotionPolicy("X", 0, 100); }, "0% promo", __LINE__);
    checkThrows([] { domain::CappedPercentagePromotionPolicy("X", 91, 100); }, "91% promo", __LINE__);
    checkThrows([] { domain::CappedPercentagePromotionPolicy("X", 10, 0); }, "zero cap", __LINE__);

    domain::VipTierPromotionPolicy vip("VIP-15", 500000, 15);
    CHECK(vip.keepsPromise());
    CHECK(vip.category() == domain::ports::PolicyCategory::Promotion);
    CHECK(vip.calculateDiscountCents(499999, 2) == 0);
    CHECK(vip.calculateDiscountCents(500000, 2) == 75000);
    CHECK(!vip.describe().empty());
    checkThrows([] { domain::VipTierPromotionPolicy("V", 0, 15); }, "zero minSubtotal", __LINE__);
    checkThrows([] { domain::VipTierPromotionPolicy("V", 100, 95); }, "percent > 90", __LINE__);

    domain::ExpressShippingPolicy express("EXP", 30000, 5000);
    CHECK(express.keepsPromise());
    CHECK(express.category() == domain::ports::PolicyCategory::Shipping);
    CHECK(express.calculateShippingFeeCents(100000, 0) == 30000);
    CHECK(express.calculateAmountCents(100000, 4) == 50000);
    CHECK(!express.describe().empty());
    checkThrows([] { domain::ExpressShippingPolicy("E", -1, 0); }, "neg base fee", __LINE__);
    checkThrows([] { domain::ExpressShippingPolicy("E", 0, -5); }, "neg per-item", __LINE__);
    checkThrows(
        [] {
            domain::ExpressShippingPolicy huge("E", 10, std::numeric_limits<std::int64_t>::max());
            (void)huge.calculateShippingFeeCents(100, 2);
        },
        "express overflow",
        __LINE__);

    domain::TieredItemShippingPolicy tiered("TIER", 25000, 3, 8000);
    CHECK(tiered.keepsPromise());
    CHECK(tiered.category() == domain::ports::PolicyCategory::Shipping);
    CHECK(tiered.calculateShippingFeeCents(100000, 1) == 25000);
    CHECK(tiered.calculateShippingFeeCents(100000, 3) == 25000);
    CHECK(tiered.calculateShippingFeeCents(100000, 5) == 41000);
    CHECK(!tiered.describe().empty());
    checkThrows([] { domain::TieredItemShippingPolicy("T", 10, 0, 5); }, "0 threshold", __LINE__);
    checkThrows([] { domain::TieredItemShippingPolicy("T", -1, 2, 5); }, "neg base", __LINE__);
    checkThrows([] { domain::TieredItemShippingPolicy("T", 10, 2, -1); }, "neg extra", __LINE__);
}

void testLspAndOcpWithOrderAndFactory() {
    domain::PolicyFactory factory;
    domain::registerExtendedPolicies(factory);
    CHECK(factory.supportsType("capped_percentage_promo"));
    CHECK(factory.supportsType("vip_tier_promo"));
    CHECK(factory.supportsType("express_shipping"));
    CHECK(factory.supportsType("tiered_item_shipping"));

    std::vector<std::unique_ptr<domain::ports::IPricingPolicy>> promos;
    promos.push_back(factory.createFromLine("P1,percentage_discount,percent,10,"));
    promos.push_back(factory.createFromLine("P2,capped_percentage_promo,percent,20,50000"));
    promos.push_back(factory.createFromLine("P3,vip_tier_promo,min_sub,400000,15"));
    promos.push_back(std::make_unique<WeekendFlashPromo>(35000));

    auto ship = factory.createFromLine("S1,tiered_item_shipping,base,20000,2:7000");
    auto expShip = factory.createFromLine("S2,express_shipping,base,30000,5000");

    // Sample order subtotal = 500,000 VND, qty = 3
    const std::vector<std::int64_t> expectedDiscounts = {50000, 50000, 75000, 35000};
    for (std::size_t i = 0; i < promos.size(); ++i) {
        domain::Order ord = makeSampleOrder(250000, 2);  // subtotal 500,000, qty 2
        ord.recalculateTotals(promos[i].get(), ship.get());
        CHECK(ord.discountCents() == expectedDiscounts[i]);
        CHECK(ord.shippingFeeCents() == 20000);  // qty 2 <= threshold 2
        CHECK(ord.keepsPromise());
    }

    domain::Order ord3 = makeSampleOrder(200000, 3);  // subtotal 600,000, qty 3
    ord3.recalculateTotals(promos[1].get(), ship.get());
    CHECK(ord3.discountCents() == 50000);
    CHECK(ord3.shippingFeeCents() == 27000);  // 20000 + (3 - 2) * 7000
    CHECK(ord3.finalTotalCents() == 577000);
    ord3.recalculateTotals(nullptr, expShip.get());
    CHECK(ord3.discountCents() == 0);
    CHECK(ord3.shippingFeeCents() == 45000);  // 30000 + 3 * 5000
    CHECK(ord3.finalTotalCents() == 645000);

    // Invalid extended config line format
    checkThrows(
        [&] { (void)factory.createFromLine("BAD,tiered_item_shipping,base,20000,invalid"); },
        "missing colon in tiered_item_shipping",
        __LINE__);
    checkThrows(
        [&] { (void)factory.createFromLine("BAD2,tiered_item_shipping,base,20000,1:2:3"); },
        "too many colons in tiered_item_shipping",
        __LINE__);
}

void testReportExportersTemplateMethod() {
    domain::ReportRequest req;
    req.reportTitle = "Daily Ops, \"Q4\" | Test";
    req.periodStartEpoch = 100;
    req.periodEndEpoch = 200;
    req.inventoryItems = {
        {"SKU-01", "Laptop, Pro \"16\"", 25000000, 2},
        {"SKU-02", "Mouse | Wireless", 500000, 4},
    };
    req.orders = {
        {"ORD-1", 100, 100000, domain::ports::OrderStatus::Delivered},
        {"ORD-2", 150, 200000, domain::ports::OrderStatus::Cancelled},
        {"ORD-3", 200, 300000, domain::ports::OrderStatus::Confirmed},
        {"ORD-4", 250, 400000, domain::ports::OrderStatus::Delivered},
    };

    StepRecordingExporter spy;
    const std::string spyOut = spy.exportReport(req);
    CHECK(spy.steps.size() == 3);
    CHECK(spy.steps[0] == 1 && spy.steps[1] == 2 && spy.steps[2] == 3);
    CHECK(spyOut.find("<ENV>") == 0);

    domain::PlainTextReportExporter textExp;
    const std::string textOut = textExp.exportReport(req);
    CHECK(textExp.formatName() == "PlainText");
    CHECK(textOut.find("Total Available Units   : 6") != std::string::npos);
    CHECK(textOut.find("Total Inventory Value   : 52000000") != std::string::npos);
    CHECK(textOut.find("Period Eligible Revenue : 400000") != std::string::npos);

    domain::CsvReportExporter csvExp;
    const std::string csvOut = csvExp.exportReport(req);
    CHECK(csvExp.formatName() == "CSV");
    CHECK(csvOut.find("\"Laptop, Pro \"\"16\"\"\"") != std::string::npos);
    CHECK(csvOut.find("SUMMARY,6,52000000,400000") != std::string::npos);

    domain::MarkdownReportExporter mdExp;
    const std::string mdOut = mdExp.exportReport(req);
    CHECK(mdExp.formatName() == "Markdown");
    CHECK(mdOut.find("Mouse \\| Wireless") != std::string::npos);
    CHECK(mdOut.find("**Period Eligible Revenue:** 400000") != std::string::npos);

    // Revenue query port integration (PrefixSumRevenueAdapter)
    dsa::adapters::PrefixSumRevenueAdapter revAdapter;
    revAdapter.build({{100, 100000}, {200, 300000}, {250, 400000}});
    const std::string indexedText = textExp.exportReport(req, &revAdapter);
    CHECK(indexedText.find("Period Eligible Revenue : 400000") != std::string::npos);

    // Invalid requests rejected
    domain::ReportRequest badTitle = req;
    badTitle.reportTitle = "";
    checkThrows([&] { (void)textExp.exportReport(badTitle); }, "empty report title", __LINE__);

    domain::ReportRequest badRange = req;
    badRange.periodStartEpoch = 300;
    badRange.periodEndEpoch = 100;
    checkThrows([&] { (void)textExp.exportReport(badRange); }, "start > end", __LINE__);
}

}  // namespace

int main() {
    testExtendedPolicyInvariants();
    testLspAndOcpWithOrderAndFactory();
    testReportExportersTemplateMethod();

    std::cout << "[Han OOP Tests] Passed: " << gPassed << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
