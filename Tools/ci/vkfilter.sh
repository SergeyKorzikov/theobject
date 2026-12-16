#!/bin/bash
# vkfilter.sh DIR : builds the layer; afterwards VK_LAYER_PATH=DIR VK_INSTANCE_LAYERS=VK_LAYER_TO_filter
mkdir -p "$1" && gcc -O1 -shared -fPIC -fvisibility=hidden -o "$1/libvkfilter.so" "$(dirname "$0")/vkfilter.c" || exit 1
cat > "$1/vkfilter.json" <<J
{"file_format_version": "1.2.0", "layer": {"name": "VK_LAYER_TO_filter", "type": "GLOBAL", "library_path": "./libvkfilter.so", "api_version": "1.3.0", "implementation_version": "1", "description": "hides debug markers",
 "functions": {"vkNegotiateLoaderLayerInterfaceVersion": "vkNegotiateLoaderLayerInterfaceVersion"}}}
J
