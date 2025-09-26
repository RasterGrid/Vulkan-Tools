#include <vulkan/vulkan.h>

#include <stdbool.h> // _Bool, true/false
#include <string.h>  // strstr
#include <stdio.h>   // printf
#include <stdlib.h>  // malloc
#include <stdint.h>  // UINTMAX_MAX
#include <math.h>    // pow
#include <time.h>    // timespec


VkResult checkVkRes(VkResult res, const char* name)
{
    if (res != VK_SUCCESS)
    {
        printf("ERROR: %s (%i)\n", name, res);
        fflush(stdout);
    }
    return res;
}

#define VKCHECK(func, label)                       \
    do                                             \
    {                                              \
        if (checkVkRes(func, #func) != VK_SUCCESS) \
            goto label;                            \
    } while (0)


int main(int argc, char *argv[])
{
    uint32_t inst_ext_count = 0;
    _Bool inst_supp_portability_khr = false;
    VKCHECK(vkEnumerateInstanceExtensionProperties(NULL, &inst_ext_count, NULL), end_);
    VkExtensionProperties* inst_exts = NULL;
    if (inst_ext_count != 0)
    {
        inst_exts = malloc(inst_ext_count * sizeof(VkExtensionProperties));
        VKCHECK(vkEnumerateInstanceExtensionProperties(NULL, &inst_ext_count, inst_exts), inst_exts_);
    }
    const char* portability_khr_str = "VK_KHR_portability_enumeration";
    for (uint32_t i = 0 ; i < inst_ext_count; ++i)
    {
        if (strstr(inst_exts[i].extensionName, portability_khr_str) != NULL)
            inst_supp_portability_khr = true;
    }

    VkApplicationInfo app_info = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = NULL,
        .pApplicationName = "Vulkan-C-SAXPY",
        .applicationVersion = VK_MAKE_VERSION(0,1,1),
        .pEngineName = NULL,
        .engineVersion = 0,
        .apiVersion = VK_MAKE_VERSION(1,2,0)
    };
    VkInstanceCreateInfo inst_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = NULL,
        .flags = inst_supp_portability_khr ? VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR : 0,
        .pApplicationInfo = &app_info,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = NULL,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = &portability_khr_str};
    VkInstance instance;
    VKCHECK(vkCreateInstance(&inst_info, NULL, &instance), inst_exts_);

    uint32_t phys_dev_count;
    VKCHECK(vkEnumeratePhysicalDevices(instance, &phys_dev_count, NULL), instance_);
    if (phys_dev_count == 0)
    {
        printf("No Vulkan devices found.\n");
        exit( -1 );
    }

    VkPhysicalDevice* phys_devs = malloc(phys_dev_count * sizeof(VkPhysicalDevice));
    VKCHECK(vkEnumeratePhysicalDevices(instance, &phys_dev_count, phys_devs), phys_devs_);

    VkPhysicalDevice phys_dev = phys_devs[argc > 1 ? atoi(argv[1]) : 0];
    VkPhysicalDeviceProperties phys_props;
    vkGetPhysicalDeviceProperties(phys_dev, &phys_props);

    printf("Selected device: %s\n\n", phys_props.deviceName);
    fflush(NULL);

    uint32_t dev_ext_count = 0;
    _Bool dev_supp_synchronization2_khr = false;
    VKCHECK(vkEnumerateDeviceExtensionProperties(phys_dev, NULL, &dev_ext_count, NULL), phys_devs_);
    VkExtensionProperties* dev_exts = NULL;
    if (dev_ext_count != 0)
    {
        dev_exts = malloc(dev_ext_count * sizeof(VkExtensionProperties));
        VKCHECK(vkEnumerateDeviceExtensionProperties(phys_dev, NULL, &dev_ext_count, dev_exts), dev_exts_);
    }
    const char* synchronization2_khr_str = "VK_KHR_synchronization2";
    for (uint32_t i = 0 ; i < dev_ext_count; ++i)
    {
        if (strstr(dev_exts[i].extensionName, synchronization2_khr_str) != NULL)
            dev_supp_synchronization2_khr = true;
    }
    if (!dev_supp_synchronization2_khr)
    {
        printf("Selected device does not support %s.", synchronization2_khr_str);
        goto dev_exts_;
    }

    uint32_t queue_fam_prop_count;
    vkGetPhysicalDeviceQueueFamilyProperties(phys_dev, &queue_fam_prop_count, NULL);
    VkQueueFamilyProperties* queue_fam_props = malloc(queue_fam_prop_count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(phys_dev, &queue_fam_prop_count, queue_fam_props);

    uint32_t queue_fam = UINT32_MAX;
    for (uint32_t i = 0; i < queue_fam_prop_count; ++i)
    {
        if (queue_fam_props[i].queueFlags & VK_QUEUE_COMPUTE_BIT)
        {
            queue_fam = i;
            break;
        }
    }

    float queue_prio = 0.5f;
    VkDeviceQueueCreateInfo queue_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .queueFamilyIndex = queue_fam,
        .queueCount = 1,
        .pQueuePriorities = &queue_prio
    };
    VkPhysicalDevicePipelinePropertiesFeaturesEXT pipeline_props_feature = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROPERTIES_FEATURES_EXT,
        .pNext = NULL,
        .pipelinePropertiesIdentifier = VK_TRUE
    };
    VkPhysicalDeviceSynchronization2FeaturesKHR sync_feature = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES,
        .pNext = &pipeline_props_feature,
        .synchronization2 = VK_TRUE
    };
    VkDeviceCreateInfo dev_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &sync_feature,
        .flags = 0,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = NULL,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = &synchronization2_khr_str,
        .pEnabledFeatures = NULL
    };

    VkDevice device;
    VKCHECK(vkCreateDevice(phys_dev, &dev_info, NULL, &device), queue_fam_props_);
    PFN_vkCmdPipelineBarrier2KHR vkCmdPipelineBarrier2KHR = (PFN_vkCmdPipelineBarrier2KHR)vkGetDeviceProcAddr(device, "vkCmdPipelineBarrier2KHR");

    const uint32_t cs_code[] = {
#include "saxpy.comp.inc"
    };

    VkShaderModuleCreateInfo shader_module_info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .codeSize = sizeof(cs_code),
        .pCode = cs_code
    };
    VkShaderModule shader_module;
    VKCHECK(vkCreateShaderModule(device, &shader_module_info, NULL, &shader_module), device_);

    VkQueue queue;
    vkGetDeviceQueue(device, queue_fam, 0, &queue);

    const size_t length = (size_t)(pow(2u, 24u)); // 64M, cast denotes floating-to-integral conversion,
                                                  // promises no data is lost, silences compiler warning

    VkBufferCreateInfo buf_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .size = length * sizeof(float),
        .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 1,
        .pQueueFamilyIndices = &queue_fam
    };
    VkBuffer buf_x, buf_y;
    VKCHECK(vkCreateBuffer(device, &buf_info, NULL, &buf_x), shader_module_);
    VKCHECK(vkCreateBuffer(device, &buf_info, NULL, &buf_y), buf_x_);

    VkBufferMemoryRequirementsInfo2 buf_x_reqs = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2,
        .pNext = NULL,
        .buffer = buf_x
    };
    VkBufferMemoryRequirementsInfo2 buf_y_reqs = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2,
        .pNext = NULL,
        .buffer = buf_y
    };
    VkMemoryRequirements2 mem_x_reqs = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
        .pNext = NULL,
    };
    VkMemoryRequirements2 mem_y_reqs = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
        .pNext = NULL,
    };
    vkGetBufferMemoryRequirements2(device, &buf_x_reqs, &mem_x_reqs);
    vkGetBufferMemoryRequirements2(device, &buf_y_reqs, &mem_y_reqs);

    VkPhysicalDeviceMemoryProperties2 phys_dev_mem_props = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2
    };
    vkGetPhysicalDeviceMemoryProperties2(phys_dev, &phys_dev_mem_props);

    uint32_t mem_type_index = UINT32_MAX;
    for (uint32_t i = 0 ; i < phys_dev_mem_props.memoryProperties.memoryTypeCount; ++i)
    {
        VkMemoryType type = phys_dev_mem_props.memoryProperties.memoryTypes[i];
        VkMemoryHeap heap = phys_dev_mem_props.memoryProperties.memoryHeaps[type.heapIndex];
        _Bool compatible = 
            type.propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT &&
            type.propertyFlags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT &&
            mem_x_reqs.memoryRequirements.memoryTypeBits & (1 << i) &&
            mem_y_reqs.memoryRequirements.memoryTypeBits & (1 << i) &&
            heap.size > ( // TODO: alignment?
                mem_x_reqs.memoryRequirements.size +
                mem_y_reqs.memoryRequirements.size
            );

        if (compatible)
        {
            mem_type_index = i;
            break;
        }
    }

    printf("Generating input for vector op... ");
    fflush(NULL);

    VkMemoryAllocateInfo alloc_x_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = NULL,
        .allocationSize = mem_x_reqs.memoryRequirements.size,
        .memoryTypeIndex = mem_type_index
    };
    VkMemoryAllocateInfo alloc_y_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = NULL,
        .allocationSize = mem_y_reqs.memoryRequirements.size,
        .memoryTypeIndex = mem_type_index
    };
    VkDeviceMemory mem_x, mem_y;
    VKCHECK(vkAllocateMemory(device, &alloc_x_info, NULL, &mem_x), buf_y_);
    VKCHECK(vkAllocateMemory(device, &alloc_y_info, NULL, &mem_y), mem_x_);

    float* seq_ref = malloc(length * sizeof(float));
    float* x = malloc(length * sizeof(float));
    float* y = malloc(length * sizeof(float));
    for (VkDeviceSize i = 0 ; i < length; ++i) x[i] = (float)i;
    for (VkDeviceSize i = 0 ; i < length; ++i) y[i] = (float)i;

    float* map_x; float* map_y;
    VKCHECK(vkMapMemory(device, mem_x, 0, length * sizeof(float), 0, (void**)&map_x), mem_y_);
    VKCHECK(vkMapMemory(device, mem_y, 0, length * sizeof(float), 0, (void**)&map_y), mem_y_);
    for (VkDeviceSize i = 0 ; i < length; ++i) map_x[i] = (float)i;
    for (VkDeviceSize i = 0 ; i < length; ++i) map_y[i] = (float)i;

    VkMappedMemoryRange map_ranges[2] = {{
        .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
        .pNext = NULL,
        .memory = mem_x,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    },{
        .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
        .pNext = NULL,
        .memory = mem_y,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    }};
    VKCHECK(vkFlushMappedMemoryRanges(device, 2, map_ranges), mem_y_);

    float a = (float)argc;
    printf("done.\n");
    fflush(NULL);

    VkCommandPoolCreateInfo cmd_pool_info = {
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        NULL,
        0,
        queue_fam
    };

    VkBindBufferMemoryInfo buf_mem_bind_infos[2] = {{
        .sType = VK_STRUCTURE_TYPE_BIND_BUFFER_MEMORY_INFO,
        .pNext = NULL,
        .buffer = buf_x,
        .memory = mem_x,
        .memoryOffset = 0
    },{
        .sType = VK_STRUCTURE_TYPE_BIND_BUFFER_MEMORY_INFO,
        .pNext = NULL,
        .buffer = buf_y,
        .memory = mem_y,
        .memoryOffset = 0
    }};
    VKCHECK(vkBindBufferMemory2(device, 2, buf_mem_bind_infos), mem_y_);

    VkDescriptorSetLayoutBinding buf_ds_layout_binds[2] = {{
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        NULL
    },{
        .binding = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        NULL
    }};
    VkDescriptorSetLayoutCreateInfo buf_ds_layout_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .bindingCount = 2,
        .pBindings = buf_ds_layout_binds
    };
    VkDescriptorSetLayout buf_ds_layout;
    VKCHECK(vkCreateDescriptorSetLayout(device, &buf_ds_layout_info, NULL, &buf_ds_layout), mem_y_);

    VkPushConstantRange push_const_range = {
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset = 0,
        .size = sizeof(float)
    };
    VkPipelineLayoutCreateInfo pipeline_layout_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .setLayoutCount = 1,
        .pSetLayouts = &buf_ds_layout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &push_const_range
    };
    VkPipelineLayout pipeline_layout;
    VKCHECK(vkCreatePipelineLayout(device, &pipeline_layout_info, NULL, &pipeline_layout), buf_ds_layout_);
    VkPipelineCacheCreateInfo pipeline_cache_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,//VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT,
        .initialDataSize = 0,
        .pInitialData = NULL
    };
    VkPipelineCache pipeline_cache;
    VKCHECK(vkCreatePipelineCache(device, &pipeline_cache_info, NULL, &pipeline_cache), pipeline_layout_);

    VkPipelineShaderStageCreateInfo pipeline_stage_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .stage = VK_SHADER_STAGE_COMPUTE_BIT,
        .module = shader_module,
        .pName = "main",
        .pSpecializationInfo = NULL
    };
    VkComputePipelineCreateInfo pipeline_info = {
        .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .stage = pipeline_stage_info,
        .layout = pipeline_layout,
        .basePipelineHandle = VK_NULL_HANDLE,
        .basePipelineIndex = -1
    };
    VkPipeline pipeline;
    VKCHECK(vkCreateComputePipelines(device, pipeline_cache, 1, &pipeline_info, NULL, &pipeline), pipeline_cache_);

    VkDescriptorPoolSize desc_pool_size = {
        .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 2
    };
    VkDescriptorPoolCreateInfo desc_pool_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .maxSets = 1,
        .poolSizeCount = 1,
        .pPoolSizes = &desc_pool_size
    };
    VkDescriptorPool desc_pool;
    VKCHECK(vkCreateDescriptorPool(device, &desc_pool_info, NULL, &desc_pool), pipeline_);

    VkDescriptorSetAllocateInfo ds_alloc_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext = NULL,
        .descriptorPool = desc_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &buf_ds_layout
    };
    VkDescriptorSet desc_set;
    VKCHECK(vkAllocateDescriptorSets(device, &ds_alloc_info, &desc_set), desc_pool_);
    VkDescriptorBufferInfo desc_buf_x_info = {
        .buffer = buf_x,
        .offset = 0,
        .range = VK_WHOLE_SIZE //length * sizeof(float)
    };
    VkDescriptorBufferInfo desc_buf_y_info = {
        .buffer = buf_y,
        .offset = 0,
        .range = VK_WHOLE_SIZE //length * sizeof(float)
    };
    VkWriteDescriptorSet write_desc_sets[2] = {{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = NULL,
        .dstSet = desc_set,
        .dstBinding = 0,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .pImageInfo = NULL,
        .pBufferInfo = &desc_buf_x_info,
        .pTexelBufferView = NULL
    },{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = NULL,
        .dstSet = desc_set,
        .dstBinding = 1,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .pImageInfo = NULL,
        .pBufferInfo = &desc_buf_y_info,
        .pTexelBufferView = NULL
    }};
    vkUpdateDescriptorSets(device, 2, write_desc_sets, 0, NULL);

    VkCommandPool cmd_pool;
    VKCHECK(vkCreateCommandPool(device, &cmd_pool_info, NULL, &cmd_pool), desc_pool_);

    VkCommandBufferAllocateInfo cmd_buf_info = {
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        NULL,
        cmd_pool,
        VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        1
    };

    VkCommandBuffer cmd_buf;
    VKCHECK(vkAllocateCommandBuffers(device, &cmd_buf_info, &cmd_buf), cmd_pool_);

    VkCommandBufferBeginInfo cmd_buf_begin_info = {
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        NULL,
        VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        NULL
    };

    VkBufferMemoryBarrier2KHR buf_in_barriers[2] = {{
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR,
        .srcStageMask = VK_PIPELINE_STAGE_2_HOST_BIT,
        .srcAccessMask = VK_ACCESS_2_HOST_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        .dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, // no ownership transfer
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = buf_x,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    },{
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR,
        .srcStageMask = VK_PIPELINE_STAGE_2_HOST_BIT,
        .srcAccessMask = VK_ACCESS_2_HOST_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        .dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, // no ownership transfer
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = buf_y,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    }};
    VkDependencyInfoKHR dep_in_info = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO_KHR,
        .pNext = NULL,
        .dependencyFlags = 0,
        .memoryBarrierCount = 0,
        .pMemoryBarriers = NULL,
        .bufferMemoryBarrierCount = 2,
        .pBufferMemoryBarriers = buf_in_barriers,
        .imageMemoryBarrierCount = 0,
        .pImageMemoryBarriers = NULL
    };
    VkBufferMemoryBarrier2KHR buf_out_barriers = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR,
        .srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        .srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT,
        .dstAccessMask = VK_ACCESS_2_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, // no ownership transfer
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = buf_y,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    };
    VkDependencyInfoKHR dep_out_info = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO_KHR,
        .pNext = NULL,
        .dependencyFlags = 0,
        .memoryBarrierCount = 0,
        .pMemoryBarriers = NULL,
        .bufferMemoryBarrierCount = 1,
        .pBufferMemoryBarriers = &buf_out_barriers,
        .imageMemoryBarrierCount = 0,
        .pImageMemoryBarriers = NULL
    };
    uint32_t num_groups = (uint32_t)length / 256;
    VKCHECK(vkBeginCommandBuffer(cmd_buf, &cmd_buf_begin_info), cmd_pool_);
    {
        vkCmdPipelineBarrier2KHR(cmd_buf, &dep_in_info);
        vkCmdBindPipeline(cmd_buf, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdPushConstants(cmd_buf, pipeline_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(float), &a);
        vkCmdBindDescriptorSets(cmd_buf, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_layout, 0, 1, &desc_set, 0, NULL);
        vkCmdDispatch(cmd_buf, num_groups, 1, 1);
        vkCmdPipelineBarrier2KHR(cmd_buf, &dep_out_info);
    }
    VKCHECK(vkEndCommandBuffer(cmd_buf), cmd_pool_);

    VkFenceCreateInfo fence_info = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0
    };
    VkFence fence;
    VKCHECK(vkCreateFence(device, &fence_info, NULL, &fence), cmd_pool_);

    struct timespec seq_start, seq_end, dev_start, dev_end;

    printf("Executing sequentially on host... ");
    fflush(NULL);
    timespec_get(&seq_start, TIME_UTC);
    for (int i = 0; i < (int)length; ++i)
        y[i] = fmaf(a, x[i], y[i]);
    timespec_get(&seq_end, TIME_UTC);
    printf("done.\n");
    fflush(NULL);

    for (int i = 0; i < (int)length; ++i)
    {
        seq_ref[i] = y[i];
        y[i] = (float)i; // Reset output
    }

    timespec_get(&dev_start, TIME_UTC);
    VkSubmitInfo submit_info = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = NULL,
        .waitSemaphoreCount = 0,
        .pWaitSemaphores = NULL,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmd_buf,
        .signalSemaphoreCount = 0,
        .pSignalSemaphores = NULL
    };
    VKCHECK(vkQueueSubmit(queue, 1, &submit_info, fence), fence_);

    VKCHECK(vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX), fence_);
    timespec_get(&dev_end, TIME_UTC);

    VKCHECK(vkInvalidateMappedMemoryRanges(device, 2, map_ranges), fence_);
    for (VkDeviceSize i = 0 ; i < length; ++i)
        if (fabs(seq_ref[i] - map_y[i]) > 1e-3f)
        {
            printf("Host reference and device result mismatch at index %zu.\n", i);
            printf("Reference = %f\tResult = %f\n", seq_ref[i], map_y[i]);
            fflush(NULL);
            goto fence_;
        }
    vkUnmapMemory(device, mem_x);
    vkUnmapMemory(device, mem_y);

    long long seq_ms = (seq_end.tv_sec - seq_start.tv_sec) * 1000 + (seq_end.tv_nsec - seq_start.tv_nsec) / 1000000;
    long long dev_ms = (dev_end.tv_sec - dev_start.tv_sec) * 1000 + (dev_end.tv_nsec - dev_start.tv_nsec) / 1000000;
    printf("Serial host execution took: %lldms.\n", seq_ms);
    printf("Device execution seen by host: %lldms.\n", dev_ms);

fence_:
    vkDestroyFence(device, fence, NULL);
cmd_pool_:
    vkDestroyCommandPool(device, cmd_pool, NULL);
desc_pool_:
    vkDestroyDescriptorPool(device, desc_pool, NULL);
pipeline_:
    vkDestroyPipeline(device, pipeline, NULL);
pipeline_cache_:
    vkDestroyPipelineCache(device, pipeline_cache, NULL);
pipeline_layout_:
    vkDestroyPipelineLayout(device, pipeline_layout, NULL);
buf_ds_layout_:
    vkDestroyDescriptorSetLayout(device, buf_ds_layout, NULL);
mem_y_:
    free(y);
    free(x);
    free(seq_ref);
    vkFreeMemory(device, mem_y, NULL);
mem_x_:
    vkFreeMemory(device, mem_x, NULL);
buf_y_:
    vkDestroyBuffer(device, buf_y, NULL);
buf_x_:
    vkDestroyBuffer(device, buf_x, NULL);
shader_module_:
    vkDestroyShaderModule(device, shader_module, NULL);
device_:
    vkDestroyDevice(device, NULL);
queue_fam_props_:
    free(queue_fam_props);
dev_exts_:
    free(dev_exts);
phys_devs_:
    free(phys_devs);
instance_:
    vkDestroyInstance(instance, NULL);
inst_exts_:
    free(inst_exts);
end_:
    return 0;
}
