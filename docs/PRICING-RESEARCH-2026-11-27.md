# US pricing research: small idle and incremental games on Steam

Read on 2026-11-27. All prices are US dollars from the US store (`cc=us`).

## Short answer

- **Recommended US base price: $4.99 to $5.99. Start at $4.99.** Add a 10-20% launch discount for 7-14 days.
- **Median paid US price:** $5.99 across all 41 paid games in the table, and $4.99 for the 13 short incrementals (2-5 h).
- In a wider sample of 148 paid Incremental or Idler games from 2022-2026, each with at least 1,000 reviews, the median is $6.99 and the middle half sits between $4.99 and $8.99.

## Method and sources (one line per column)

- **US base price and current discount:** `store.steampowered.com/api/appdetails?appids=...&cc=us&filters=price_overview`, read 2026-11-27. "US base" is `initial`. The discount column shows any discount live on 27 Nov 2026; many games were on sale that day, so ignore `final`.
- **Release date:** `IStoreBrowseService/GetItems` (`country_code=US`), `release.steam_release_date`. This is the Steam release date, which can be later than a game's first release on another platform (Cookie Clicker, SPACEPLAN).
- **SteamDB lowest price:** **not read for any game.** `steamdb.info` answered a scripted fetch with HTTP 403, and this session's permission rules refused opening it in the browser, so I did not retry. IsThereAnyDeal, the other price-history site, also returned HTTP 403.
- **Gamalytic copies, gross revenue, reviews and average playtime:** read from the public page `gamalytic.com/game/<appid>` in a normal browser on 2026-11-27. The public API (`api.gamalytic.com/game/<id>`) needs a paid API key. **All Gamalytic numbers are ESTIMATES.** Gamalytic also prints a confidence range, for example Nodebuster 326.9K-544.7K copies; only the central value is shown here. Gamalytic's own price field matched the Steam `cc=us` base price for every game.
- **Length:** HowLongToBeat "Main Story / Completionist" hours, taken from the HLTB data that the Augmented Steam public API mirrors (`api.augmentedsteam.com/app/<appid>/v2`). HLTB itself refused automated access, so these were not checked on HLTB's own pages and player counts are not available. I spot-checked three games (Nodebuster, Digseum, The Last Cat in the Universe) against the API by hand. For idle games, HLTB counts idle time, which explains the huge figures for Cookie Clicker, Ropuka and Rusty's Retirement. "store:" quotes the game's own Steam description.
- **Launch discount:** the developer's own Steam announcement around release, read through `api.steampowered.com/ISteamNews/GetNewsForApp`. "unknown" means no announcement stated a percentage. This column replaces the SteamDB price history that could not be read.

## Comparable games (41 paid)

**A. Short incrementals (HLTB main story 5 h or less, or store says "short")**

| # | Game | App ID | Released | US base | Discount on 27 Nov 2026 | SteamDB lowest | Gamalytic est. copies / gross rev. / reviews | Gamalytic avg playtime | Length: HLTB main / completionist (store claim) | Launch discount (dev post) |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Nodebuster | 3107330 | 2024-08-13 | $2.99 | - | not read | 435.8K / $1.1M / 14.2K | 5.6h | 3.6 h / 4.1 h (store: "short") | unknown |
| 2 | Digseum | 3361470 | 2024-12-09 | $2.99 | - | not read | 277.7K / $733K / 8.3K | 3.3h | 2.0 h / 2.5 h (store: "~2.5hr") | unknown |
| 3 | A Game About Feeding A Black Hole | 3694480 | 2025-12-15 | $6.99 | - | not read | 285.1K / $1.4M / 3.9K | 5.7h | 2.0 h / 5.1 h (store: "short") | 30% |
| 4 | Space Rock Breaker | 4035270 | 2025-12-19 | $2.99 | 30% | not read | 226.8K / $509.4K / 5.1K | 3.6h | 2.9 h / 3.6 h (store: "short") | 40% (matched Winter Sale) |
| 5 | Click and Conquer | 3267900 | 2025-06-25 | $4.99 | - | not read | 88.4K / $288.1K / 2.6K | 3.1h | 2.4 h / 2.8 h (store: "~2-4 hour") | 40% |
| 6 | Keep on Mining! | 3769130 | 2025-07-30 | $4.99 | - | not read | 415.5K / $1.6M / 8.5K | 6.1h | 4.1 h / 5.1 h (store: "short") | 15%, 1 wk |
| 7 | Incredicer | 3929760 | 2025-11-27 | $2.99 | 25% | not read | 162.4K / $436.3K / 2.5K | 11.3h | 3.8 h / 4.8 h (store: "short") | unknown |
| 8 | Unfair Flips | 3925760 | 2025-09-25 | $1.99 | - | not read | 197.4K / $353.5K / 2.8K | 7.0h | 0.9 h / 7.4 h (store: "short") | unknown |
| 9 | Shelldiver | 3862670 | 2025-11-16 | $4.99 | - | not read | 532.5K / $1.6M / 19.5K | 4.4h | 3.6 h / 4.3 h | unknown |
| 10 | Leaf it Alone | 3981100 | 2025-10-30 | $5.99 | - | not read | 821.9K / $3.6M / 9.3K | 8.5h | 1.9 h / 7.1 h | unknown |
| 11 | The Last Cat in the Universe | 4197890 | 2026-04-23 | $6.99 | 30% | not read | 27.4K / $157.5K / 1.5K | 2.8h | 1.9 h / 2.5 h (store: "approx. 2-3 hours") | unknown |
| 12 | Captain Whiskers: Incremental Seas | 4249770 | 2026-02-11 | $5.99 | - | not read | 48.5K / $196.1K / 1K | 8.1h | 3.3 h / 4.5 h | 25%, 14 d |
| 13 | Meow Squad: Incremental Fishing | 4753960 | 2026-09-24 | $5.99 | - | not read | 8.5K / $36.2K / 548 | 4.0h | unknown | 25%, 14 d |

**B. Mid-length incrementals (about 5-10 h)**

| # | Game | App ID | Released | US base | Discount on 27 Nov 2026 | SteamDB lowest | Gamalytic est. copies / gross rev. / reviews | Gamalytic avg playtime | Length: HLTB main / completionist (store claim) | Launch discount (dev post) |
|---|---|---|---|---|---|---|---|---|---|---|
| 14 | Tower Wizard | 3372980 | 2025-06-19 | $2.99 | 33% | not read | 455K / $1.2M / 9.3K | 11.9h | 5.4 h / 8.4 h | unknown |
| 15 | Click Mage | 3228180 | 2025-01-06 | $4.99 | 50% | not read | 91K / $388.1K / 2.7K | 5.2h | 5.3 h / 5.6 h | 10% (announced) |
| 16 | Scritchy Scratchy | 3948120 | 2026-03-18 | $6.99 | - | not read | 1.6M / $8.4M / 21.8K | 16.1h | 7.6 h / 15.0 h | 20%, 2 wk |
| 17 | To The Core | 1988550 | 2023-08-10 | $7.99 | - | not read | 343.8K / $2.5M / 5.2K | 13.7h | 6.5 h / 10.5 h | unknown |
| 18 | SPACEPLAN | 616110 | 2017-05-04 | $2.99 | 67% | not read | 111K / $182.3K / 3.5K | 8.0h | 6.0 h / 8.6 h | unknown |

**C. Long incremental / idle / desktop-idle games**

| # | Game | App ID | Released | US base | Discount on 27 Nov 2026 | SteamDB lowest | Gamalytic est. copies / gross rev. / reviews | Gamalytic avg playtime | Length: HLTB main / completionist (store claim) | Launch discount (dev post) |
|---|---|---|---|---|---|---|---|---|---|---|
| 19 | (the) Gnorp Apologue | 1473350 | 2023-12-14 | $6.99 | - | not read | 545.8K / $3.1M / 10.1K | 24.4h | 15.3 h / 23.3 h | unknown |
| 20 | Rusty's Retirement | 2666510 | 2024-04-26 | $6.99 | 40% | not read | 694.5K / $3.5M (base game) / 15K | 60.6h | 31.1 h / 145.2 h | unknown |
| 21 | Cookie Clicker | 1454400 | 2021-09-01 | $4.99 | - | not read | 3.3M / $9.9M / 94.9K | 223.1h | 145.6 h / 786.5 h | unknown |
| 22 | Ropuka's Idle Island | 3416070 | 2025-01-29 | $3.99 | - | not read | 152.5K / $474.2K / 4.4K | 161.6h | 165.2 h / 307.6 h | unknown |
| 23 | Sixty Four | 2659900 | 2024-03-04 | $5.99 | - | not read | 101.4K / $476.6K / 1.7K | 28.1h | 20.3 h / unknown | unknown |
| 24 | Chillquarium | 2276930 | 2023-09-06 | $5.99 | - | not read | 400.3K / $1.7M / 8.6K | 60.3h | 21.8 h / 76.7 h | 20%, 1 wk |
| 25 | The Farmer Was Replaced | 2060160 | 2025-10-10 | $9.99 | - | not read | 1.1M / $7.8M / 10.4K | 21.2h | 9.8 h / 33.2 h | 20% (1.0) |
| 26 | Cast n Chill | 3483740 | 2025-06-16 | $14.99 | - | not read | 503.6K / $5.3M / 9.1K | 24.9h | 17.6 h / 25.3 h | 20% (during Fishing Fest) |
| 27 | Chonkers | 3244210 | 2024-12-11 | $4.99 | 30% | not read | 22.9K / $88.2K / 620 | 101.2h | 82.0 h / 168.9 h | 20% |
| 28 | Desk Paws | 3586060 | 2025-06-18 | $5.99 | - | not read | 16.3K / $79.7K / 596 | 122.5h | unknown | unknown |

**D. Neighbours and upper bounds (not incremental, or much bigger)**

| # | Game | App ID | Released | US base | Discount on 27 Nov 2026 | SteamDB lowest | Gamalytic est. copies / gross rev. / reviews | Gamalytic avg playtime | Length: HLTB main / completionist (store claim) | Launch discount (dev post) |
|---|---|---|---|---|---|---|---|---|---|---|
| 29 | Stacklands | 1948280 | 2022-04-08 | $7.99 | 50% | not read | 2.5M / $11M / 30.7K | 14.2h | 6.5 h / 12.6 h (store: "5-7 hours") | unknown |
| 30 | Vampire Survivors | 1794680 | 2022-10-20 | $4.99 | - | not read | 11.9M / $39.6M / 268.5K | 38.1h | 16.4 h / 58.5 h | unknown |
| 31 | Halls of Torment | 2218750 | 2024-09-24 | $6.66 | - | not read | 1.4M / $6M / 32.3K | 29.5h | 11.5 h / 84.3 h | 25% (1.0) |
| 32 | Brotato | 1942280 | 2023-06-23 | $4.99 | - | not read | 8M / $23.2M / 123.8K | 58.6h | 5.8 h / 68.1 h | unknown |
| 33 | BORE BLASTERS | 2398170 | 2024-03-08 | $9.99 | 50% | not read | 37.8K / $275.2K / 776 | 12.5h | 3.3 h / 14.9 h | unknown |
| 34 | Dome Keeper | 1637320 | 2022-09-27 | $17.99 | 75% | not read | 1.8M / $14.9M / 23K | 29.1h | 4.8 h / 34.0 h | 10% |
| 35 | shapez | 1318690 | 2020-06-07 | $9.99 | - | not read | 1.4M / $3.5M / 16.2K | 43.9h | 26.4 h / 93.4 h | unknown |
| 36 | Unpacking | 1135690 | 2021-11-02 | $19.99 | 60% | not read | 1.9M / $21M / 41.3K | 8.5h | 3.6 h / 4.3 h | unknown |
| 37 | Placid Plastic Duck Simulator | 1999360 | 2022-07-06 | $1.99 | 50% | not read | 769.2K / $1.1M / 20.5K | 19.2h | 5.4 h / 27.9 h | unknown |
| 38 | Cats Organized Neatly | 1369340 | 2020-10-12 | $2.99 | 67% | not read | 270K / $469.9K / 4.9K | 6.0h | 2.4 h / 4.2 h | unknown |
| 39 | A Building Full of Cats | 1969080 | 2022-07-07 | $2.99 | - | not read | 112.1K / $159.5K / 4.6K | 1.9h | 0.7 h / 1.1 h | unknown |
| 40 | Cat Cafe Manager | 1354830 | 2022-04-14 | $19.99 | 70% | not read | 80.2K / $810.9K / 3.2K | 12.8h | 9.9 h / 14.2 h | unknown |
| 41 | Little Kitty, Big City | 1177980 | 2024-05-09 | $24.99 | 50% | not read | 434.1K / $7.8M / 14.2K | 11.7h | 2.7 h / 6.9 h | unknown |


"not read" in the SteamDB column means the site was blocked; see Method. "Released" is the Steam release date. Cookie Clicker, shapez, Unpacking, Cats Organized Neatly and SPACEPLAN came out before 2022. They are kept only as reference points.

### Free comparables (not counted in any price figure)

| Game | App ID | Steam release | US price | Steam reviews (positive) |
|---|---|---|---|---|
| Idle Slayer | 1353300 | 2020-12-22 | Free | 11,133 (84%) |
| Unnamed Space Idle | 2471100 | 2023-07-27 | Free | 4,690 (92%) |
| Bongo Cat | 3419430 | 2025-03-05 | Free | 117,606 (96%) |
| Cell to Singularity | 977400 | 2021-11-03 | Free | 28,935 (89%) |

These come from the `cc=us` appdetails call (no `price_overview`) and GetItems (`is_free`, `reviews.summary_filtered`).

## Median and spread of paid US prices

| Set | n | Median | Middle half (25th-75th percentile) | Range |
|---|---|---|---|---|
| A. Short incrementals (2-5 h) | 13 | **$4.99** | $2.99 - $5.99 | $1.99 - $6.99 |
| B. Mid-length incrementals (5-10 h) | 5 | $4.99 | $2.99 - $6.99 | $2.99 - $7.99 |
| C. Long incremental / idle games | 10 | $5.99 | $5.24 - $6.99 | $3.99 - $14.99 |
| A + B + C (all incremental or idle) | 28 | $5.49 | $3.74 - $6.99 | $1.99 - $14.99 |
| D. Neighbours and upper bounds | 13 | $7.99 | $4.99 - $17.99 | $1.99 - $24.99 |
| **All 41 paid games in the table** | 41 | **$5.99** | $3.99 - $6.99 | $1.99 - $24.99 |
| Wider sample: paid Incremental or Idler games, 2022-2026, 1,000+ Steam reviews | 148 | $6.99 | $4.99 - $8.99 | $0.99 - $25.99 |
| Same sample, "Incremental" among the top 5 tags | 78 | $6.99 | $4.99 - $7.99 | $1.99 - $17.99 |
| Same sample, Incremental in the top 5 tags and tagged "Short" | 10 | $4.49 | $2.99 - $6.99 | $2.99 - $6.99 |
| Same sample, by release year | 2024: 24, 2025: 51, 2026: 58 | 2024: $5.99, 2025: $5.99, 2026: $6.99 | 2026: $5.99 - $9.99 | |

How the wider sample was built: I took the first 1,500 relevance-sorted Steam search results for the Incremental tag (560542; 9,831 games in total) and for the Idler tag (615955; 7,917 games), plus their combinations with the Short and Cats tags. I kept paid games released 2022-2026 with at least 1,000 reviews, then re-checked each price with the `cc=us` appdetails call. The sample is not exhaustive and leans toward popular and recent games. The most common price points in it are $6.99 (28 games), $4.99 (21), $5.99 (15), $9.99 (15), $2.99 (14) and $7.99 (14).

## How price relates to length

- **The relationship is weak.** Across the 26 incremental or idle games with an HLTB time, the rank correlation between price and HLTB main-story hours is +0.28.
  - Main story 5 h or less (n=12): median $4.99, middle half $2.99-$5.99, top $6.99.
  - 5-10 h (n=6): median $5.99, middle half $3.49-$7.74.
  - Over 10 h (n=8): median $5.99, middle half $4.99-$6.99.
- **Long idle games stay cheap.** Cookie Clicker is $4.99 and Ropuka's Idle Island $3.99, with HLTB main stories over 100 h each. The genre's roof is about $6.99-$7.99. Only bigger hybrids go above it: The Farmer Was Replaced at $9.99, BORE BLASTERS at $9.99 and Cast n Chill at $14.99.
- **Short games are cheaper, but they have moved up.**
  - Short incrementals released in 2024 were $2.99 (Nodebuster, Digseum).
  - 2025 releases range from $1.99 to $6.99, and five of eight are $4.99 or more.
  - The three 2026 releases in group A are $5.99-$6.99 (Captain Whiskers, Meow Squad, The Last Cat in the Universe).
- **In the short group, a higher price did not cost sales** (Gamalytic estimates).
  - The four biggest earners among the 13 short incrementals are all priced $4.99 or more: Leaf it Alone ($5.99, about 822K copies, about $3.6M), Shelldiver ($4.99, 533K, $1.6M), Keep on Mining! ($4.99, 416K, $1.6M) and A Game About Feeding A Black Hole ($6.99, 285K, $1.4M).
  - Next comes Nodebuster at $2.99 (436K copies, $1.1M).
  - Some $4.99-$6.99 short games sold little: Click and Conquer 88K, Captain Whiskers 49K, The Last Cat in the Universe 27K, and Meow Squad 8.5K, which is only two months old. Price alone did not make or break these games.
- **Cat-themed games:** cat incrementals sit at $4.99-$6.99. Captain Whiskers and Meow Squad are $5.99, The Last Cat in the Universe $6.99, Chonkers $4.99 and Desk Paws $5.99. Cat puzzle games are $2.99 (Cats Organized Neatly, A Building Full of Cats). Larger cat games are the upper bound: Cat Cafe Manager $19.99 and Little Kitty, Big City $24.99. The six Cats-tagged games in the wider sample have a median of $4.99.

## Typical launch discounts

SteamDB price history could not be read, so these come from the developers' own Steam announcements at launch. 14 of the 41 games state a percentage:

- 10%: Dome Keeper; Click Mage (announced before launch)
- 15%: Keep on Mining! (1 week)
- 20%: Chillquarium (1 week), Chonkers, Scritchy Scratchy (2 weeks), The Farmer Was Replaced (1.0 launch), Cast n Chill (launched during Steam Fishing Fest)
- 25%: Halls of Torment (1.0 release), Captain Whiskers (14 days), Meow Squad (14 days)
- 30%: A Game About Feeding A Black Hole
- 40%: Click and Conquer; Space Rock Breaker ("to match the Steam winter sale")

The median is **20%**, which is also the most common value. Small short incrementals from 2025-2026 often went deeper, to 25-40%. The stated durations are one to two weeks.

On 27 Nov 2026 many comparables were on sale: Tower Wizard -33%, Space Rock Breaker -30%, Incredicer -25%, The Last Cat in the Universe -30%, Rusty's Retirement -40%, Stacklands -50%. In this genre, 25-50% is the normal depth for a later sale.

**Steam's own rule.** I read the Steamworks "Discounting" page (partner.steamgames.com/doc/marketing/discounts) on 2026-11-27:
- A launch discount must be 10-40%, run 7-14 days, and be set up before release.
- Apart from the launch discount, a game cannot be discounted for 30 days after release.
- Discounts need 30 days between them; Seasonal Sales are exempt from this gap.
- After any base-price increase, no discount is allowed for 30 days.

## Recommendation for a 2-3 hour (fast player) idle/incremental game

**US base price $4.99 to $5.99. Default to $4.99. Launch discount about 20% for 7-14 days**, which makes $3.99 at launch on a $4.99 base.

1. The closest group is short incrementals with an HLTB main story of 2-5 h. Their median is $4.99, the middle half $2.99-$5.99, and the top $6.99. The game belongs here, because a fast player finishes in 2-3 h and typical HLTB times run slower than that.
2. $2.99 was the price of the 2024 short hits. Most 2025-2026 short releases are $4.99-$6.99, and the 2026 median for the whole genre is $6.99. The best-earning short incrementals are priced $4.99-$6.99 and sold as many copies as the $2.99 ones, so $2.99 mostly gives revenue away.
3. The game has more systems than most $2.99 games: cards, five bosses, prestige, a skill tree, 9 jobs, 7 evolution stages and 23 languages. That supports $4.99, and $5.99 if the Next Fest demo shows typical players taking 4 h or more. The cat-themed incrementals cluster at $5.99.
4. Stay below $6.99. Only two short incrementals in the set charge $6.99 (both about 2 h on HLTB): one sold about 285K copies and the other about 27K (Gamalytic estimates). $6.99 is the genre median only because longer games pull it up.

## What could not be verified

- **SteamDB:** nothing was read. A scripted fetch got HTTP 403, and opening it in the browser was refused by this session's permission rules. The lowest-price column is therefore empty and launch-discount history is incomplete (27 of 41 unknown). IsThereAnyDeal also returned HTTP 403.
  - One web-search snippet quoting SteamDB says Nodebuster's lowest recorded US price was $1.94 (-35%, 26 Jun 2025). I did not open the page, so this figure is not used in the table.
- **Gamalytic:** all copies, revenue, reviews and playtime figures are third-party estimates with wide ranges. Revenue is gross, before Steam's cut, refunds and regional pricing.
- **HowLongToBeat:** the times come from the HLTB data mirrored by Augmented Steam and were not checked on HLTB itself. Player counts are unknown. Rusty's Retirement's HLTB figures look unreliable: an older forum post quoted about 4 h for one playthrough. Meow Squad and Desk Paws have no HLTB time.
- **Steam review counts** in the free-games table come from GetItems `summary_filtered`. They differ slightly from Gamalytic's review counts.
