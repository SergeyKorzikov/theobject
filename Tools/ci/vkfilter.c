// Vulkan layer for the build machine: hides VK_EXT_debug_marker of the software driver.
// UE 4.27 treats the extension as a frame debugger and names images that do not exist yet, which crashes Mesa 26.
#include <stdlib.h>
#include <string.h>
#include <vulkan/vk_layer.h>
#include <vulkan/vulkan.h>

#define OUT __attribute__((visibility("default")))
static PFN_vkGetInstanceProcAddr nextInstance;
static PFN_vkGetDeviceProcAddr nextDevice;
static VkInstance instance;

static VKAPI_ATTR VkResult VKAPI_CALL CreateInstance(const VkInstanceCreateInfo* ci, const VkAllocationCallbacks* a, VkInstance* out)
{
	VkLayerInstanceCreateInfo* l = (VkLayerInstanceCreateInfo*)ci->pNext;
	while (l && !(l->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO && l->function == VK_LAYER_LINK_INFO)) l = (VkLayerInstanceCreateInfo*)l->pNext;
	if (!l) return VK_ERROR_INITIALIZATION_FAILED;
	nextInstance = l->u.pLayerInfo->pfnNextGetInstanceProcAddr;
	l->u.pLayerInfo = l->u.pLayerInfo->pNext;
	VkResult r = ((PFN_vkCreateInstance)nextInstance(NULL, "vkCreateInstance"))(ci, a, out);
	if (r == VK_SUCCESS) instance = *out;
	return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL CreateDevice(VkPhysicalDevice pd, const VkDeviceCreateInfo* ci, const VkAllocationCallbacks* a, VkDevice* out)
{
	VkLayerDeviceCreateInfo* l = (VkLayerDeviceCreateInfo*)ci->pNext;
	while (l && !(l->sType == VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO && l->function == VK_LAYER_LINK_INFO)) l = (VkLayerDeviceCreateInfo*)l->pNext;
	if (!l) return VK_ERROR_INITIALIZATION_FAILED;
	PFN_vkGetInstanceProcAddr gi = l->u.pLayerInfo->pfnNextGetInstanceProcAddr;
	nextDevice = l->u.pLayerInfo->pfnNextGetDeviceProcAddr;
	l->u.pLayerInfo = l->u.pLayerInfo->pNext;
	return ((PFN_vkCreateDevice)gi(instance, "vkCreateDevice"))(pd, ci, a, out);
}

static VKAPI_ATTR VkResult VKAPI_CALL EnumerateDeviceExtensions(VkPhysicalDevice pd, const char* layer, uint32_t* n, VkExtensionProperties* p)
{
	PFN_vkEnumerateDeviceExtensionProperties f = (PFN_vkEnumerateDeviceExtensionProperties)nextInstance(instance, "vkEnumerateDeviceExtensionProperties");
	if (layer && !strcmp(layer, "VK_LAYER_TO_filter")) { *n = 0; return VK_SUCCESS; }
	const char* hidden = getenv("VKFILTER_HIDE") ? getenv("VKFILTER_HIDE") : "VK_EXT_debug_marker";
	uint32_t m = 0, k = 0;
	VkResult r = f(pd, layer, &m, NULL);
	if (r != VK_SUCCESS) return r;
	VkExtensionProperties* t = (VkExtensionProperties*)malloc((m + 1) * sizeof(*t));
	r = f(pd, layer, &m, t);
	for (uint32_t i = 0; i < m; ++i)
	{
		if (!strcmp(t[i].extensionName, hidden)) continue;
		if (p && k < *n) p[k] = t[i];
		++k;
	}
	free(t);
	if (p && k > *n) return VK_INCOMPLETE;
	*n = k;
	return r;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL GetDevice(VkDevice d, const char* name)
{
	if (!strcmp(name, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)GetDevice;
	return nextDevice ? nextDevice(d, name) : NULL;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL GetInstance(VkInstance i, const char* name)
{
	if (!strcmp(name, "vkGetInstanceProcAddr")) return (PFN_vkVoidFunction)GetInstance;
	if (!strcmp(name, "vkCreateInstance")) return (PFN_vkVoidFunction)CreateInstance;
	if (!strcmp(name, "vkCreateDevice")) return (PFN_vkVoidFunction)CreateDevice;
	if (!strcmp(name, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)GetDevice;
	if (!strcmp(name, "vkEnumerateDeviceExtensionProperties")) return (PFN_vkVoidFunction)EnumerateDeviceExtensions;
	return nextInstance ? nextInstance(i, name) : NULL;
}

OUT VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface* v)
{
	if (v->loaderLayerInterfaceVersion > 2) v->loaderLayerInterfaceVersion = 2;
	v->pfnGetInstanceProcAddr = GetInstance;
	v->pfnGetDeviceProcAddr = GetDevice;
	v->pfnGetPhysicalDeviceProcAddr = NULL;
	return VK_SUCCESS;
}
