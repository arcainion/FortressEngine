# v4.77 candidate — positive-face portal reassembly

Baseline 19348bf1068cea048668f19e04eff949145d34a1. Replace neighbor/chunk calculations in global portal reconstruction with positive-face coordinate checks. Preserve exact physical edge predicate, iteration order, counters, full global union, ABI and persistence. No sparse cache or dirty-frontier assumption.

Stage482 adds simultaneous edits on both sides of x/y/z seams at populated scales, comparing exact raw DSU labels, boundary and region vectors and counters to the retained stage480 oracle. Existing cold allocation rejection checks retained. Stage481 workflow continues to run native, historical replay, Windows and paired publication gates.

Status: IMPLEMENTED / CI NOT YET OBSERVED. No new performance, qualification or series closure claim. Dirty rebuild fault injection and licensed Unity remain outstanding.
