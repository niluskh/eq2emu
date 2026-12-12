# File: `Rules.h`

## Mob coin amounts

Set `R_Loot` / `MobCoinAmountMultiplier` in the active **global** World
ruleset. The default `1.0` keeps the rolled amount. Use `2.0` to double
it or `0` to suppress generated mob coins. Use a plain decimal from 0
through 100 with up to four fractional digits. Invalid or out-of-range
values fall back to `1.0`.

Each successful loot-table coin roll is scaled once before sharing.
Round to the nearest copper, with halves rounded up. For example, 3
copper at `1.5` yields 5. The combined mob balance saturates at
4,294,967,295 copper. Drop chance, item selection, scripted additions,
quest rewards, vendors and the group split rules are unchanged.

Use the active `rulesets.ruleset_id` selected by the `default_ruleset_id`
variable. Record any existing [ruleset_details](../database/world/ruleset_details.md)
row for this category and type before setting its `rule_value`. Apply
with an authorized `/reload rules` during a quiet period (all rules,
including peers), or restart World. Check new spawns. To undo, restore
the previous row or remove only the override you added, then reload.

## Classes

- `Rule`
- `RuleSet`
- `RuleManager`

## Functions

- `void SetValue(const char *value) {strncpy(this->value, value, sizeof(this->value));}`
- `int32 GetCategory() {return category;}`
- `int32 GetType() {return type;}`
- `int8 GetInt8() {return (int8)atoul(value);}`
- `int16 GetInt16() {return (int16)atoul(value);}`
- `int32 GetInt32() {return (int32)atoul(value);}`
- `int64 GetInt64() {return (int64)atoi64(value);}`
- `sint8 GetSInt8() {return (sint8)atoi(value);}`
- `sint16 GetSInt16() {return (sint16)atoi(value);}`
- `sint32 GetSInt32() {return (sint32)atoi(value);}`
- `sint64 GetSInt64() {return (sint64)atoi64(value);}`
- `bool GetBool() {return atoul(value) > 0 ? true : false;}`
- `float GetFloat() {return atof(value);}`
- `char GetChar() {return value[0];}`
- `void CopyRulesInto(RuleSet *in_rule_set);`
- `void SetID(int32 id) {this->id = id;}`
- `void SetName(const char *name) {strncpy(this->name, name, sizeof(this->name));}`
- `int32 GetID() {return id;}`
- `void AddRule(Rule *rule);`
- `void ClearRules();`
- `void Init();`
- `void Flush(bool reinit=false);`
- `void LoadCodedDefaultsIntoRuleSet(RuleSet *rule_set);`
- `bool AddRuleSet(RuleSet *rule_set);`
- `int32 GetNumRuleSets();`
- `void ClearRuleSets();`
- `bool SetGlobalRuleSet(int32 rule_set_id);`
- `bool SetZoneRuleSet(int32 zone_id, int32 rule_set_id);`
- `void ClearZoneRuleSets();`

## Notable Comments

- /*
- */
- /* CLIENT */
- /* FACTION */
- /* GUILD */
- /* PLAYER */
- /* PVP */
- /* COMBAT */
- /* SPAWN */
- //SpeedRatio,

## Ordinary item drops for playtests

These global `R_Loot` rules apply to newly generated NPC loot. Use scalar
factors such as `2.0` for twice the original value. All three default to
`1.0`. Use a plain decimal with no spaces. Finite values above 100 are
capped at 100. Negative, malformed, non-finite and out-of-range numeric
inputs fall back to 1.0.

| Rule type | Effect |
| --- | --- |
| `ItemDropChanceMultiplier` | Multiply each ordinary table attempt's chance, up to 100%. A 30% chance becomes 60% at 2.0. A 100% chance gains no extra attempts. Zero suppresses ordinary rolls. |
| `LegendaryWeightMultiplier` | Multiply the relative weight of eligible non-body Legendary items (tier 7). |
| `FabledWeightMultiplier` | Multiply the relative weight of eligible non-body Fabled items (tier 9). |

### Apply and reverse a change

1. In the World database, find `variables.variable_name = 'default_ruleset_id'`.
   Match its value to an active `rulesets.ruleset_id`. Stop if no active
   set matches. These controls read the global set, regardless of zone.
2. Record the original rows, including which ones are absent. In
   [ruleset_details](../database/world/ruleset_details.md), set the matching
   `ruleset_id`, `rule_category` = `R_Loot`, exact `rule_type` above and
   `rule_value` such as `2.0`. Add a row only when that key is absent.
3. On a build with these rules, use `/reload rules` with the required
   admin status during a quiet period. This reloads **all** rules and
   forwards the request to peers. A planned World restart also loads them.
   Check fresh spawns. Existing loot is not rerolled.
4. To undo, restore the original rows and remove only overrides added
   for this test, then reload again. Setting all three to `1.0` restores
   the original roll path, including its shuffle and random draws.

### Interpreting results

The table gate runs before item selection. With scaling active, a disabled
table stays disabled. The attempt and award limit is `maxlootitems`.
The original denominator is the sum of positive row weights capped at 100.
Divide the original eligible weight by that denominator, up to 100%, to
find the share of the draw available to items. Quest-only, missing and
already awarded items cannot win. Any remaining no-award share stays empty.
Within the available share, divide each adjusted weight by the adjusted
eligible total. A zero factor excludes that tier. An empty adjusted pool
awards nothing. If no eligible weight changes, ordinary selection retains
the original weighting.

For example, 60 ordinary, 20 Legendary and 20 quest-only give a 20%
no-award interval at spawn. Doubling Legendary yields 48% ordinary,
32% Legendary and the same 20% without an award.

With no excluded rows, weights 80 common, 10 Legendary and 10 Fabled become 80, 20
and 10 with Legendary set to 2.0. The Legendary share is 20/110, about
18.2%. Doubling one weight cannot double every award rate. A single
eligible item still gets the entire available share with positive weight.
Mythical and body items receive no rarity factor. Their relative shares
can change when competing weights change.

Existing source and Lua filters, gray exclusions, quest awards at death,
direct scripted awards, coin rules and group distribution remain in place.
Chest appearance follows the highest eligible non-body item actually
awarded. Changing a weight does not directly select a chest.
