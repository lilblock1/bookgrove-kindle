# BookGrove milestones

- [x] Create a standalone native C application scaffold.
- [x] Implement initial framebuffer UI drawing through FBInk.
- [x] Scan the app-owned books directory and Kindle documents folder.
- [x] Add a basic TXT/Markdown reader screen.
- [x] Add an independent touch event loop and persistent settings.
- [x] Persist per-book reading progress and finished/unread status under `/mnt/us/bookgrove/`.
- [x] Add a host-only C syntax-check target.
- [ ] Build against the actual Kindle hard-float sysroot and a matching FBInk library.
- [ ] Verify rendering dimensions, refresh behavior and touch coordinate calibration on KT6.
- [ ] Implement EPUB metadata, OPF manifest/spine parsing and embedded cover extraction.
- [ ] Implement EPUB layout/pagination, progress persistence and bookmarks.
- [ ] Add per-book reading profiles and expanded typography settings.
- [ ] Add searchable metadata and functional Recent/Series/Genres/Search shelves.
- [ ] Add PDF rendering after compatibility and licensing review.
- [ ] Integrate Wi-Fi/Bluetooth access without replacing existing drivers/services.
- [ ] Validate suspend/resume, input, refresh behavior, RAM use and clean exit on the physical Kindle.
- [ ] Consider an opt-in, reversible startup mechanism only after device and recovery testing.
