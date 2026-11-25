# `src/domain/ports/` — Pure Abstract Interfaces

Đặt toàn bộ Pure Abstract Interfaces tại đây để tách rời `Domain Core` khỏi `DSA Core` và `Infrastructure`:
- **DSA Engine Ports:** `IProductIndex`, `IOrderDispatchIndex`, `IOrderRangeQuery`, `IPrefixCatalog`
- **Infrastructure Ports:** `IClock`, `IPersistence`, `IAuditLogger`, `IInventoryObserver`

Mọi lớp cơ sở đa hình bắt buộc có `virtual ~InterfaceName() = default;` và không chứa logic cài đặt.
