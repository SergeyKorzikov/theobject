#!/bin/bash
# Which call of the software Vulkan driver fails inside the engine?
(sudo apt-get update -q && sudo apt-get install -y -q mesa-vulkan-drivers vulkan-tools libvulkan1 debuginfod elfutils) 2>&1 | tail -2
ls /opt/google/chrome/*swiftshader* 2>/dev/null; google-chrome --version 2>/dev/null
L=/usr/lib/x86_64-linux-gnu/libvulkan_lvp.so; V=$(readlink -f /usr/lib/x86_64-linux-gnu/libvulkan.so.1)
sha256sum $L $V; dpkg -l | grep -E 'mesa-vulkan|libvulkan1' | awk '{print $2,$3}'
export DEBUGINFOD_URLS=https://debuginfod.ubuntu.com
for f in $L $V; do D=$(timeout 200 debuginfod-find debuginfo $f 2>&1 | tail -1); echo "$f -> $D"; [ -f "$D" ] && { case $f in *lvp*) A="0x73bb9 0x73a53";; *) A="0x1be92 0x1c2c0";; esac; eu-addr2line -f -i -C -e $f --debuginfo-path=$(dirname $D) $A 2>/dev/null || addr2line -f -i -C -e $D $A; addr2line -f -i -C -e $D $A; }; done
nm -D --defined-only $V | sort | awk '{print $1,$3}' | awk '{a=strtonum("0x"$1); if (a<=0x1be92) p=$0; else if (!d) {print "before 0x1be92:",p; d=1}}'
objdump -d --start-address=0x73a00 --stop-address=0x73bf0 $L | tail -n +8 | cut -f3 | tail -120
Tools/ci/fetch_engine.sh /tmp/ue --wildcards '*Runtime/VulkanRHI/Private/VulkanTexture.cpp' 2>&1 | tail -3
F=$(find /tmp/ue -name VulkanTexture.cpp | head -1); grep -n 'vkGetPhysicalDevice\|ImageFormatProperties' $F; sed -n 395,470p $F
