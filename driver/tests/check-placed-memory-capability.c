/*
 * Legacy 0.1.1/0.1.2 diagnostic check: those builds must not advertise
 * placed-memory mapping on kbase. Use check-placed-memory-remap.c for 0.1.3.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vulkan/vulkan.h>

static int
check_vk(VkResult result, const char *operation)
{
   if (result == VK_SUCCESS)
      return 1;

   fprintf(stderr, "%s failed: VkResult %d\n", operation, result);
   return 0;
}

int
main(void)
{
   uint32_t instance_version = VK_API_VERSION_1_0;
   if (!check_vk(vkEnumerateInstanceVersion(&instance_version),
                 "vkEnumerateInstanceVersion"))
      return 1;

   if (instance_version < VK_API_VERSION_1_2) {
      fprintf(stderr, "SKIP: Vulkan 1.2 properties are unavailable\n");
      return 77;
   }

   const VkApplicationInfo app_info = {
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "ZyqDriversMali placed-memory capability test",
      .apiVersion = VK_API_VERSION_1_2,
   };
   const VkInstanceCreateInfo instance_info = {
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &app_info,
   };

   VkInstance instance;
   if (!check_vk(vkCreateInstance(&instance_info, NULL, &instance),
                 "vkCreateInstance"))
      return 1;

   uint32_t physical_device_count = 0;
   if (!check_vk(vkEnumeratePhysicalDevices(instance, &physical_device_count,
                                            NULL),
                 "vkEnumeratePhysicalDevices(count)") ||
       physical_device_count == 0) {
      fprintf(stderr, "No Vulkan physical devices found\n");
      vkDestroyInstance(instance, NULL);
      return 1;
   }

   VkPhysicalDevice *physical_devices =
      calloc(physical_device_count, sizeof(*physical_devices));
   if (!physical_devices) {
      fprintf(stderr, "Failed to allocate physical-device list\n");
      goto fail;
   }

   if (!check_vk(vkEnumeratePhysicalDevices(instance, &physical_device_count,
                                            physical_devices),
                 "vkEnumeratePhysicalDevices")) {
      free(physical_devices);
      goto fail;
   }

   for (uint32_t i = 0; i < physical_device_count; i++) {
      VkPhysicalDeviceDriverProperties driver = {
         .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES,
      };
      VkPhysicalDeviceProperties2 properties = {
         .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
         .pNext = &driver,
      };
      vkGetPhysicalDeviceProperties2(physical_devices[i], &properties);

      if (driver.driverID != VK_DRIVER_ID_MESA_PANVK ||
          !strstr(properties.properties.deviceName, "Mali-G57"))
         continue;

      uint32_t extension_count = 0;
      if (!check_vk(vkEnumerateDeviceExtensionProperties(
                       physical_devices[i], NULL, &extension_count, NULL),
                    "vkEnumerateDeviceExtensionProperties(count)")) {
         free(physical_devices);
         goto fail;
      }

      VkExtensionProperties *extensions =
         calloc(extension_count ? extension_count : 1, sizeof(*extensions));
      if (!extensions) {
         fprintf(stderr, "Failed to allocate device extension list\n");
         free(physical_devices);
         goto fail;
      }

      if (!check_vk(vkEnumerateDeviceExtensionProperties(
                       physical_devices[i], NULL, &extension_count,
                       extensions),
                    "vkEnumerateDeviceExtensionProperties")) {
         free(extensions);
         free(physical_devices);
         goto fail;
      }

      for (uint32_t j = 0; j < extension_count; j++) {
         if (strcmp(extensions[j].extensionName,
                    VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME) == 0) {
            fprintf(stderr,
                    "FAIL: PanVK Mali-G57 advertises %s on kbase\n",
                    VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME);
            free(extensions);
            free(physical_devices);
            goto fail;
         }
      }

      printf("PASS: PanVK Mali-G57 does not advertise %s\n",
             VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME);
      free(extensions);
      free(physical_devices);
      vkDestroyInstance(instance, NULL);
      return 0;
   }

   free(physical_devices);
   fprintf(stderr, "SKIP: PanVK Mali-G57 was not selected by the loader\n");
   vkDestroyInstance(instance, NULL);
   return 77;

fail:
   vkDestroyInstance(instance, NULL);
   return 1;
}
