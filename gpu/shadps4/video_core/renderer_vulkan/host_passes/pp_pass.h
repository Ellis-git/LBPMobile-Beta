//  SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
//  SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "video_core/renderer_vulkan/vk_common.h"

#include <unordered_map>

namespace Vulkan {
class Frame;
}

namespace Vulkan::HostPasses {

class PostProcessingPass {
public:
    struct Settings {
        float gamma = 1.0f;
        u32 hdr = 0;
        u32 srgb_input = 0;
        u32 sdr_on_hdr = 0; // bbport: SDR swapchain on a display Windows runs in HDR
    };

    void Create(vk::Device device, vk::Format surface_format, u32 descriptor_set_count,
                bool use_push_descriptors);

    void Render(vk::CommandBuffer cmdbuf, vk::ImageView input, vk::Extent2D input_size,
                Frame& output, Settings settings);

private:
    vk::UniquePipeline pipeline{};
    vk::UniquePipelineLayout pipeline_layout{};
    vk::UniqueDescriptorSetLayout desc_set_layout{};
    vk::UniqueSampler sampler{};
    vk::UniqueDescriptorPool descriptor_pool{};
    std::unordered_map<const Frame*, vk::DescriptorSet> descriptor_sets;
    vk::Device device{};
    bool use_push_descriptors{};
};

} // namespace Vulkan::HostPasses
