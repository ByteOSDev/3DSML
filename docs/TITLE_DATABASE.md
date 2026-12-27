# YACM title-name database

YACM includes an offline lookup table generated from the regional JSON title lists in [hax0kartik/3dsdb](https://github.com/hax0kartik/3dsdb).

The lookup uses the installed title ID. Product codes remain visible in the details view as identifiers, not as display names. The bundled data currently combines the US, GB, JP, KR, and TW lists. Non-ASCII characters are normalized to a basic printable character set so the current 3DSML text renderer can display the names reliably.

If no entry matches, YACM displays a title-category fallback. This is expected for some homebrew, system content, newer releases, or titles missing from the source database. The table is metadata only; it does not download or install titles and does not inspect title contents.

To refresh the database, regenerate `app/source/title_database.hpp` from the regional JSON files and preserve the title-ID ordering required by the binary-search lookup. The generated entries are sorted by the 16-digit title ID. Keep the source attribution in the header and this document.
