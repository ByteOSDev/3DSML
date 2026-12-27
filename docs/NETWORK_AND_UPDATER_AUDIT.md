# Network, Store, and Updater Audit

## Beta 10 transport change

- Updater and Store now use libcurl linked against the devkitPro 3ds-curl and 3ds-mbedtls ports instead of libctru httpc for HTTPS requests. The intended compatibility improvement is TLS 1.2 support for GitHub and raw GitHub hosts.
- TLS peer verification and hostname verification are explicitly enabled. The existing Luma3DS PEM bundle is passed as CURLOPT_CAINFO; the client refuses non-HTTPS URLs and permits HTTPS redirects only.
- A Settings > General > Extensive errors preference controls whether request failures show curl/HTTP/TLS verification/redirect/byte-count/effective-URL diagnostics or a concise error.
- A shared 1 MiB SOC buffer is initialized once and reused by libcurl and YACM nearby transfers. SOC is intentionally not torn down between requests.
- The CI cross-build passed, but this is not proof of on-console network success. Validate CA bundle parsing, GitHub API requests, release-asset redirects, Store catalogue downloads, memory use, and local socket transfers on an Original 3DS. Do not mark TLS fixed until those tests pass.

**Audit date:** 2026-12-27  
**Target:** Original Nintendo 3DS (ARMv6K / libctru)  
**Status:** Beta 10 replaces the Updater and Store httpc request paths with libcurl/mbedTLS and adds selectable extensive network diagnostics. CI run 52158290641 passed and produced the 3DSX/ELF; physical Original 3DS validation is pending.

## Beta 9 follow-up: repeated TLS failure and Store catalogue crash

### Findings from the new report and source review

- A separate transfer bug was found in both Store and Updater: the code passed `sizeof(buffer)` after assigning the static array to a pointer. On the 3DS this evaluates to 4 bytes, not 16 KiB. Both paths now pass `sizeof(storeDownloadBuffer)` / `sizeof(updateDownloadBuffer)` so the HTTP client receives the real chunk capacity.

- The uploaded Store crash dump is a compact 244-byte exception record. I matched its code addresses against the Beta 9 CI ELF: `0x001112F0` resolves to `Network::AddTrustedCertificates`, and `0x00110A1C` resolves inside `AddLumaPemBundle`. This places the crash in the certificate-loading path used by the Store catalogue download.
- A source-level stack-pressure issue was found in both download paths. Store and Updater each reserved a 16 KiB transfer buffer on the call stack. During the request, the certificate loader nested additional large PEM scratch arrays (8 KiB encoded data plus a 6 KiB DER buffer, and another 8 KiB scan buffer in the nested priority-certificate scan). This can exceed the small 3DS application stack once HTTP/libctru frames are included.
- The Store and Updater transfer buffers and certificate-loader scratch buffers have been moved to static storage. The loader is synchronous and is not called concurrently, so these scratch buffers are not shared between simultaneous requests.
- The UniStore JSON string reader also had incorrect escape handling: an escaped quote prematurely ended a value, and a backslash could leave a NUL gap in the output. It now handles escaped quotes, backslashes, common control escapes, and ASCII `\\uXXXX` escapes with bounded output.
- The previous TLS prioritization was incomplete. The earlier diagnostic `G32+` and `S94+` proved that USERTrust ECC and Sectigo E46 were registered. E36 is an intermediate and should arrive in the server-provided chain, so a local `I0?` field was misleading.
- Sectigo's current ECC DV hierarchy identifies **Sectigo Public Server Authentication CA DV E36** as the issuing CA under **Sectigo Public Server Authentication Root E46**. The GitHub certificate information observed during this investigation also identifies E36 as the leaf issuer. The loader prioritizes E46 and USERTrust ECC from the existing Luma3DS bundle. E36 is an intermediate CA and is expected to be sent by the server; its absence from the root bundle is normal.
- The diagnostic reports only the two root-bundle entries (`G` and `S`). The `S` entry is Sectigo E46, a root certificate; it is not an intermediate.
- The observed 40 accepted certificates may still indicate a service-side resource limit, but the public 3DS documentation does not establish a universal 40-certificate limit or define `0xD8A0A001`. The new ordering ensures the three certificates in the observed GitHub path are attempted first if a limit exists.


### Additional Beta 9 request-path fixes

- Updater release-list reads now retry DOWNLOADPENDING responses that temporarily return zero bytes, with a bounded retry count. Previously the loop stopped immediately on a zero-byte pending response and could report a false request failure.
- Store and Updater now close HTTP contexts only after a successful context open. This avoids attempting to close zero/uninitialized handles when context creation fails.
- The Updater package downloader now reports the actual TLS/request result before considering the HTTP status. Previously a TLS failure before an HTTP response could be reduced to the unhelpful HTTP status 0 message.
- Store failures now use the same scrollable diagnostic popup as the Updater. The previous Store UI searched for a small set of English substrings, so a TLS diagnostic and several catalog-parse errors did not open the popup. Store popup handling also now consumes input before navigation/actions.
- The Store and Updater treat a failed SD temporary-file open as a write failure rather than silently continuing with no file.

These fixes improve error handling and avoid known request-path faults. They do not resolve the remaining 0xD8A0A03C certificate-verification failure. The 3DS SSL service's 0xD8A0A001 registration error is still not documented by the available public references, and the apparent 40-certificate acceptance count is not established as a hard limit.

### Security and validation

- HTTPS certificate verification remains enabled. No certificate checks are bypassed, and no certificate is downloaded from the network or embedded as a new trust anchor.
- Re-test the updater and Store on the Original 3DS. A successful result requires the HTTPS request itself to complete; successful registration counters alone are not proof that the full server chain verifies.
- Re-test Store catalogue download and confirm no crash dump is produced. The stack-pressure finding is a strong source-level explanation, not a symbolicated proof of the uploaded crash.
- If the TLS error persists with `G+` and `S+`, capture the complete diagnostic again; the remaining cause will need a different investigation.

References:
- [Sectigo: Public Root CAs migration and ECC DV issuing CA](https://www.sectigo.com/sectigo-public-root-cas-migration)
- [Sectigo: New Public Roots and Issuing CA hierarchy](https://www.sectigo.com/knowledge-base/detail/Sectigo-new-Public-Roots-and-Issuing-CAs-Hierarchy)
- [3dbrew: HTTP Services and documented HTTP error codes](https://3dbrew.org/wiki/HTTP_Services)

## Confirmed issues carried forward from beta.13

### Implemented in this branch

1. **Release checks assumed compact JSON.** The updater searched for the exact substring "tag_name":"". GitHub's Releases API returns normal JSON with whitespace between keys, colons, and values (for example, "tag_name": "v0.2.0-beta.13"). The parser now skips JSON whitespace and reads the prerelease value separately.
2. **Store downloads did not follow release-asset redirects.** The Store accepted only HTTP 200 from the original URL. GitHub release assets commonly redirect to object storage, so a valid catalog entry could fail with a 3xx response. The Store now follows one absolute HTTPS redirect and checks the final status.
3. **Store downloads were capped at 4 MiB.** Larger CIA files or homebrew packages could be cut off. The limit is now 32 MiB, the advertised content length is checked, and the transfer is streamed in small chunks instead of buffering the entire file.
4. **Updater downloads buffered the entire package and had a 2 MiB ceiling.** The updater now streams to a temporary file, supports up to three HTTPS redirects, checks the reported content length, checks SD write/close errors, and only renames the temporary file after a complete transfer.
5. **Failed downloads could leave a file with its final extension.** Store and 3DSML updater downloads now use a .part file and remove it when validation or writing fails.
6. **Store catalogs exposed only the first ten results.** The source allowed up to 24 entries but prevented selection beyond index 9. The list now scrolls through the available entries.
7. **Settings mixed appearance controls and update actions.** The update channel, check, and download actions have moved into a dedicated Updater launcher app.
8. **Launcher navigation had no all-app position indicator.** The home screen now shows one dot per launcher app, highlights the selected app, and animates a small selection indicator. The selected tile has restrained vertical motion when animations are enabled.
10. **Nearby CIA transfers could leave partial files and trust the received filename.** The receiver now restricts filenames, writes to a temporary file, checks the exact byte count, and renames only after a complete receive. The sender now sends exactly the file size recorded before transfer and detects local read failures.

## Remaining issues and limitations

- The current loading screen is a short animated pre-operation screen; synchronous network checks can still hold on its final frame until the request returns. A fully asynchronous request loop is a separate improvement.

### Network reliability

- Store and updater requests now add the built-in certificate roots and, when present, parse and load certificates from Luma3DS's PEM bundle at sdmc:/config/ssl/cacert.pem. TLS verification remains enabled. This path still needs validation against the console's installed Luma3DS bundle and current GitHub/Store hosts.
- The Store follows one redirect only. Some hosts can use multiple redirects; the 3DSML updater follows up to three.
- There is no complete Wi-Fi readiness/retry state machine yet. A user can enter the Store while the console is still associating with an access point.
- Store catalog and release checks are synchronous. Downloads show progress, but other long requests can still make the interface feel unresponsive.
- Custom DNS, incorrect console date/time, captive portals, weak Wi-Fi, and remaining TLS certificate errors still need clearer, separately classified diagnostics.
- The simple UniStore parser is not a full JSON parser. Escaped strings, unusual formatting, nested metadata, and some archive-based app entries may be skipped or misread.
- Store entries still use a fixed in-memory limit of 24. Catalog pagination/search and app-specific metadata are not implemented.

### Certificate registration investigation (Beta 7)

- The reported outer result `0xD8A0A03C` is documented by 3dbrew as an HTTPS server-certificate verification failure. It does not identify which local CA-bundle entry failed.
- HTTPC's `AddTrustedRootCA` command is documented as forwarding to SSLC's `AddTrustedRootCA`. The documented SSLC root-chain command accepts DER data and adds it to a chain; the documentation does not identify a 35-certificate global limit.
- 3dbrew's Internet Browser notes a request that adds 48 root certificates. This is evidence against assuming that 35 is a universal API limit, but it does not establish the capacity of every Old 3DS system-software version or every application context.
- The documented maximum of two RootCertChain objects is a limit on chain objects, not a stated limit of two certificates per HTTP context.
- The public references reviewed do not document the reported service result `0xD8A0A001`. 3DSML therefore must not label it as a duplicate, malformed-certificate, or capacity error without further evidence.
- The current report (5 built-in roots added, 118 PEM blocks decoded, 35 PEM roots added, 83 registration failures, no decode/size failures) shows that Base64 decoding and the app's size guards are not accounting for the 83 failures. It does not, by itself, prove why the system service rejected them.
- Beta 7 now records the first four failed PEM positions (1-based), decoded DER lengths, and individual service result codes. The Updater and Store TLS popups display these samples so the next console report can distinguish an early capacity cutoff from scattered per-certificate failures.
- Do not discard certificates, replace the bundle automatically, or weaken TLS verification based on the current counters. First inspect the failure positions and compare their DER lengths/results. A repeated failure beginning at one position would support investigating a resource/capacity limit; failures scattered throughout the file would point toward per-entry behavior. These are diagnostic hypotheses, not confirmed causes.
- The SSL Services reference also notes that certificate not-before/not-after timestamps are not validated against the System Settings clock by the documented SSL path. Therefore the Network Repair clock check is useful as general device information, but correcting the clock is not currently an evidence-backed fix for this particular `0xD8A0A03C` report.

References:
- [3dbrew: HTTPC:AddTrustedRootCA](https://www.3dbrew.org/wiki/HTTPC%3AAddTrustedRootCA)
- [3dbrew: SSLC:AddTrustedRootCA](https://www.3dbrew.org/wiki/SSLC%3AAddTrustedRootCA)
- [3dbrew: HTTP Services](https://www.3dbrew.org/wiki/HTTP_Services)
- [3dbrew: Internet Browser](https://www.3dbrew.org/wiki/Internet_Browser)
- [3dbrew: SSL Services](https://www.3dbrew.org/wiki/SSL_Services)

### Beta 8 GitHub certificate-chain follow-up

- A live certificate-chain lookup on 2026-12-26 reported GitHub's chain as `github.com → Sectigo Public Server Authentication CA DV E36 → Sectigo Public Server Authentication Root E46 → USERTrust ECC Certification Authority`.
- The user's reported bundle shape (118 PEM blocks, approximately 195 KB) matches the Mozilla-derived bundle dated 2026-10-20: 118 blocks, 200,112 bytes. In that bundle, USERTrust ECC is PEM certificate 31 and Sectigo E46 is certificate 93.
- This makes USERTrust ECC the critical trust-anchor candidate for the current GitHub chain. E46 is also prioritized as a fallback chain anchor/intermediate candidate, because the 3DS SSL service may have limited path-building behavior.
- Beta 8 scans the existing Luma bundle's human-readable CA labels, registers USERTrust ECC and Sectigo E46 before the remaining roots, and skips them during the ordinary pass to avoid duplicate registration. It reports their positions and registration status as `G` and `S`.
- The 3dbrew SSLC documentation says `AddTrustedRootCA` adds the supplied DER data to the root-CA chain without parsing it. The documented maximum of two applies to RootCertChain objects, not the number of certificates in a chain. The exact service registration error `0xD8A0A001` and any per-chain certificate limit remain undocumented.
- This change is deliberately limited to certificates already present in the user's trusted Mozilla/Luma bundle. It does not download roots, alter the bundle, or disable TLS verification. It is a targeted compatibility workaround and still requires console testing.

External references:
- [Current GitHub certificate chain](https://who.is/certificates/github.com)
- [Mozilla CA bundle revision history](https://curl.se/docs/caextract.html)
- [Mozilla-derived bundle with certificate labels](https://github.com/composer/ca-bundle/blob/2c99cf2e92516985dea4914812b93d9daf01cdd6/res/cacert.pem)
- [3dbrew: SSLC AddTrustedRootCA](https://www.3dbrew.org/wiki/SSLC%3AAddTrustedRootCA)
- [3dbrew: HTTP Services and TLS root chains](https://www.3dbrew.org/wiki/HTTP_Services)

### Download and install behavior

- Store downloads are staged under sdmc:/3ds/3DSML/downloads/. They are not automatically installed or copied into an app-specific Homebrew Launcher folder. CIA files still require a CIA installer; 3DSX files must be placed in a location the Homebrew Launcher can browse.
- The Store currently selects direct .3dsx or .cia URLs. It does not yet safely extract ZIP/7z packages or honor per-app install instructions.
- The current updater downloads the 3DSML CIA only. It stages the file; it does not install or replace the running title automatically.
- Download integrity is checked using transfer completion and Content-Length when provided. A trusted SHA-256 manifest and digest verification are still needed before enabling one-tap installs.
- Filename validation and collision handling for arbitrary catalog URLs need a dedicated pass.

### Luma3DS, Rosalina, and GodMode9

- **Rosalina is part of Luma3DS**, not an independent package. A Luma update must treat the matching boot.firm and release files as one versioned package.
- The Updater currently displays Luma3DS/Rosalina and GodMode9 as planned targets; it does not install either yet.
- Luma3DS releases include a release archive and boot.firm. A safe updater needs to verify the selected stable release, stage a backup, verify the downloaded file, and provide a recoverable replacement flow.
- GodMode9 releases are archives with more than one relevant file. Supporting them requires verified archive extraction and preserving the expected SD-card directory structure.
- No updater action should write to NAND or silently change boot-critical files. Firmware-component updates should remain opt-in, clearly show the exact files being changed, and preserve a rollback copy.

### UI and runtime

- Motion includes the launcher indicator/tile, shared selection highlights, and short fade transitions when opening, closing, or switching modules. Tab labels remain stationary while their highlight moves. Per-row list interpolation and dialog transitions are not implemented.
- The Original 3DS is memory- and CPU-constrained. Animation should be short, low-cost, optional, and never block input or background network work.
- Hardware tests are still required for Wi-Fi startup, redirect handling, large downloads, SD-full behavior, interrupted transfers, and all screen transitions.

## Suggested test matrix

| Area | Test cases |
|---|---|
| Wi-Fi | Connected before launch; Wi-Fi connects after launch; disconnected; weak signal; incorrect system date; custom DNS |
| HTTP/TLS | HTTP 200; 3xx redirect; redirect chain; 404; 429; 5xx; timeout; certificate failure |
| Store | Catalog refresh; custom HTTPS catalog; malformed catalog; 24+ entries; scroll to last item; switch 3DSX/CIA |
| Downloads | Small and large files; unknown Content-Length; SD nearly full; disconnect mid-transfer; retry after failure |
| Nearby transfer | Invalid filename; wrong transfer size; sender read failure; receiver disconnect; incomplete file cleanup |
| File results | No final file on failure; no leftover .part; exact size on success; existing filename collision |
| 3DSX | Confirm output location is visible in Homebrew Launcher and required companion files are present |
| CIA | Confirm staged file can be opened by a CIA installer; verify failed/incomplete files are rejected |
| 3DSML updater | Auto-check enabled/disabled; Wi-Fi unavailable at startup and later connects; stable-only channel; all-builds channel; current version; no stable release; release with missing CIA asset |
| System components | Luma stable package and rollback; Rosalina version matches Luma; GodMode9 archive layout and rollback |
| UI | Every app dot; shoulder-button and D-pad navigation; touch selection; stationary tab labels; animations enabled/disabled; no dropped input during motion |

## External implementation references

- Universal-Updater releases document Wi-Fi readiness, CA bundle handling, certificate verification, progress indicators, and network-related fixes.
- Luma3DS installation and upgrade notes describe updating from its release archive and replacing boot.firm.
- The Universal-Updater guide describes the distinction between CIA installation and 3DSX placement, plus catalog-driven downloads.


## Beta 4 source-review findings

The following issues were found and corrected in the Beta 4 source pass:

- Regular launcher touch hit-testing used a fixed right edge that cut off part of the final visible tile when Wide spacing was selected. The hitbox now derives from tile width and configured spacing.
- Settings drew spacing buttons below the usable bottom-screen area and drew them over the Grid row controls. The controls now appear only in Regular layout and fit within the screen.
- Settings touch selection did not consistently update D-pad focus. Touching theme/layout/grid-row/spacing controls now updates the selected settings item.
- Music and Notes top-screen helper text had become stale as their functions were implemented. The display now reports current Music status and Notes state.
- M4A files were listed despite there being no M4A decoder. They are no longer presented as playable library entries.
- Compressed audio metadata was not bounded before buffer allocation. The decoder now accepts only 8–48 kHz mono/stereo streams and rejects null/empty paths.
- Automatic updater checks could run at startup while Wi-Fi was disconnected. They now wait for a nonzero Wi-Fi signal before attempting the request.

These are source-level corrections only. They still require compilation and physical-console validation. The review did not establish that all network, file-format, or hardware paths are bug-free.

- WAV parsing now checks 8–48 kHz sample rates, expected mono/stereo block alignment, and complete sample frames before passing data to NDSP.
- Music/Notes directory scans now require regular files, avoiding directories with media-like suffixes being listed as tracks or notes.
- OBJ parsing now checks integer conversion range and token structure before resolving face indices; ARM32-safe negative-index handling and finite/bounded geometry checks prevent overflow and invalid floating-point data from reaching the renderer.
- Settings option navigation now uses the correct dynamic item count for Regular, List, and Grid layouts.

- The updater now uses a larger bounded release-list response buffer and rejects oversized or truncated API responses instead of treating a partial JSON document as complete.
- Settings touch hitboxes now match the visible button bounds; taps in the margins no longer accidentally change layouts, grid row counts, or icon spacing.

- The updater previously requested a fixed `3DSML.cia` asset, while the published Beta 3 release actually uses `3DSML_b0.4-3.cia`. The download URL now derives the versioned asset name from the release tag (underscore normalized to hyphen).
- Stable-only update checks now query GitHub's dedicated latest-stable endpoint instead of scanning a bounded page of prereleases. All-build checks request only the newest ten releases.

- Notes previously drew all entries without scrolling even though only the first eight rows fit the visible area; D-pad selection could reach invisible entries. Added an eight-row scrolling window and matching touch-index calculation.
- Drawing-note loading now validates the stored point count and exact file length before reading; malformed files leave an empty drawing instead of retaining stale point data.
- Note rename now requires the original extension, preventing notes from disappearing from the filtered list or being misinterpreted as drawing files.
- Corrected Music and Notes status/help text so it matches current controls and supported formats.

- Music and YACM previously drew every entry into a fixed-height screen region without a corresponding scrolling window; later entries were clipped and touch coordinates could select the wrong item. Both lists now show bounded visible windows, scroll with D-pad navigation, and map touch rows to the current scroll offset.

- CIA, general-file, and note rename operations previously relied on `rename()` without checking whether the destination already existed; on the SD filesystem this could replace an existing file. They now reject same-name operations and existing destinations before renaming.


## Beta 4 follow-up — 2026-12-25

- The default catalog now uses the raw Universal-DB file at `https://raw.githubusercontent.com/Universal-Team/db/master/docs/unistore/universal-db.unistore`, avoiding an HTML website response.
- The Store parser now walks the current `storeContent` array as individual JSON objects and reads download URLs from nested `script[].file` entries. It still intentionally limits the in-memory list to 24 downloadable entries and is not a complete general-purpose JSON parser.
- Catalog HTML responses are identified before JSON parsing. A new versioned local catalog filename avoids silently reusing an older downloaded catalog.
- The updater now prints the exact TLS result code. Result `0xD8A0A03C` means the 3DS HTTP service failed to verify the HTTPS server certificate; check the console clock and the current Luma3DS CA bundle at `sdmc:/config/ssl/cacert.pem`. The application does not disable certificate verification. This device-side trust issue cannot be confirmed fixed until tested with the user's installed CA bundle and the actual console result code.
- GitHub Actions successfully compiled and verified the 3DSX/ELF outputs on `ab50b6a`. CIA packaging remains dependent on a local `makerom` installation.


## Beta 5 TLS follow-up

- The user-observed updater result `0xD8A0A03C` is the HTTP service's TLS server-certificate verification failure. Store catalog HTTPS fails in the same shared trust path.
- The shared certificate loader now exposes counts for successfully added built-in roots, successfully parsed Luma PEM roots, and whether `sdmc:/config/ssl/cacert.pem` was found. Store and Updater include these values in their TLS failure messages.
- This is diagnostic instrumentation, not a claim that the console trust problem is fixed. The next hardware test must check system date/time, bundle presence/content, loaded-root counts, and the actual host certificate chain. Certificate verification remains enabled.


## Beta 6 TLS follow-up

- The reported Updater count of 40 and Store count of 80 were cumulative process-wide totals: every new request added the five built-in roots to the same counter. They did not mean that a single HTTP context contained 40 or 80 built-in roots.
- The shared loader now resets its diagnostic counters before loading certificates into each new HTTP context. The reported values should therefore reflect that individual request; the expected built-in count from the current five-entry list is at most five, while the Luma count reflects certificates successfully added from the PEM file.
- TLS error messages now retain the missing-bundle warning and explicitly advise checking the console clock and CA bundle.
- This fixes misleading diagnostics only. A remaining `0xD8A0A03C` still means certificate verification failed. With the Luma bundle successfully loaded, the next checks are the console date/time, whether the bundle is current, and the actual certificate chain presented by the failing host. Verification remains enabled.
- References: 3dbrew documents `0xD8A0A03C` as failure to verify the HTTPS server certificate; libctru documents `httpcAddTrustedRootCA` as accepting DER-encoded root certificates; Universal-Updater documents the Luma bundle path `sdmc:/config/ssl/cacert.pem`.


## Beta 6 network repair utility

- Updater → Network repair reports the current local date/time and flags dates outside the supported plausibility window.
- The CA scanner checks `sdmc:/config/ssl/cacert.pem`, reports its size, and counts PEM certificate blocks while detecting malformed or incomplete BEGIN/END structure.
- The scanner does not modify the CA file. A structurally readable PEM file is not proof that its certificates are current, valid, or sufficient for a particular HTTPS host.
- Clock synchronization is handed off to Luma3DS Rosalina: open the Rosalina menu, choose Miscellaneous options, then Update date and time via NTP.
- Automatic CA replacement is intentionally not implemented while TLS verification is failing. A replacement bundle must be obtained from a trusted source; 3DSML must not bypass TLS verification to bootstrap its own trust store.
- Physical Original 3DS validation remains required.


## Beta 8 follow-up: priority roots present, TLS still fails

User-reported diagnostic after priority loading:

    TLS D8A0A03C B5-0 P35/118/118 D0 O0 A83 E D8A0A001
    G32+
    S94+
    F35:1386:D8A0A001
    F36:1425:D8A0A001
    F37:953:D8A0A001
    F38:886:D8A0A001

Interpretation:

- The HTTPS request still fails certificate verification (0xD8A0A03C).
- All five built-in roots were added (B5-0). The PEM parser decoded all 118 certificates without decode/size failures (P35/118/118, D0, O0).
- USERTrust ECC at PEM position 32 and Sectigo E46 at position 94 were both found and successfully registered (G32+, S94+). The Beta 8 priority-loading change is doing what it was designed to do.
- 83 other certificate-registration attempts failed with 0xD8A0A001; the first four samples are at PEM positions 35–38. This is an HTTP-module result, but its exact meaning is not documented in the available 3DS service references.
- Exactly 40 certificates were accepted in total (five built-in plus 35 PEM). This is consistent with a service-side capacity/state constraint, but it does not prove a universal 40-certificate limit. The documented limit of two applies to RootCertChain objects, not the number of certificates within one chain.

The current evidence does not establish why GitHub's chain is still rejected even though both prioritized certificates were added. Possible remaining causes include a different chain/anchor than the one previously observed, an untrusted or unsupported intermediate, or behavior in the 3DS TLS verifier. Do not disable certificate verification or blindly add more roots. The next useful diagnostic is to capture the certificate chain presented by the exact failing host at the time of the request and compare every issuer/subject and signature relationship with the installed bundle; the current counters alone cannot identify the missing link.
