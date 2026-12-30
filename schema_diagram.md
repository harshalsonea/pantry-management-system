# Database relationship diagram

```mermaid
erDiagram
    PRODUCTS ||--o{ LOTS : contains
    PRODUCTS ||--o{ REQUESTS : requested
    REQUESTS ||--o{ PICKS : plans
    LOTS ||--o{ PICKS : supplies
    LOTS ||--o{ MOVEMENTS : records
    REQUESTS o|--o{ MOVEMENTS : issues
    LOTS ||--o{ CORRECTIONS : audits
    SETTINGS {
        int id PK
        int day_no
    }
    PRODUCTS {
        int id PK
        varchar code UK
        varchar unit
    }
    LOTS {
        int id PK
        int product_id FK
        varchar batch_code
        int expires_day
        int units
        int version
    }
    REQUESTS {
        int id PK
        int request_key UK
        int product_id FK
        int wanted
        int found
        enum state
        int day_no
        int deadline
    }
    PICKS {
        int request_id PK,FK
        int lot_id PK,FK
        int units
    }
    MOVEMENTS {
        int id PK
        int lot_id FK
        enum kind
        int quantity
        int day_no
        int request_id FK
    }
    CORRECTIONS {
        int id PK
        int lot_id FK
        int old_expiry
        int new_expiry
        int day_no
    }
```

Plain text join map:

products.id -> lots.product_id -> lots.id -> picks.lot_id
products.id -> requests.product_id -> requests.id -> picks.request_id
lots.id -> movements.lot_id
requests.id -> movements.request_id (optional; only issues)
lots.id -> corrections.lot_id
settings: a single row holds the simulated current day and serializes writes.
