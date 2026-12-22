# ScholarMatch AI

A local C++17 desktop application for browsing scholarships, performing
rule-based eligibility checks, and tracking student applications. The UI uses
Qt 6 Widgets and the project uses CMake.

This repository is an educational application prototype. It does not provide a
remote API, scrape provider websites, submit applications, or guarantee that a
candidate is eligible for a scholarship.

## Table of contents

- [Repository overview](#repository-overview)
- [Architecture](#architecture)
- [Getting started](#getting-started)
- [Development workflow](#development-workflow)
- [Runtime data](#runtime-data)
- [Core data types](#core-data-types)
- [Algorithm behavior](#algorithm-behavior)
- [Main components](#main-components)
- [Complexity reference](#complexity-reference)
- [Flows](#flows)
- [Security and privacy](#security-and-privacy)
- [Limitations and known constraints](#limitations-and-known-constraints)

## Repository overview

```text
.
├── CMakeLists.txt
├── LICENSE
├── scholarmatch-data.json
└── src
    ├── main.cpp
    ├── mainwindow.h
    ├── mainwindow.cpp
    ├── models.h
    ├── datastore.h
    ├── datastore.cpp
    ├── dsa.h
    └── dsa.cpp
```

| File or directory | Responsibility |
|---|---|
| `src/main.cpp` | Creates `QApplication` and opens `MainWindow` |
| `src/mainwindow.*` | Qt widgets, navigation, dialogs, form validation, table rendering |
| `src/datastore.*` | In-memory state, account operations, JSON loading/saving |
| `src/dsa.*` | Search, filtering, matching, sorting, and related-record queries |
| `src/models.h` | Plain C++ structs used across UI, persistence, and algorithms |
| `scholarmatch-data.json` | Runtime data file created or used beside the project |

## Architecture

```mermaid
flowchart LR
    UI[MainWindow<br/>Qt Widgets] --> DS[DataStore]
    UI --> DSA[DSA]
    DS --> MODELS[Model Structs]
    DSA --> MODELS
    DS --> JSON[(Local JSON File)]
    UI --> PROVIDER[Provider website<br/>via HTTP/HTTPS URL]

    subgraph src
        UI
        DS
        DSA
        MODELS
    end
```

The application is organized as three direct layers:

- **Presentation:** `MainWindow` builds Qt pages and translates user actions into
  model operations.
- **Domain and persistence:** `DataStore` owns account, profile, scholarship,
  application, and administrator state.
- **Algorithms:** `DSA` operates on model structures and returns filtered,
  sorted, or ranked collections.

There is no service, database server, or network synchronization layer.

## Getting started

### Prerequisites

- C++17 compiler
- CMake 3.16 or newer
- Qt 6 Widgets development package
- A Qt-compatible compiler kit

### Configure and build with CMake

From the repository root:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

If Qt is not discovered automatically, configure the Qt prefix:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="<Qt installation or kit prefix>"
```

Do not combine Qt and compiler kits that target incompatible architectures.

### Run

```powershell
.\build\Release\ScholarMatchAI.exe
```

If Qt deployable DLLs are not available in the build directory, run or deploy
through the matching Qt kit or Qt Creator configuration.

### Qt Creator

1. Open `CMakeLists.txt` as a CMake project.
2. Select a Qt 6 kit with C++17 support.
3. Configure and build the `ScholarMatchAI` executable target.
4. Run the target from Qt Creator.

## Development workflow

### Build targets

The CMake project defines one executable target:

```cmake
qt_add_executable(ScholarMatchAI ...)
```

It links the Qt Widgets module and enables Qt automatic Meta-Object Compiler
processing.

### Adding a UI page

1. Add a page builder declaration to `MainWindow`.
2. Implement the page in `src/mainwindow.cpp`.
3. Add the page to `pages` in `MainWindow`.
4. Add or update navigation in `updateNavigationForRole()`.
5. Add role checks in the relevant navigation handlers.
6. Add refresh logic for state that can change outside the page.

### Adding a scholarship field

1. Add the field to `Scholarship` in `src/models.h`.
2. Update JSON serialization and deserialization in `datastore.cpp`.
3. Update the scholarship form in `mainwindow.cpp`.
4. Update scholarship table rendering and detail dialogs if the field is visible.
5. Update `DSA::search`, filtering, matching, or sorting if the field participates
   in one of those operations.
6. Update demo data and this README.

### Adding an account field

1. Add the field to `UserAccount` or `StudentProfile`.
2. Update `studentToJson()` and `studentFromJson()` or the account JSON loop.
3. Update account/profile UI and refresh methods.
4. Update save and logout logic so active-profile changes are not lost.

### Adding or changing DSA behavior

DSA functions are stateless and accept models or collections as parameters.
Keep UI-specific objects such as `QTableWidget` out of `dsa.cpp`; return model
structures instead.

Use `src/dsa.h` for the public interface and `src/dsa.cpp` for implementation.

## Runtime data

The application uses `scholarmatch-data.json`.

### Location

`DataStore::dataFilePath()` searches parent directories for `CMakeLists.txt`.
When found, the JSON file is stored beside that file. Otherwise, it is stored
beside the executable.

If no current file exists, the datastore checks Qt's former AppData location and
migrates a matching JSON file when possible.

### Persistence

`DataStore::load()`:

- opens and parses the JSON object;
- reconstructs the student profile and active-user state;
- loads users, administrator credentials, scholarships, and application nodes;
- adds demo scholarships when the scholarship array is empty.

`DataStore::save()`:

- serializes active and inactive student profiles;
- writes users, administrator credentials, scholarships, and applications;
- writes through `QSaveFile` and commits atomically when successful.

### JSON shape

Top-level keys:

```json
{
  "student": {},
  "users": [],
  "admin": {},
  "scholarships": [],
  "applications": []
}
```

Actual field names are defined by the conversion helpers in
`src/datastore.cpp`. Changes should remain backward compatible or include explicit
default values in `*FromJson()` conversion.

## Core data types

All core structs are in `src/models.h`.

| Type | Purpose |
|---|---|
| `StudentProfile` | Name, nationality, degree, field, preferred country, GPA |
| `UserAccount` | Username, password salt/hash, profile, suspension state |
| `UserSummary` | Non-sensitive account summary for admin tables |
| `Scholarship` | Provider listing and eligibility metadata |
| `Application` | Scholarship tracker entry and current status |
| `EligibilityResult` | Status, reasons, and relevance score for a scholarship |

### Scholarship data

The scholarship deadline is stored as `YYYY-MM-DD`. JSON IDs are integers.
The default demo data should not be treated as verified scholarship information.

### Application ownership

Applications use a singly linked list and carry an `ownerUsername`.
Account operations must preserve ownership when:

- creating the first account;
- switching or logging out a student;
- deleting an account;
- saving or loading the application list.

## Algorithm behavior

The public DSA interface is declared in `src/dsa.h`.

### Search

`DSA::search()` performs a case-insensitive contains check against:

- scholarship name;
- provider;
- country;
- degree level;
- field;
- funding.

An empty keyword returns the original vector.

### Student filtering

`DSA::filterForStudent()` derives a target degree from the student's current
degree:

| Current degree | Target degree |
|---|---|
| High School | Bachelors |
| Bachelors | Masters |
| Masters | PhD |
| Other or PhD | No target-degree filter |

Degree and field accept `Any` or an empty string as wildcards where implemented.

### Eligibility matching

`DSA::match()` checks deadline, nationality, degree, GPA, field, and preferred
country. It produces:

- `Expired`
- `Needs information`
- `Not eligible`
- `Eligible (criteria match)`

The current score is 100 points maximum:

| Check | Score |
|---|---:|
| Nationality | 25 |
| Degree | 25 |
| GPA | 25 |
| Field | 15 |
| Country preference | 10 |

Missing profile fields do not necessarily make a student ineligible; they can
produce `Needs information`.

`match()` partition-stabilizes eligible records first, then stable-sorts records
inside status groups by descending relevance score.

## Main components

### `MainWindow`

`MainWindow` owns:

- the stacked Qt pages;
- navigation and role visibility;
- account dialogs;
- profile editing;
- table refresh;
- scholarship CRUD;
- application tracking;
- data save/rollback calls.

State changes should call the smallest applicable refresh function rather than
rebuilding the entire window.

### `DataStore`

`DataStore` owns:

- `QVector<Scholarship> scholarships`;
- the active `StudentProfile`;
- student account records;
- administrator credentials;
- the linked application list;
- JSON load/save operations.

The copy and assignment constructors are intentionally deleted.

### `DSA`

`DSA` is a stateless utility class with public static methods:

- `search`
- `filterForStudent`
- `sortByDeadline`
- `match`
- `relatedScholarshipsByField`

It must not perform file I/O or Qt UI updates.

## Complexity reference

Let:

- `n` = scholarship count;
- `u` = student-account count;
- `a` = application-node count;
- `k` = string-field length or search-key length;
- `r` = displayed table-row count.

| Operation | Average time | Auxiliary space |
|---|---|---|
| `DSA::search` | O(nk) | O(n) |
| `DSA::filterForStudent` | O(nk) | O(n) |
| `DSA::sortByDeadline` | O(n log n) | O(n) due to copy input |
| `DSA::match` | O(nk + n log n) | O(n) |
| `DSA::relatedScholarshipsByField` | O(nk) | O(n) |
| `DataStore::load` / `save` | O(u + n + a + JSON size) | O(u + n + a) |
| Linear account lookup | O(u) | O(1) |
| Application linked-list lookup | O(a) | O(1) |
| Linked-list removal or insertion | O(a) | O(1) |
| Scholarship ID lookup / maximum-ID scan | O(n) | O(1) |
| `refreshScholarships` | O(nk + r) | O(n + r) |
| `refreshMatches` | O(nk + n log n + r) | O(n + r) |
| `refreshApplications` | O(a + r) | O(r) |
| `refreshUsers` | O(u + r) | O(u + r) |

`QVector` removal or insertion can move existing elements. Account mutations
after lookup can therefore have O(u) behavior, and scholarship mutations can
have O(n) behavior. UI complexity also excludes Qt's internal layout and widget
costs.

## Flows

### Application startup

```mermaid
flowchart TD
    A[main creates QApplication] --> B[Construct MainWindow]
    B --> C[Load JSON through DataStore]
    C --> D[Build Qt pages and navigation]
    D --> E{Any active account?}
    E -->|No| F[Open account dialog]
    E -->|Yes| G[Restore student session]
    F --> H{Sign in, create, or admin setup}
    H --> I[Refresh role navigation]
    G --> I
```

### Student action flow

```mermaid
flowchart TD
    A[Student action] --> B{Action type}
    B -->|Profile| C[Update StudentProfile]
    B -->|Find scholarships| D[Filter and search]
    B -->|Check eligibility| E[Run DSA match]
    B -->|Track application| F[Append linked-list node]
    C --> G[Update active user profile]
    G --> H[Save JSON]
    D --> I[Render table]
    E --> I
    F --> H
    H --> J[Refresh affected pages]
```

### Matching flow

```mermaid
flowchart TD
    A[Student profile] --> B[Filter target degree]
    B --> C[Filter field]
    C --> D[For each scholarship]
    D --> E{Deadline valid and passed?}
    E -->|Yes| F[Expired]
    E -->|No| G[Check nationality]
    G --> H[Check degree]
    H --> I[Check GPA]
    I --> J[Check field]
    J --> K[Check preferred country]
    K --> L[Assign status and score]
    L --> M[Stable partition eligible status]
    M --> N[Stable-sort by relevance]
    F --> N
```

## Security and privacy

- Passwords are stored as salted SHA-256 hashes, not plaintext.
- UUID values provide the salt for each password.
- The JSON file is not encrypted and may contain account and profile data.
- The SHA-256 password scheme is unsuitable for production authentication.
- Account authorization is UI-controlled and does not protect the JSON file.
- The application has no network account synchronization.
- External application links are opened only with valid HTTP or HTTPS schemes.

Do not commit real account data or sensitive scholarship-profile information.

## Limitations and known constraints

- No automated tests or test target are currently in the repository.
- There is no database migration framework.
- Account lookup and application tracking use linear scans.
- Matching covers only the fields implemented in `DSA::match()`.
- Demo scholarship details and deadlines are not verified live.
- Data validation is mostly handled in UI dialogs and should be moved to
  reusable domain validation if the application grows.
- The active student profile and account vector are synchronized through
  explicit save/logout/profile calls.
- The JSON format is not encrypted or schema-versioned.
- Production deployment requires stronger authentication, secure local storage,
  validation, test coverage, and provider-data verification.
