/*
 * Mod Phase 018 (AGENTS.md section 1B; owner decision Q14): the mod-aware add-ons' installed view
 * (xeen/mod/addon/addon_facts.h). Linked into the game library (as src/mod/mod_rules_table.c): the shared add-on
 * code's xeen_rule_addon_* lookups read it; only the mod session's construction installs it. Read only.
 */
#include "xeen/mod/addon/addon_facts.h"
#include "xeen/mod/addon/learning_sites.h"

static const xeen_mod_addon_facts *installed;

const xeen_mod_addon_facts *xeen_mod_addon_view(void)
{
    return installed;
}
void xeen_mod_addon_install(const xeen_mod_addon_facts *facts)
{
    installed = facts;
}
void xeen_mod_addon_release(const xeen_mod_addon_facts *facts)
{
    if (installed == facts) {
        installed = NULL;
    }
}

const xeen_learning_site *xeen_rule_addon_learning_sites(unsigned mode, const xeen_learning_site *cd, size_t count_cd,
                                                         size_t *count)
{
    const xeen_mod_addon_facts *f = xeen_mod_addon_facts_of(mode);
    if (mode == XEEN_MOD_MODE_NONE) {
        *count = count_cd;
        return cd;
    }
    *count = f && f->sites ? f->site_count : 0u;
    return *count ? f->sites : NULL;
}
