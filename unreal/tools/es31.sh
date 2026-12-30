#!/bin/sh
# run.sh through the renderer of the telephone (Vulkan, ES3.1) on this computer. The first run compiles shaders for some minutes: LIMIT=1500
exec sh "$(dirname "$0")/run.sh" -EmTouch -vulkan -FeatureLevelES31 "-ini:Engine:[/Script/WindowsTargetPlatform.WindowsTargetSettings]:+VulkanTargetedShaderFormats=SF_VULKAN_ES31" "$@"
