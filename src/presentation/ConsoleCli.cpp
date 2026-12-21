#include "presentation/ConsoleCli.hpp"

#include <cctype>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "domain/Money.hpp"
#include "domain/Order.hpp"
#include "domain/Quantity.hpp"
#include "domain/ReportExporter.hpp"
#include "domain/Sku.hpp"
#include "domain/UndoCommand.hpp"
#include "domain/ports/IOrderEventListener.hpp"
#include "dsa/adapters/HashSkuFrequencyCounter.hpp"

namespace presentation {

namespace {

std::string trim(const std::string& raw) {
    std::size_t begin = 0;
    while (begin < raw.size() && std::isspace(static_cast<unsigned char>(raw[begin]))) {
        ++begin;
    }
    std::size_t end = raw.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(raw[end - 1]))) {
        --end;
    }
    return raw.substr(begin, end - begin);
}

domain::ports::ProductRecord toProductRecord(const domain::Product& product) {
    domain::ports::ProductRecord rec;
    rec.sku = product.sku().value();
    rec.name = product.name();
    rec.priceCents = product.unitPrice().amount();
    rec.currency = product.unitPrice().currency();
    rec.physicalStock = static_cast<int>(product.physicalStock().value());
    rec.reservedStock = static_cast<int>(product.reservedStock().value());
    return rec;
}

domain::ports::OrderRecord toOrderRecord(const domain::Order& order) {
    domain::ports::OrderRecord rec;
    rec.orderId = order.orderId();
    rec.customerId = order.customerId();
    rec.createdAtEpoch = order.createdAtEpoch();
    rec.priority = order.priorityScore();
    rec.totalCents = order.finalTotalCents();
    rec.currency = order.currency();
    rec.status = domain::ports::orderStatusToString(order.status());
    return rec;
}

}  // namespace

ConsoleCli::ConsoleCli(AppContext context) : ctx_(std::move(context)) {}

bool ConsoleCli::readLineTrimmed(std::istream& in, std::string& outLine) {
    std::string raw;
    if (!std::getline(in, raw)) {
        return false;
    }
    outLine = trim(raw);
    return true;
}

bool ConsoleCli::parseInt64Strict(const std::string& text, std::int64_t& value) {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t processed = 0;
        const std::int64_t parsed = std::stoll(text, &processed);
        if (processed != text.size()) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void ConsoleCli::syncPriceIndexFromCatalog() {
    std::vector<domain::ports::PriceRangeItem> items;
    items.reserve(catalogSkus_.size());
    for (const auto& skuStr : catalogSkus_) {
        const domain::Product* product = ctx_.inventory.findProduct(domain::Sku(skuStr));
        if (product != nullptr) {
            items.push_back({
                product->sku().value(),
                product->name(),
                product->unitPrice().amount(),
                static_cast<int>(product->availableStock().value()),
            });
        }
    }
    ctx_.priceRangeIndex.bulkLoad(items);
}

void ConsoleCli::saveAndVerifySnapshot(std::ostream& out,
                                       std::size_t& reloadedProducts,
                                       std::size_t& reloadedOrders,
                                       std::size_t& reloadedPolicies) {
    std::vector<domain::ports::ProductRecord> productRecords;
    productRecords.reserve(catalogSkus_.size());
    for (const auto& skuStr : catalogSkus_) {
        const domain::Product* product = ctx_.inventory.findProduct(domain::Sku(skuStr));
        if (product != nullptr) {
            productRecords.push_back(toProductRecord(*product));
        }
    }

    std::vector<domain::ports::OrderRecord> orderRecords;
    orderRecords.reserve(trackedOrderIds_.size());
    for (const auto& orderId : trackedOrderIds_) {
        const domain::Order* order = ctx_.orderService.findOrder(orderId);
        if (order != nullptr) {
            orderRecords.push_back(toOrderRecord(*order));
        }
    }

    ctx_.persistence.saveProducts(productRecords);
    ctx_.persistence.saveOrders(orderRecords);
    ctx_.persistence.savePolicyConfigs(ctx_.policyConfigs);

    const auto loadedProducts = ctx_.persistence.loadProducts();
    const auto loadedOrders = ctx_.persistence.loadOrders();
    const auto loadedPolicies = ctx_.persistence.loadPolicyConfigs();

    reloadedProducts = loadedProducts.size();
    reloadedOrders = loadedOrders.size();
    reloadedPolicies = loadedPolicies.size();

    out << "  [RAII Persistence] Saved & reloaded: "
        << reloadedProducts << " products, "
        << reloadedOrders << " orders, "
        << reloadedPolicies << " policies";
    if (ctx_.activePersistenceHandles != nullptr) {
        out << " (activeOpenHandles=" << ctx_.activePersistenceHandles() << ")";
    }
    out << "\n";
}

ConsoleCli::SeedOutcome ConsoleCli::seedBaselineAndRunWorkflow(std::ostream& out) {
    SeedOutcome outcome;
    if (seeded_) {
        return outcome;
    }

    // 1. MC1 + SR2: Batch import with Skip-and-Report dedup
    dsa::adapters::HashSkuFrequencyCounter dedupCounter;
    outcome.batchReport = ctx_.inventory.importBatch(
        {
            {"LAPTOP-PRO16", "Laptop Pro 16\"", 25000000, "VND", 6},
            {"LAPTOP-AIR14", "Laptop Air 14\"", 18000000, "VND", 10},
            {"MOUSE-MX3", "Wireless Mouse MX3", 2200000, "VND", 20},
            {"LAPTOP-PRO16", "Duplicate SKU", 25000000, "VND", 2},
        },
        dedupCounter);

    catalogSkus_ = {"LAPTOP-PRO16", "LAPTOP-AIR14", "MOUSE-MX3"};
    for (const auto& sku : catalogSkus_) {
        ctx_.skuTrie.insert(sku);
    }

    // 2. SR1: Admin restocks LAPTOP-PRO16 (+2) via DualStack Undo/Redo history
    ctx_.adminHistory.executeAndPush(
        std::make_unique<domain::StockIntakeCommand>(
            ctx_.inventory, domain::Sku("LAPTOP-PRO16"), domain::Quantity(2)));
    ctx_.movementWindow.pushOverwrite("RESTOCK LAPTOP-PRO16 +2");

    // 3. MC2 + MC3 + MC2a: Create orders, confirm payment, elevate priority, dispatch & ship
    const domain::Order& ordA = ctx_.orderService.createDraftOrder(
        "ORD-1001", "CUST-ALPHA", 5, {{"LAPTOP-PRO16", 3}}, ctx_.promoPolicy, ctx_.shippingPolicy);
    ctx_.orderService.createDraftOrder(
        "ORD-1002", "CUST-BETA", 9, {{"MOUSE-MX3", 2}}, ctx_.promoPolicy, ctx_.shippingPolicy);
    trackedOrderIds_ = {"ORD-1001", "ORD-1002"};

    ctx_.orderService.confirmPayment("ORD-1001");
    ctx_.orderService.confirmPayment("ORD-1002");
    ctx_.orderService.updateOrderPriority("ORD-1001", 20);  // Escalate ORD-1001 above ORD-1002

    outcome.dispatchedOrderId = ctx_.orderService.dispatchNextOrder();
    ctx_.orderService.packOrder(outcome.dispatchedOrderId);
    ctx_.orderService.shipOrder(outcome.dispatchedOrderId);
    ctx_.movementWindow.pushOverwrite("SHIP " + outcome.dispatchedOrderId);

    // 4. SR4: Notify low-stock observers if product crossed threshold
    const auto& laptopAfterShip = ctx_.inventory.requireProduct(domain::Sku("LAPTOP-PRO16"));
    if (laptopAfterShip.availableStock().value() <= ctx_.lowStockObserver.threshold()) {
        ctx_.eventDispatcher.notifyLowStock(domain::ports::LowStockEvent(
            laptopAfterShip.sku().value(),
            static_cast<int>(laptopAfterShip.availableStock().value()),
            ctx_.lowStockObserver.threshold()));
    }
    ctx_.orderService.deliverOrder(outcome.dispatchedOrderId);

    outcome.ordACreatedAt = ordA.createdAtEpoch();
    outcome.ordAFinalTotal = ordA.finalTotalCents();
    reportStartEpoch_ = ordA.createdAtEpoch();
    reportEndEpoch_ = ordA.createdAtEpoch() + 86400;

    // 5. MC2b + SR3: Range index & PrefixSum revenue + Template Method report
    syncPriceIndexFromCatalog();
    const auto midPriceItems = ctx_.priceRangeIndex.queryByPriceRange(2000000, 20000000);
    outcome.midPriceHitCount = midPriceItems.size();

    ctx_.revenueQuery.build({
        {ordA.createdAtEpoch(), ordA.finalTotalCents()},
        {ordA.createdAtEpoch() + 86400, 4400000},
    });
    outcome.periodRevenue = ctx_.revenueQuery.queryTotalRevenue(reportStartEpoch_, reportEndEpoch_);

    domain::ReportRequest reportReq;
    reportReq.reportTitle = "Unified Capstone Operations Report";
    reportReq.periodStartEpoch = reportStartEpoch_;
    reportReq.periodEndEpoch = reportEndEpoch_;
    reportReq.inventoryItems = midPriceItems;
    reportReq.orders = {
        {ordA.orderId(), ordA.createdAtEpoch(), ordA.finalTotalCents(), ordA.status()},
    };
    domain::PlainTextReportExporter reportExporter;
    const std::string reportText = reportExporter.exportReport(reportReq, &ctx_.revenueQuery);
    outcome.reportFormat = reportExporter.formatName();
    outcome.reportBytes = reportText.size();

    // 6. MC2 RAII Persistence: bulk save & reload snapshot (zero queries in storage)
    outcome.savedProducts = catalogSkus_.size();
    saveAndVerifySnapshot(out,
                          outcome.reloadedProducts,
                          outcome.reloadedOrders,
                          outcome.reloadedPolicies);

    ctx_.auditLogger.flush();
    seeded_ = true;
    return outcome;
}

int ConsoleCli::runDemoScenario(std::ostream& out) {
    out << "=== Unified E-Commerce Inventory & Order Engine (OOP + DSA Capstone) ===\n";
    const SeedOutcome outcome = seedBaselineAndRunWorkflow(out);
    const auto& laptopAfterShip = ctx_.inventory.requireProduct(domain::Sku("LAPTOP-PRO16"));
    const auto suggestions = ctx_.skuTrie.suggestTopK("LAP", 5);

    out << "[Summary]\n"
        << "  Batch Accepted / Duplicates : " << outcome.batchReport.acceptedCount
        << " / " << outcome.batchReport.duplicateCount << "\n"
        << "  Trie Prefix 'LAP' Matches   : " << suggestions.size() << "\n"
        << "  Dispatched First (MC2a Heap): " << outcome.dispatchedOrderId
        << " (Total: " << outcome.ordAFinalTotal << " VND)\n"
        << "  LAPTOP-PRO16 Available/Phys : " << laptopAfterShip.availableStock().value()
        << " / " << laptopAfterShip.physicalStock().value() << "\n"
        << "  Recent Movements Window     : " << ctx_.movementWindow.size() << "\n"
        << "  Admin Undo Stack Depth      : " << ctx_.adminHistory.undoCount() << "\n"
        << "  Price Range [2M..20M] Hits  : " << outcome.midPriceHitCount << "\n"
        << "  PrefixSum Period Revenue    : " << outcome.periodRevenue << " VND\n"
        << "  Report Format Exported      : " << outcome.reportFormat
        << " (" << outcome.reportBytes << " bytes)\n"
        << "  CSV Snapshot Reloaded       : " << outcome.reloadedProducts << " products / "
        << outcome.reloadedOrders << " orders / " << outcome.reloadedPolicies << " policies\n";
    if (ctx_.activePersistenceHandles != nullptr) {
        out << "  Active Persistence Handles  : " << ctx_.activePersistenceHandles() << "\n";
    }
    return 0;
}

void ConsoleCli::demoInvariantViolation(std::ostream& out) {
    out << "\n--- Intentional Invariant Violation Demo (OOP MC1) ---\n";
    try {
        const domain::Money invalidMoney(-100, "VND");
        (void)invalidMoney;
    } catch (const std::exception& ex) {
        out << "  [REJECTED] Money(-100, \"VND\") -> " << ex.what() << "\n";
    }

    const auto& before = ctx_.inventory.requireProduct(domain::Sku("LAPTOP-PRO16"));
    const long long beforeAvail = before.availableStock().value();
    const long long beforePhys = before.physicalStock().value();
    try {
        ctx_.inventory.reserveStock(domain::Sku("LAPTOP-PRO16"), domain::Quantity(99999));
    } catch (const std::exception& ex) {
        out << "  [REJECTED] reserveStock(LAPTOP-PRO16, 99999) -> " << ex.what() << "\n";
    }
    const auto& after = ctx_.inventory.requireProduct(domain::Sku("LAPTOP-PRO16"));
    out << "  [STATE UNCHANGED] LAPTOP-PRO16 available/physical: "
        << beforeAvail << "/" << beforePhys << " -> "
        << after.availableStock().value() << "/" << after.physicalStock().value() << "\n";
}

int ConsoleCli::runInteractiveMenu(std::istream& in, std::ostream& out) {
    out << "=== Interactive Defense CLI (Presentation Layer Only) ===\n";
    seedBaselineAndRunWorkflow(out);

    while (true) {
        out << "\n[Menu]\n"
            << "  1. Look up product by SKU (MC1 HashTable)\n"
            << "  2. Prefix autocomplete top-K (SR4 Trie)\n"
            << "  3. Filter products by price range [min, max] (MC2b Range Query)\n"
            << "  4. Dispatch next urgent order (MC2a IndexedHeap)\n"
            << "  5. Admin Undo last command (SR1 DualStack)\n"
            << "  6. View recent stock movements window (SR5 CircularBuffer)\n"
            << "  7. Export operational report & PrefixSum revenue (SR3)\n"
            << "  8. Save & verify CSV snapshot (MC2 RAII CsvStorage)\n"
            << "  9. Demo intentional invariant violation & safe rejection (MC1)\n"
            << "  0. Exit\n"
            << "Select option: ";

        std::string line;
        if (!readLineTrimmed(in, line)) {
            out << "\n[EOF] Exiting.\n";
            break;
        }
        std::int64_t choice = -1;
        if (!parseInt64Strict(line, choice)) {
            out << "  [Invalid input] Please enter a menu number (0-9).\n";
            continue;
        }

        try {
            if (choice == 0) {
                out << "Exiting interactive CLI.\n";
                break;
            }
            if (choice == 1) {
                out << "  Enter SKU: ";
                std::string rawSku;
                if (!readLineTrimmed(in, rawSku)) {
                    break;
                }
                const domain::Product* product = ctx_.inventory.findProduct(domain::Sku(rawSku));
                if (product == nullptr) {
                    out << "  Product not found: " << rawSku << "\n";
                } else {
                    out << "  " << product->sku().value() << " | " << product->name()
                        << " | " << product->unitPrice().amount() << " " << product->unitPrice().currency()
                        << " | avail=" << product->availableStock().value()
                        << " / phys=" << product->physicalStock().value() << "\n";
                }
            } else if (choice == 2) {
                out << "  Enter prefix: ";
                std::string prefix;
                if (!readLineTrimmed(in, prefix)) {
                    break;
                }
                const auto hits = ctx_.skuTrie.suggestTopK(prefix, 5);
                out << "  Matches (" << hits.size() << "):";
                for (const auto& sku : hits) {
                    out << " " << sku;
                }
                out << "\n";
            } else if (choice == 3) {
                out << "  Min price (VND): ";
                std::string minStr;
                if (!readLineTrimmed(in, minStr)) {
                    break;
                }
                out << "  Max price (VND): ";
                std::string maxStr;
                if (!readLineTrimmed(in, maxStr)) {
                    break;
                }
                std::int64_t minPrice = 0;
                std::int64_t maxPrice = 0;
                if (!parseInt64Strict(minStr, minPrice) || !parseInt64Strict(maxStr, maxPrice)) {
                    out << "  [Invalid input] Prices must be integers.\n";
                    continue;
                }
                syncPriceIndexFromCatalog();
                const auto hits = ctx_.priceRangeIndex.queryByPriceRange(minPrice, maxPrice);
                out << "  Found " << hits.size() << " product(s):\n";
                for (const auto& item : hits) {
                    out << "    - " << item.sku << " (" << item.priceCents << " VND, avail="
                        << item.availableStock << ")\n";
                }
            } else if (choice == 4) {
                if (ctx_.dispatchIndex.empty()) {
                    out << "  Dispatch queue is currently empty.\n";
                } else {
                    const std::string nextOrderId = ctx_.orderService.dispatchNextOrder();
                    out << "  Dispatched from IndexedHeap: " << nextOrderId << "\n";
                }
            } else if (choice == 5) {
                if (!ctx_.adminHistory.canUndo()) {
                    out << "  Undo stack is empty.\n";
                } else {
                    const std::string undone = ctx_.adminHistory.undo();
                    out << "  Undid command: " << undone
                        << " (undo=" << ctx_.adminHistory.undoCount()
                        << ", redo=" << ctx_.adminHistory.redoCount() << ")\n";
                }
            } else if (choice == 6) {
                const auto events = ctx_.movementWindow.snapshotNewestToOldest();
                out << "  Recent movements (" << events.size() << "/" << ctx_.movementWindow.capacity() << "):\n";
                for (const auto& ev : events) {
                    out << "    - " << ev << "\n";
                }
            } else if (choice == 7) {
                syncPriceIndexFromCatalog();
                domain::ReportRequest req;
                req.reportTitle = "Interactive Operations Report";
                req.periodStartEpoch = reportStartEpoch_;
                req.periodEndEpoch = reportEndEpoch_;
                req.inventoryItems = ctx_.priceRangeIndex.queryByPriceRange(0, 1000000000);
                for (const auto& orderId : trackedOrderIds_) {
                    const domain::Order* ord = ctx_.orderService.findOrder(orderId);
                    if (ord != nullptr) {
                        req.orders.push_back(
                            {ord->orderId(), ord->createdAtEpoch(), ord->finalTotalCents(), ord->status()});
                    }
                }
                domain::PlainTextReportExporter plain;
                domain::CsvReportExporter csv;
                domain::MarkdownReportExporter md;
                out << "  [Revenue PrefixSum] "
                    << ctx_.revenueQuery.queryTotalRevenue(reportStartEpoch_, reportEndEpoch_) << " VND\n";
                out << "  [Formats] PlainText=" << plain.exportReport(req, &ctx_.revenueQuery).size()
                    << "B | CSV=" << csv.exportReport(req, &ctx_.revenueQuery).size()
                    << "B | Markdown=" << md.exportReport(req, &ctx_.revenueQuery).size() << "B\n";
            } else if (choice == 8) {
                std::size_t rp = 0;
                std::size_t ro = 0;
                std::size_t rpol = 0;
                saveAndVerifySnapshot(out, rp, ro, rpol);
            } else if (choice == 9) {
                demoInvariantViolation(out);
            } else {
                out << "  [Invalid option] Choose 0-9.\n";
            }
        } catch (const std::exception& ex) {
            out << "  [REJECTED] " << ex.what() << "\n";
        }
    }

    ctx_.auditLogger.flush();
    return 0;
}

}  // namespace presentation
