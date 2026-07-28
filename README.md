# SearchX — High-Performance Search Engine in C++17

A full-text search engine built from scratch: inverted index, BM25 ranking,
trie-based autocomplete, phrase search, fuzzy matching, multithreaded
indexing, an LRU cache, and a REST API — all with zero third-party
dependencies.

Available as both an interactive console app and a REST API.

---

## Quick Start

```bash
mkdir build && cd build
cmake ..
make

# Interactive console
./searchx ../sample_data

# REST API (default port 8080)
./searchx_api ../sample_data 8080
```

No CMake? Compile directly:

```bash
g++ -std=c++17 -Iinclude -O2 -pthread \
  src/main.cpp src/DocumentReader.cpp src/Tokenizer.cpp \
  src/InvertedIndex.cpp src/Trie.cpp src/FuzzyMatcher.cpp src/SearchEngine.cpp \
  -o searchx

g++ -std=c++17 -Iinclude -O2 -pthread \
  src/api_main.cpp src/HttpServer.cpp src/DocumentReader.cpp src/Tokenizer.cpp \
  src/InvertedIndex.cpp src/Trie.cpp src/FuzzyMatcher.cpp src/SearchEngine.cpp \
  -o searchx_api
```

---

## Console Usage

```
> machine learning
  2 match(es), ranked by BM25:
   1. doc2.txt
   2. doc1.txt

> phrase:machine learning
  2 exact match(es):
   - doc2.txt
   - doc1.txt

> auto:mach
  Suggestions:
   - machine

> fuzzy:machne
  Did you mean:
   - machine
```

## REST API

```bash
./searchx_api sample_data 8080
```

| Endpoint                          | Description                          |
|------------------------------------|---------------------------------------|
| `GET /search?q=machine+learning`   | BM25-ranked search                    |
| `GET /phrase?q=machine+learning`   | Exact phrase match                    |
| `GET /autocomplete?prefix=mach`    | Trie-based prefix suggestions         |
| `GET /fuzzy?word=machne`           | Levenshtein-distance typo correction  |
| `GET /stats`                       | Document count, vocab size, thread count used |

Example:

```bash
curl "http://localhost:8080/search?q=machine+learning"
# {"query":"machine learning","results":["doc2.txt","doc1.txt"]}
```

---

## Architecture

```
Documents (.txt)
      │
      ▼
DocumentReader ──► Tokenizer ──► (lowercase, strip punctuation, remove stopwords)
      │                              │
      │                              ▼
      │                    InvertedIndex (word → [docId, positions])
      │                              │
      │                 ┌────────────┼────────────┐
      │                 ▼            ▼            ▼
      │              BM25         Phrase        Trie
      │             Ranking       Search     (autocomplete)
      │                 │            │            │
      │                 └─────┬──────┴─────┬──────┘
      │                       ▼             ▼
      │                  LRUCache      FuzzyMatcher
      │                 (query cache)  (Levenshtein)
      │                       │
      ▼                       ▼
SearchEngine (shared facade) ─┴─► results
      │
      ├──► main.cpp        (console app)
      └──► api_main.cpp + HttpServer  (REST API, raw POSIX sockets)
```

`SearchEngine` is the single source of truth — both entry points call
the exact same indexing and query logic, so there's no behavioral drift
between the console app and the API.

---

## Module Breakdown

| Module | File(s) | What it does |
|---|---|---|
| Document reading | `DocumentReader` | Loads all `.txt` files from a directory |
| Tokenization | `Tokenizer` | Lowercase, strip punctuation, remove ~25 stopwords |
| Inverted index | `InvertedIndex` | `unordered_map<word, vector<Posting>>`, each posting stores doc ID + token positions |
| Ranking | `InvertedIndex::searchRanked` | BM25 (k1=1.5, b=0.75) — same defaults as Elasticsearch/Lucene |
| Phrase search | `InvertedIndex::phraseSearch` | Uses stored positions to confirm words are consecutive and in order |
| Autocomplete | `Trie` | Classic prefix tree, O(prefix length) lookup |
| Fuzzy matching | `FuzzyMatcher` | Full DP Levenshtein distance against the vocabulary |
| Caching | `LRUCache<K,V>` | Generic template, doubly linked list + hash map, O(1) get/put |
| Parallel indexing | `SearchEngine::loadFromDirectory` | Splits documents across `hardware_concurrency()` threads for tokenization; index build stays single-threaded |
| REST API | `HttpServer`, `api_main.cpp` | Hand-rolled HTTP/1.1 server on raw POSIX sockets, thread-per-connection |

---

## Design Notes

**Why BM25 over TF-IDF.** Raw TF-IDF lets a document win just by
repeating a word many times. BM25 adds term-frequency saturation
(diminishing returns per repeat) and document-length normalization, so
a short, focused document isn't unfairly outranked by a long one that
happens to contain the word more times in absolute terms.

**Why tokenization is the parallelized step, not indexing.**
Tokenization is pure CPU work with no shared state, so it splits
cleanly across threads with zero locking — each thread owns a disjoint
slice of the results array. Building the actual index is comparatively
cheap and involves shared mutable state (`unordered_map` inserts), so
it's kept single-threaded rather than adding lock contention for
little benefit. This was verified race-free with ThreadSanitizer under
8 forced threads across 40 documents.

**Why raw sockets instead of a library for the REST API.** No
third-party HTTP library was available in the build environment, and
implementing a minimal HTTP/1.1 server directly on POSIX sockets is a
reasonable systems-programming exercise in its own right. It's
intentionally minimal — no keep-alive, no chunked transfer encoding, no
TLS — this is a demo server, not a production one.

**Known limitation — phrase search and stopwords.** Token positions are
recorded *after* stopword removal, so a phrase query containing a
stopword (e.g. `"machine of learning"`) won't match text that literally
contains "of" between the words, since "of" was stripped during
indexing. This is a standard simplification in lightweight search
engines; a production system would either keep positions in the
original token stream or index a small set of "important" stopwords
separately.

---

## What's Not Implemented

From the original project scope, deliberately left out (see the doc's
"Future Improvements" section for the full list):

- Incremental indexing (currently a full rebuild on every load)
- Distributed indexing across multiple machines
- Semantic/vector search
- A web frontend (the REST API is ready to be consumed by one)

---

## Resume Line

> Developed a high-performance full-text search engine in C++17 with an
> inverted index, BM25 ranking, trie-based autocomplete, phrase search,
> fuzzy matching (Levenshtein distance), multithreaded indexing, an LRU
> cache, and a REST API built on raw POSIX sockets — verified
> thread-safety with ThreadSanitizer under concurrent load.
