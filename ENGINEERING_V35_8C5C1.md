# v0.35.8c.5c.1: Deadline-aware discovery ranking

Production rescue_path_step ranks new persistent-mode discoveries by the best eligible worker's Manhattan distance to a safe same-level excavation face. Positive survival margins rank ahead of nonpositive margins, smallest positive margin first; among nonpositive margins, smallest deficit first. Distance and identity break victim ties, distance and identity break worker ties. Actual reachability still requires BFS. Existing reservations are not reranked. Nonpersistent modes retain their previous ranking.

Validation: native Release build; three existing rescue tests plus white-box actual DFWorld ranking regression (nearest face, worker tie, feasible victim, victim tie, existing reservation). See validation logs.

Limitations: initial BFS remains nonpersistent; Manhattan distance ignores detours, delays and competing assignments. Ranking scans victims and workers outside the BFS expansion budget; worst-case runtime unqualified. No ABI/save layout changes. Old persistent-mode command journals may produce different outcomes; replay compatibility across releases is not guaranteed. Windows, Unity, full suite and comparative survival stress not run.
