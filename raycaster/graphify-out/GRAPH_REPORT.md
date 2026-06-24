# Graph Report - My32Blit_C_Examples\raycaster  (2026-05-19)

## Corpus Check
- 4 files · ~74,471 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 31 nodes · 39 edges · 6 communities
- Extraction: 100% EXTRACTED · 0% INFERRED · 0% AMBIGUOUS
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- [[_COMMUNITY_Community 1|Community 1]]
- [[_COMMUNITY_Community 2|Community 2]]

## God Nodes (most connected - your core abstractions)
1. `render()` - 7 edges
2. `get_flag()` - 4 edges
3. `reset_game()` - 4 edges
4. `get_random_empty_loc()` - 3 edges
5. `update_position()` - 3 edges
6. `update()` - 3 edges
7. `render_world()` - 3 edges
8. `init()` - 2 edges
9. `take_screenshot()` - 2 edges
10. `render_sky()` - 2 edges

## Surprising Connections (you probably didn't know these)
- `render_world()` --calls--> `get_flag()`  [EXTRACTED]
  raycaster.c → raycaster.c  _Bridges community 2 → community 1_

## Communities (6 total, 0 thin omitted)

### Community 1 - "Community 1"
Cohesion: 0.39
Nodes (7): blur_mask(), render(), render_sky(), render_sprites(), render_stars(), render_world(), take_screenshot()

### Community 2 - "Community 2"
Cohesion: 0.4
Nodes (6): get_flag(), get_random_empty_loc(), init(), reset_game(), update(), update_position()

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `get_flag()` connect `Community 2` to `Community 1`?**
  _High betweenness centrality (0.003) - this node is a cross-community bridge._
- **Why does `reset_game()` connect `Community 2` to `Community 1`?**
  _High betweenness centrality (0.003) - this node is a cross-community bridge._