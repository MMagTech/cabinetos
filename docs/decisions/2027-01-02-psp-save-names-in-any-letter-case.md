# A PSP save's names count in any letter case

- **Decided:** A PSP save holding its PARAM.SFO in any letter case is used, every name kept as it was sent. A file of the console's with the same name in another letter case is kept aside and makes way for it; when it cannot be kept, the console's save stays and the new one is not used. Two names in one save that differ only in letter case are refused.
- **Date:** 2027-01-02
- **Why:** Names on a PSP's memory stick have no letter case, and a save that has been on a PSP, a phone and a computer can come as `PARAM.sfo`. The console's drive tells the two apart: both would stay, and PPSSPP opens the old one. Writing the name back in capitals was the other way, and was not taken: by Sigil's restore code, another device that holds the save as `PARAM.sfo` on a drive with no letter case could write the new name and then remove the old one, the same file. PS3 keeps the exact name.
- **Numbers:** #917 "Existing PSP saves will not load".
- **Replaces:** none.
