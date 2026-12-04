/*
 * Run with the ZyqDriversMali ICD selected by the target custom-driver loader.
 * Exit 77 means placed mapping is intentionally not exposed on this device.
 */
#define _GNU_SOURCE

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <vulkan/vulkan.h>

static bool
has_extension(const VkExtensionProperties *extensions, uint32_t count,
              const char *name)
{
   for (uint32_t i = 0; i < count; i++) {
      if (strcmp(extensions[i].extensionName, name) == 0)
         return true;
   }
   return false;
}

static bool
align_size(size_t value, size_t alignment, size_t *result)
{
   if (!alignment || value > SIZE_MAX - (alignment - 1))
      return false;

   *result = ((value + alignment - 1) / alignment) * alignment;
   return true;
}

static bool
check_result(VkResult result, const char *operation)
{
   if (result == VK_SUCCESS)
      return true;

   fprintf(stderr, "%s failed: VkResult %d\n", operation, result);
   return false;
}

int
main(void)
{
   VkInstance instance = VK_NULL_HANDLE;
   VkDevice device = VK_NULL_HANDLE;
   VkDeviceMemory memory = VK_NULL_HANDLE;
   void *reserved = MAP_FAILED;
   size_t reservation_size = 0;
   bool mapped = false;
   int exit_code = 1;

   const VkApplicationInfo app_info = {
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "ZyqDriversMali placed-memory remap test",
      .apiVersion = VK_API_VERSION_1_2,
   };
   const VkInstanceCreateInfo instance_info = {
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &app_info,
   };

   if (!check_result(vkCreateInstance(&instance_info, NULL, &instance),
                     "vkCreateInstance"))
      goto cleanup;

   uint32_t physical_device_count = 0;
   if (!check_result(vkEnumeratePhysicalDevices(instance,
                                                &physical_device_count, NULL),
                     "vkEnumeratePhysicalDevices(count)") ||
       physical_device_count == 0) {
      fprintf(stderr, "No Vulkan physical devices found\n");
      goto cleanup;
   }

   VkPhysicalDevice *physical_devices =
      calloc(physical_device_count, sizeof(*physical_devices));
   if (!physical_devices) {
      fprintf(stderr, "Failed to allocate physical-device list\n");
      goto cleanup;
   }

   if (!check_result(vkEnumeratePhysicalDevices(instance,
                                                &physical_device_count,
                                                physical_devices),
                     "vkEnumeratePhysicalDevices")) {
      free(physical_devices);
      goto cleanup;
   }

   VkPhysicalDevice physical_device = VK_NULL_HANDLE;
   uint32_t extension_count = 0;
   VkExtensionProperties *extensions = NULL;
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

      if (!check_result(vkEnumerateDeviceExtensionProperties(
                           physical_devices[i], NULL, &extension_count, NULL),
                        "vkEnumerateDeviceExtensionProperties(count)"))
         break;

      extensions = calloc(extension_count ? extension_count : 1,
                          sizeof(*extensions));
      if (!extensions) {
         fprintf(stderr, "Failed to allocate device extension list\n");
         break;
      }

      if (!check_result(vkEnumerateDeviceExtensionProperties(
                           physical_devices[i], NULL, &extension_count,
                           extensions),
                        "vkEnumerateDeviceExtensionProperties")) {
         free(extensions);
         extensions = NULL;
         break;
      }
      physical_device = physical_devices[i];
      break;
   }
   free(physical_devices);

   if (!physical_device) {
      fprintf(stderr, "SKIP: PanVK Mali-G57 was not selected by the loader\n");
      exit_code = 77;
      free(extensions);
      goto cleanup;
   }

   if (!has_extension(extensions, extension_count,
                      VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME)) {
      printf("SKIP: placed-memory mapping is not advertised\n");
      exit_code = 77;
      free(extensions);
      goto cleanup;
   }

   if (!has_extension(extensions, extension_count,
                      VK_KHR_MAP_MEMORY_2_EXTENSION_NAME)) {
      fprintf(stderr, "FAIL: placed-memory extension lacks map-memory2\n");
      free(extensions);
      goto cleanup;
   }
   free(extensions);

   VkPhysicalDeviceMapMemoryPlacedFeaturesEXT placed_features = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT,
   };
   VkPhysicalDeviceFeatures2 features = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
      .pNext = &placed_features,
   };
   vkGetPhysicalDeviceFeatures2(physical_device, &features);
   if (!placed_features.memoryMapPlaced ||
       !placed_features.memoryUnmapReserve) {
      fprintf(stderr, "FAIL: placed-map or unmap-reserve feature is disabled\n");
      goto cleanup;
   }

   VkPhysicalDeviceMapMemoryPlacedPropertiesEXT placed_properties = {
      .sType =
         VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_PROPERTIES_EXT,
   };
   VkPhysicalDeviceProperties2 properties = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
      .pNext = &placed_properties,
   };
   vkGetPhysicalDeviceProperties2(physical_device, &properties);

   uint32_t queue_family_count = 0;
   vkGetPhysicalDeviceQueueFamilyProperties(physical_device,
                                             &queue_family_count, NULL);
   VkQueueFamilyProperties *queue_families =
      calloc(queue_family_count ? queue_family_count : 1,
             sizeof(*queue_families));
   if (!queue_families) {
      fprintf(stderr, "Failed to allocate queue-family list\n");
      goto cleanup;
   }
   vkGetPhysicalDeviceQueueFamilyProperties(physical_device,
                                             &queue_family_count,
                                             queue_families);
   uint32_t queue_family = UINT32_MAX;
   for (uint32_t i = 0; i < queue_family_count; i++) {
      if (queue_families[i].queueCount &&
          (queue_families[i].queueFlags &
           (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT))) {
         queue_family = i;
         break;
      }
   }
   free(queue_families);
   if (queue_family == UINT32_MAX) {
      fprintf(stderr, "No graphics or compute queue found\n");
      goto cleanup;
   }

   const float queue_priority = 1.0f;
   const VkDeviceQueueCreateInfo queue_info = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = queue_family,
      .queueCount = 1,
      .pQueuePriorities = &queue_priority,
   };
   const char *device_extensions[] = {
      VK_KHR_MAP_MEMORY_2_EXTENSION_NAME,
      VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME,
   };
   placed_features.memoryMapPlaced = VK_TRUE;
   placed_features.memoryUnmapReserve = VK_TRUE;
   const VkDeviceCreateInfo device_info = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
      .pNext = &placed_features,
      .queueCreateInfoCount = 1,
      .pQueueCreateInfos = &queue_info,
      .enabledExtensionCount = 2,
      .ppEnabledExtensionNames = device_extensions,
   };
   if (!check_result(vkCreateDevice(physical_device, &device_info, NULL,
                                    &device),
                     "vkCreateDevice"))
      goto cleanup;

   PFN_vkMapMemory2KHR map_memory2 =
      (PFN_vkMapMemory2KHR)vkGetDeviceProcAddr(device, "vkMapMemory2KHR");
   PFN_vkUnmapMemory2KHR unmap_memory2 =
      (PFN_vkUnmapMemory2KHR)vkGetDeviceProcAddr(device, "vkUnmapMemory2KHR");
   if (!map_memory2 || !unmap_memory2) {
      fprintf(stderr, "Failed to load map-memory2 entry points\n");
      goto cleanup;
   }

   VkPhysicalDeviceMemoryProperties memory_properties;
   vkGetPhysicalDeviceMemoryProperties(physical_device, &memory_properties);
   uint32_t memory_type = UINT32_MAX;
   bool coherent = false;
   for (uint32_t i = 0; i < memory_properties.memoryTypeCount; i++) {
      VkMemoryPropertyFlags flags =
         memory_properties.memoryTypes[i].propertyFlags;
      if (!(flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))
         continue;
      if (memory_type == UINT32_MAX)
         memory_type = i;
      if (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) {
         memory_type = i;
         coherent = true;
         break;
      }
   }
   if (memory_type == UINT32_MAX) {
      fprintf(stderr, "No host-visible memory type found\n");
      goto cleanup;
   }

   long page_size = sysconf(_SC_PAGESIZE);
   VkDeviceSize page_alignment =
      page_size > 0 ? (VkDeviceSize)page_size : 4096;
   VkDeviceSize alignment =
      placed_properties.minPlacedMemoryMapAlignment > page_alignment
         ? placed_properties.minPlacedMemoryMapAlignment
         : page_alignment;
   if (!alignment || alignment > SIZE_MAX) {
      fprintf(stderr, "Invalid placed-memory alignment: %llu\n",
              (unsigned long long)alignment);
      goto cleanup;
   }
   size_t allocation_size;
   if (!align_size(64 * 1024, (size_t)alignment, &allocation_size) ||
       allocation_size > SIZE_MAX - (size_t)alignment) {
      fprintf(stderr, "Placed-memory allocation size overflow\n");
      goto cleanup;
   }

   const VkMemoryAllocateInfo allocation_info = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = allocation_size,
      .memoryTypeIndex = memory_type,
   };
   if (!check_result(vkAllocateMemory(device, &allocation_info, NULL, &memory),
                     "vkAllocateMemory"))
      goto cleanup;

   size_t raw_size = allocation_size + (size_t)alignment;
   void *raw_reservation =
      mmap(NULL, raw_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   if (raw_reservation == MAP_FAILED) {
      perror("mmap reservation");
      goto cleanup;
   }
   uintptr_t raw_address = (uintptr_t)raw_reservation;
   if (raw_address > UINTPTR_MAX - (uintptr_t)(alignment - 1)) {
      munmap(raw_reservation, raw_size);
      fprintf(stderr, "Placed-memory reservation address overflow\n");
      goto cleanup;
   }
   uintptr_t aligned_address =
      ((raw_address + alignment - 1) / alignment) * alignment;
   size_t prefix = aligned_address - raw_address;
   size_t suffix = raw_size - prefix - allocation_size;
   if ((prefix && munmap(raw_reservation, prefix)) ||
       (suffix && munmap((void *)(aligned_address + allocation_size), suffix))) {
      perror("munmap reservation padding");
      munmap(raw_reservation, raw_size);
      goto cleanup;
   }
   reserved = (void *)aligned_address;
   reservation_size = allocation_size;

   const uint32_t first_value = 0x5a17c0de;
   const uint32_t second_value = 0x9b31e74a;
   void *data = NULL;
   if (!check_result(vkMapMemory(device, memory, 0, allocation_size, 0, &data),
                     "vkMapMemory(initial)"))
      goto cleanup;
   memcpy(data, &first_value, sizeof(first_value));
   if (!coherent) {
      const VkMappedMemoryRange range = {
         .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
         .memory = memory,
         .offset = 0,
         .size = VK_WHOLE_SIZE,
      };
      if (!check_result(vkFlushMappedMemoryRanges(device, 1, &range),
                        "vkFlushMappedMemoryRanges(initial)")) {
         vkUnmapMemory(device, memory);
         goto cleanup;
      }
   }
   vkUnmapMemory(device, memory);

   VkMemoryMapPlacedInfoEXT placed_info = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_PLACED_INFO_EXT,
      .pPlacedAddress = reserved,
   };
   VkMemoryMapInfoKHR map_info = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR,
      .pNext = &placed_info,
      .flags = VK_MEMORY_MAP_PLACED_BIT_EXT,
      .memory = memory,
      .offset = 0,
      .size = allocation_size,
   };
   if (!check_result(map_memory2(device, &map_info, &data),
                     "vkMapMemory2KHR(placed first)"))
      goto cleanup;
   mapped = true;
   if (data != reserved) {
      fprintf(stderr, "FAIL: placed map returned %p, expected %p\n",
              data, reserved);
      goto cleanup;
   }
   if (!coherent) {
      const VkMappedMemoryRange range = {
         .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
         .memory = memory,
         .offset = 0,
         .size = VK_WHOLE_SIZE,
      };
      if (!check_result(vkInvalidateMappedMemoryRanges(device, 1, &range),
                        "vkInvalidateMappedMemoryRanges(first)"))
         goto cleanup;
   }
   uint32_t actual = 0;
   memcpy(&actual, data, sizeof(actual));
   if (actual != first_value) {
      fprintf(stderr, "FAIL: first placed map data mismatch: 0x%08x\n", actual);
      goto cleanup;
   }
   memcpy(data, &second_value, sizeof(second_value));
   if (!coherent) {
      const VkMappedMemoryRange range = {
         .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
         .memory = memory,
         .offset = 0,
         .size = VK_WHOLE_SIZE,
      };
      if (!check_result(vkFlushMappedMemoryRanges(device, 1, &range),
                        "vkFlushMappedMemoryRanges(first placed)"))
         goto cleanup;
   }

   VkMemoryUnmapInfoKHR unmap_info = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR,
      .flags = VK_MEMORY_UNMAP_RESERVE_BIT_EXT,
      .memory = memory,
   };
   if (!check_result(unmap_memory2(device, &unmap_info),
                     "vkUnmapMemory2KHR(reserve first)"))
      goto cleanup;
   mapped = false;

   if (!check_result(map_memory2(device, &map_info, &data),
                     "vkMapMemory2KHR(placed remap)"))
      goto cleanup;
   mapped = true;
   if (data != reserved) {
      fprintf(stderr, "FAIL: placed remap returned %p, expected %p\n",
              data, reserved);
      goto cleanup;
   }
   if (!coherent) {
      const VkMappedMemoryRange range = {
         .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
         .memory = memory,
         .offset = 0,
         .size = VK_WHOLE_SIZE,
      };
      if (!check_result(vkInvalidateMappedMemoryRanges(device, 1, &range),
                        "vkInvalidateMappedMemoryRanges(remap)"))
         goto cleanup;
   }
   actual = 0;
   memcpy(&actual, data, sizeof(actual));
   if (actual != second_value) {
      fprintf(stderr, "FAIL: remapped data mismatch: 0x%08x\n", actual);
      goto cleanup;
   }

   unmap_info.flags = VK_MEMORY_UNMAP_RESERVE_BIT_EXT;
   if (!check_result(unmap_memory2(device, &unmap_info),
                     "vkUnmapMemory2KHR(reserve remap)"))
      goto cleanup;
   mapped = false;
   printf("PASS: placed map, reserve-unmap, and exact-address data-preserving remap\n");
   exit_code = 0;

cleanup:
   if (mapped && device && memory) {
      VkMemoryUnmapInfoKHR unmap_info = {
         .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR,
         .memory = memory,
      };
      PFN_vkUnmapMemory2KHR unmap_memory2 =
         (PFN_vkUnmapMemory2KHR)vkGetDeviceProcAddr(device, "vkUnmapMemory2KHR");
      if (unmap_memory2)
         unmap_memory2(device, &unmap_info);
   }
   if (reserved != MAP_FAILED)
      munmap(reserved, reservation_size);
   if (memory && device)
      vkFreeMemory(device, memory, NULL);
   if (device)
      vkDestroyDevice(device, NULL);
   if (instance)
      vkDestroyInstance(instance, NULL);
   return exit_code;
}
