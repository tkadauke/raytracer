#include "render/VulkanGpuDiffusePathFrontierCompactionBackend.h"

#include "render/TimingHelpers.h"

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
#include "render/VulkanDiffusePathFrontierCompaction.generated.h"

#include "CountArithmetic.h"
#include "VulkanComputeHelper.h"

#include <vulkan/vulkan.h>
#endif

#include <chrono>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace render {
  namespace {
    static_assert(sizeof(GpuIntersectionRay) == 64);
    static_assert(alignof(GpuIntersectionRay) == 16);
    static_assert(sizeof(GpuDiffusePathStateRecord) == 160);
    static_assert(alignof(GpuDiffusePathStateRecord) == 16);

    void validateRetainedPathIndices(std::size_t inputPathCount,
                                     const std::vector<std::uint32_t>& retainedPathIndices) {
      std::uint32_t previous = 0;
      bool hasPrevious = false;
      for (const std::uint32_t index : retainedPathIndices) {
        if (index >= inputPathCount) {
          throw std::out_of_range(
            "Vulkan diffuse frontier compaction retained path index is out of range");
        }
        if (hasPrevious && index <= previous) {
          throw std::invalid_argument(
            "Vulkan diffuse frontier compaction retained path indices must be strictly increasing");
        }
        previous = index;
        hasPrevious = true;
      }
    }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    class VulkanDiffuseFrontierCompactionRuntime final
      : public render::detail::VulkanComputeHelper {
    public:
      VulkanDiffuseFrontierCompactionRuntime()
        : VulkanComputeHelper("Vulkan diffuse frontier compaction",
                              "raytracer Vulkan diffuse frontier compaction",
                              "Vulkan diffuse frontier compaction found no physical device with "
                              "a compute queue") {}

      bool compactionPathAvailable() const {
        return compactionPathUnavailableReason().empty();
      }

      std::string compactionPathUnavailableReason() const {
        try {
          VkInstance instance = createInstance();
          InstanceGuard instanceGuard;
          instanceGuard.instance = instance;

          const DeviceSelection selection = selectDevice(instance);
          if (selection.device == VK_NULL_HANDLE) {
            return "Vulkan diffuse frontier compaction found no physical device with a compute "
                   "queue";
          }

          VkDevice device = createDevice(selection.device, selection.queueFamily);
          DeviceGuard deviceGuard;
          deviceGuard.device = device;

          VkShaderModule shader = createShaderModule(
            device, vulkan_shaders::diffusePathFrontierCompactionShaderSpirv.data(),
            vulkan_shaders::diffusePathFrontierCompactionShaderSpirv.size());
          ShaderGuard shaderGuard;
          shaderGuard.device = device;
          shaderGuard.shaderModule = shader;

          VkDescriptorSetLayout descriptorLayout = createDescriptorLayout(device, 3);
          DescriptorLayoutGuard descriptorLayoutGuard;
          descriptorLayoutGuard.device = device;
          descriptorLayoutGuard.layout = descriptorLayout;

          VkPipelineLayout pipelineLayout = createPipelineLayout(device, descriptorLayout);
          PipelineLayoutGuard pipelineLayoutGuard;
          pipelineLayoutGuard.device = device;
          pipelineLayoutGuard.layout = pipelineLayout;

          VkPipeline pipeline = createPipeline(device, shader, pipelineLayout);
          PipelineGuard pipelineGuard;
          pipelineGuard.device = device;
          pipelineGuard.pipeline = pipeline;
          return "";
        } catch (const std::runtime_error& e) {
          return e.what();
        }
      }

      GpuDiffusePathFrontierCompactionResult
      compact(const std::vector<GpuDiffusePathStateRecord>& sourceRecords,
              const std::vector<std::uint32_t>& retainedPathIndices) const {
        GpuDiffusePathFrontierCompactionResult result;
        result.executionPath = "vulkan_diffuse_frontier_compaction";
        result.pathStateResidency = "vulkan_host_visible_diffuse_path_state";
        result.inputPathCount = sourceRecords.size();
        result.retainedPathIndices = retainedPathIndices;

        if (retainedPathIndices.empty()) {
          return result;
        }
        render::detail::validateShaderIndexCount(retainedPathIndices.size(),
                                              "Vulkan diffuse frontier compaction");

        const auto uploadStart = std::chrono::steady_clock::now();
        VkInstance instance = createInstance();
        InstanceGuard instanceGuard;
        instanceGuard.instance = instance;

        const DeviceSelection selection = selectDevice(instance);
        if (selection.device == VK_NULL_HANDLE) {
          throw std::runtime_error("Vulkan diffuse frontier compaction requires a compute device");
        }

        VkDevice device = createDevice(selection.device, selection.queueFamily);
        DeviceGuard deviceGuard;
        deviceGuard.device = device;

        VkQueue queue = VK_NULL_HANDLE;
        vkGetDeviceQueue(device, selection.queueFamily, 0, &queue);

        BufferVectorGuard buffers;
        buffers.device = device;
        buffers.buffers.push_back(
          createStorageBufferFromVector(device, selection.device, sourceRecords));
        buffers.buffers.push_back(
          createStorageBufferFromVector(device, selection.device, retainedPathIndices));
        buffers.buffers.push_back(createStorageBuffer(
          device, selection.device,
          byteCount<GpuDiffusePathStateRecord>(retainedPathIndices.size()), nullptr));

        VkShaderModule shader = createShaderModule(
          device, vulkan_shaders::diffusePathFrontierCompactionShaderSpirv.data(),
          vulkan_shaders::diffusePathFrontierCompactionShaderSpirv.size());
        ShaderGuard shaderGuard;
        shaderGuard.device = device;
        shaderGuard.shaderModule = shader;

        VkDescriptorSetLayout descriptorLayout = createDescriptorLayout(device, 3);
        DescriptorLayoutGuard descriptorLayoutGuard;
        descriptorLayoutGuard.device = device;
        descriptorLayoutGuard.layout = descriptorLayout;

        VkPipelineLayout pipelineLayout = createPipelineLayout(device, descriptorLayout);
        PipelineLayoutGuard pipelineLayoutGuard;
        pipelineLayoutGuard.device = device;
        pipelineLayoutGuard.layout = pipelineLayout;

        VkPipeline pipeline = createPipeline(device, shader, pipelineLayout);
        PipelineGuard pipelineGuard;
        pipelineGuard.device = device;
        pipelineGuard.pipeline = pipeline;

        VkDescriptorPool descriptorPool = createDescriptorPool(device, 3);
        DescriptorPoolGuard descriptorPoolGuard;
        descriptorPoolGuard.device = device;
        descriptorPoolGuard.pool = descriptorPool;

        VkDescriptorSet descriptorSet =
          allocateDescriptorSet(device, descriptorPool, descriptorLayout);
        updateDescriptorSet(device, descriptorSet, buffers.buffers);

        VkCommandPool commandPool = createCommandPool(device, selection.queueFamily);
        CommandPoolGuard commandPoolGuard;
        commandPoolGuard.device = device;
        commandPoolGuard.pool = commandPool;

        VkCommandBuffer commandBuffer = allocateCommandBuffer(device, commandPool);
        recordDispatch(commandBuffer, pipeline, pipelineLayout, descriptorSet,
                       static_cast<std::uint32_t>(retainedPathIndices.size()));
        const auto uploadEnd = std::chrono::steady_clock::now();

        const auto kernelStart = std::chrono::steady_clock::now();
        submitAndWait(queue, commandBuffer);
        const auto kernelEnd = std::chrono::steady_clock::now();

        const auto readbackStart = std::chrono::steady_clock::now();
        result.retainedRecords = readBackRecords<GpuDiffusePathStateRecord>(
          device, buffers.buffers[2].memory,
          byteCount<GpuDiffusePathStateRecord>(retainedPathIndices.size()),
          retainedPathIndices.size(), "Vulkan diffuse frontier compaction output buffer mapping");
        const auto readbackEnd = std::chrono::steady_clock::now();

        result.uploadWorkerSeconds = detail::secondsBetween(uploadStart, uploadEnd);
        result.kernelWorkerSeconds = detail::secondsBetween(kernelStart, kernelEnd);
        result.readbackWorkerSeconds = detail::secondsBetween(readbackStart, readbackEnd);
        return result;
      }
    };
#endif
  }

  bool VulkanGpuDiffusePathFrontierCompactionBackend::deviceAvailable() const {
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanDiffuseFrontierCompactionRuntime().deviceAvailable();
#else
    return false;
#endif
  }

  std::string VulkanGpuDiffusePathFrontierCompactionBackend::deviceUnavailableReason() const {
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanDiffuseFrontierCompactionRuntime().deviceUnavailableReason();
#else
    return "Vulkan wavefront support is not enabled in this build";
#endif
  }

  bool VulkanGpuDiffusePathFrontierCompactionBackend::compactionPathAvailable() const {
    return compactionPathUnavailableReason().empty();
  }

  std::string
  VulkanGpuDiffusePathFrontierCompactionBackend::compactionPathUnavailableReason() const {
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanDiffuseFrontierCompactionRuntime().compactionPathUnavailableReason();
#else
    return "Vulkan wavefront support is not enabled in this build";
#endif
  }

  const char* VulkanGpuDiffusePathFrontierCompactionBackend::name() const {
    return "vulkan_diffuse_frontier_compaction";
  }

  const char* VulkanGpuDiffusePathFrontierCompactionBackend::pathStateResidency() const {
    return "vulkan_host_visible_diffuse_path_state";
  }

  GpuDiffusePathFrontierCompactionResult VulkanGpuDiffusePathFrontierCompactionBackend::compact(
    const std::vector<GpuDiffusePathStateRecord>& sourceRecords,
    const std::vector<std::uint32_t>& retainedPathIndices) const {
    validateRetainedPathIndices(sourceRecords.size(), retainedPathIndices);

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanDiffuseFrontierCompactionRuntime().compact(sourceRecords, retainedPathIndices);
#else
    GpuDiffusePathFrontierCompactionResult result;
    result.executionPath = name();
    result.pathStateResidency = pathStateResidency();
    result.inputPathCount = sourceRecords.size();
    result.retainedPathIndices = retainedPathIndices;
    if (retainedPathIndices.empty()) {
      return result;
    }
    throw std::runtime_error(compactionPathUnavailableReason());
#endif
  }
}
