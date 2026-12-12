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
