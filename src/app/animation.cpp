#include "animation.hpp"

namespace bolt {

    void SpriteAnimation::step(float delta)
    {
        float total = total_duration();
        elapsed += delta;
        if (elapsed >= total)
        {
            elapsed = std::fmodf(elapsed, total);
            current_frame = 0;
            if (!(flags & AnimationLoop))
            {
                int result = flags & ~AnimationIsPlaying;
                flags = (AnimationFlags) result;
            }
        }

        if (total > 0) current_frame = float(num_frames) * (elapsed / total);
    }

    InstanceData SpriteAnimation::get_frame(vec3 position, float rotation, vec2 scale)
    {
        InstanceData data = {};
        if (!(flags & AnimationIsPlaying)) return data;
        data.x = position.x;
        data.y = position.y;
        data.z = position.z;
        data.rotation = rotation;
        data.scale = pack_scale(scale);
        data.color = 0xffffffff;
        data.sourceOffset = pack_unorm16x2(atlas.calculate_position_index(current_frame));
        data.sourceScale = pack_unorm16x2(atlas.get_element_scale());

        return data;
    }

    SpriteAnimation make_sprite_animation(TextureAtlas& atlas, int num_frames, float frame_duration, AnimationFlags flags)
    {
        SpriteAnimation animation = {};

        animation.atlas = atlas;
        animation.frame_duration = frame_duration;
        animation.num_frames = num_frames;
        animation.flags = flags;

        return animation;
    }

} // namespace