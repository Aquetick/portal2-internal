#include "misc.hpp"

#include "hack/cfg/opts.hpp"

namespace hack::features::misc {
    void apply_acceleration(const std::optional<float>& new_value) {
        if (new_value.has_value())
            opts::airacceleration_value = *new_value;

        if (!portal::cvar)
            return;

        static auto sv_paintairacceleration = portal::cvar->find_convar("sv_paintairacceleration");
        if (!sv_paintairacceleration)
            return;

        sv_paintairacceleration->m_float_value = opts::airacceleration_value;
    }
} // namespace hack::features::misc
