#include "render/VulkanWavefrontSmokeKernel.h"

#include "render/TimingHelpers.h"
#include "render/GpuIntersectionScene.h"
#include "render/WavefrontIntersectionBackend.h"

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
#include "render/VulkanWavefrontRayCompaction.generated.h"
#include "render/VulkanWavefrontShaders.generated.h"
#include "render/VulkanWavefrontTriangleAny.generated.h"
#include "render/VulkanWavefrontTriangleClosest.generated.h"

#include "VulkanComputeHelper.h"

#include <vulkan/vulkan.h>
#endif

#include <array>
#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace render {
  namespace {
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    // Both immediate and prepared queries use the same shader binding order.
    template<typename Upload>
    void forEachSceneBuffer(const GpuIntersectionSceneBuffers& scene, Upload upload) {
      upload(scene.bvh);
      upload(scene.primitives);
      upload(scene.triangles);
      upload(scene.spheres);
      upload(scene.planes);
      upload(scene.rectangles);
      upload(scene.disks);
      upload(scene.openCylinders);
      upload(scene.tori);
      upload(scene.transforms);
    }

    // The shader reads three uvec4 values. The third starts with the ray count.
    using QueryCounts = std::array<std::uint32_t, 12>;

    QueryCounts queryCounts(const GpuIntersectionSceneBuffers& scene, std::uint32_t rayCount) {
      return {
        static_cast<std::uint32_t>(scene.bvh.size()),
        static_cast<std::uint32_t>(scene.primitives.size()),
        static_cast<std::uint32_t>(scene.triangles.size()),
        static_cast<std::uint32_t>(scene.spheres.size()),
        static_cast<std::uint32_t>(scene.planes.size()),
        static_cast<std::uint32_t>(scene.rectangles.size()),
        static_cast<std::uint32_t>(scene.disks.size()),
        static_cast<std::uint32_t>(scene.openCylinders.size()),
        rayCount,
        static_cast<std::uint32_t>(scene.transforms.size()),
        static_cast<std::uint32_t>(scene.tori.size()),
        0u,
      };
    }

    class VulkanSmokeRuntime final : public render::detail::VulkanComputeHelper {
    public:
      VulkanSmokeRuntime()
        : VulkanComputeHelper("Vulkan wavefront smoke", "raytracer Vulkan wavefront smoke probe",
                              "Vulkan loader found no physical device with a compute queue") {}

      bool renderPathAvailable() const {
        return renderPathUnavailableReason().empty();
      }

      std::string renderPathUnavailableReason() const {
        try {
          VkInstance instance = createInstance();
          InstanceGuard instanceGuard;
          instanceGuard.instance = instance;

          const DeviceSelection selection = selectDevice(instance);
          if (selection.device == VK_NULL_HANDLE) {
            return "Vulkan render-path probe found no physical device with a compute queue";
          }

          VkDevice device = createDevice(selection.device, selection.queueFamily,
                                         "Vulkan wavefront render-path logical device creation");
          DeviceGuard deviceGuard;
          deviceGuard.device = device;

          VkShaderModule closestShader = createShaderModule(
            device, triangleClosestHitShaderSpirv().data(), triangleClosestHitShaderSpirv().size());
          ShaderGuard closestShaderGuard;
          closestShaderGuard.device = device;
          closestShaderGuard.shaderModule = closestShader;

          VkShaderModule anyShader = createShaderModule(device, triangleAnyHitShaderSpirv().data(),
                                                        triangleAnyHitShaderSpirv().size());
          ShaderGuard anyShaderGuard;
          anyShaderGuard.device = device;
          anyShaderGuard.shaderModule = anyShader;

          VkShaderModule compactShader = createShaderModule(
            device, rayCompactionShaderSpirv().data(), rayCompactionShaderSpirv().size());
          ShaderGuard compactShaderGuard;
          compactShaderGuard.device = device;
          compactShaderGuard.shaderModule = compactShader;

          VkDescriptorSetLayout descriptorLayout = createDescriptorLayout(device, 13);
          DescriptorLayoutGuard descriptorLayoutGuard;
          descriptorLayoutGuard.device = device;
          descriptorLayoutGuard.layout = descriptorLayout;

          VkDescriptorSetLayout compactDescriptorLayout = createDescriptorLayout(device, 3);
          DescriptorLayoutGuard compactDescriptorLayoutGuard;
          compactDescriptorLayoutGuard.device = device;
          compactDescriptorLayoutGuard.layout = compactDescriptorLayout;

          VkPipelineLayout pipelineLayout = createPipelineLayout(device, descriptorLayout);
          PipelineLayoutGuard pipelineLayoutGuard;
          pipelineLayoutGuard.device = device;
          pipelineLayoutGuard.layout = pipelineLayout;

          VkPipelineLayout compactPipelineLayout =
            createPipelineLayout(device, compactDescriptorLayout);
          PipelineLayoutGuard compactPipelineLayoutGuard;
          compactPipelineLayoutGuard.device = device;
          compactPipelineLayoutGuard.layout = compactPipelineLayout;

          VkPipeline closestPipeline = createPipeline(device, closestShader, pipelineLayout);
          PipelineGuard closestPipelineGuard;
          closestPipelineGuard.device = device;
          closestPipelineGuard.pipeline = closestPipeline;

          VkPipeline anyPipeline = createPipeline(device, anyShader, pipelineLayout);
          PipelineGuard anyPipelineGuard;
          anyPipelineGuard.device = device;
          anyPipelineGuard.pipeline = anyPipeline;

          VkPipeline compactPipeline = createPipeline(device, compactShader, compactPipelineLayout);
          PipelineGuard compactPipelineGuard;
          compactPipelineGuard.device = device;
          compactPipelineGuard.pipeline = compactPipeline;
          return "";
        } catch (const std::runtime_error& e) {
          return e.what();
        }
      }

      std::vector<std::uint32_t>
      runDummyHitMissKernel(const std::vector<std::uint32_t>& rayIds) const {
        if (rayIds.size() > std::numeric_limits<std::uint32_t>::max()) {
          throw std::runtime_error("Vulkan wavefront smoke kernel ray batch is too large");
        }

        VkInstance instance = createInstance();
        InstanceGuard instanceGuard;
        instanceGuard.instance = instance;

        const DeviceSelection selection = selectDevice(instance);
        if (selection.device == VK_NULL_HANDLE) {
          throw std::runtime_error("Vulkan wavefront smoke kernel requires a compute device");
        }

        VkDevice device = createDevice(selection.device, selection.queueFamily);
        DeviceGuard deviceGuard;
        deviceGuard.device = device;

        VkQueue queue = VK_NULL_HANDLE;
        vkGetDeviceQueue(device, selection.queueFamily, 0, &queue);

        const VkDeviceSize byteCount =
          static_cast<VkDeviceSize>(rayIds.size() * sizeof(std::uint32_t));
        StorageBuffer inputBuffer =
          createStorageBuffer(device, selection.device, byteCount, rayIds.data());
        StorageBuffer outputBuffer =
          createStorageBuffer(device, selection.device, byteCount, nullptr);
        BufferGuard inputGuard{device, inputBuffer};
        BufferGuard outputGuard{device, outputBuffer};

        const auto& shader = dummyComputeShaderSpirv();
        VkShaderModule shaderModule = createShaderModule(device, shader.data(), shader.size());
        ShaderGuard shaderGuard;
        shaderGuard.device = device;
        shaderGuard.shaderModule = shaderModule;

        VkDescriptorSetLayout descriptorLayout = createDescriptorLayout(device, 2);
        DescriptorLayoutGuard descriptorLayoutGuard;
        descriptorLayoutGuard.device = device;
        descriptorLayoutGuard.layout = descriptorLayout;

        VkPipelineLayout pipelineLayout = createPipelineLayout(device, descriptorLayout);
        PipelineLayoutGuard pipelineLayoutGuard;
        pipelineLayoutGuard.device = device;
        pipelineLayoutGuard.layout = pipelineLayout;

        VkPipeline pipeline = createPipeline(device, shaderModule, pipelineLayout);
        PipelineGuard pipelineGuard;
        pipelineGuard.device = device;
        pipelineGuard.pipeline = pipeline;

        VkDescriptorPool descriptorPool = createDescriptorPool(device, 2);
        DescriptorPoolGuard descriptorPoolGuard;
        descriptorPoolGuard.device = device;
        descriptorPoolGuard.pool = descriptorPool;

        VkDescriptorSet descriptorSet =
          allocateDescriptorSet(device, descriptorPool, descriptorLayout);
        updateDescriptorSet(device, descriptorSet,
                            std::vector<BufferBinding>{inputBuffer, outputBuffer});

        VkCommandPool commandPool = createCommandPool(device, selection.queueFamily);
        CommandPoolGuard commandPoolGuard;
        commandPoolGuard.device = device;
        commandPoolGuard.pool = commandPool;

        VkCommandBuffer commandBuffer = allocateCommandBuffer(device, commandPool);
        recordDispatch(commandBuffer, pipeline, pipelineLayout, descriptorSet,
                       static_cast<std::uint32_t>(rayIds.size()));
        submitAndWait(queue, commandBuffer);

        return readBack(device, outputBuffer.memory, byteCount, rayIds.size());
      }

      VulkanWavefrontClosestHitKernelResult
      runTimedBasicClosestHitKernel(const GpuIntersectionSceneBuffers& scene,
                                    const std::vector<GpuIntersectionRay>& rays) const {
        if (rays.empty()) {
          return {};
        }
        if (!VulkanWavefrontIntersectionBackend::supportsPackedScene(scene)) {
          throw std::invalid_argument(
            "Vulkan basic closest-hit kernel requires an exact-primitive/static-transform scene");
        }
        if (rays.size() > std::numeric_limits<std::uint32_t>::max()) {
          throw std::runtime_error("Vulkan basic closest-hit ray batch is too large");
        }

        VulkanWavefrontClosestHitKernelResult result;
        const auto uploadStart = std::chrono::steady_clock::now();

        VkInstance instance = createInstance();
        InstanceGuard instanceGuard;
        instanceGuard.instance = instance;

        const DeviceSelection selection = selectDevice(instance);
        if (selection.device == VK_NULL_HANDLE) {
          throw std::runtime_error("Vulkan basic closest-hit kernel requires a compute device");
        }

        VkDevice device = createDevice(selection.device, selection.queueFamily,
                                       "Vulkan basic closest-hit logical device creation");
        DeviceGuard deviceGuard;
        deviceGuard.device = device;

        VkQueue queue = VK_NULL_HANDLE;
        vkGetDeviceQueue(device, selection.queueFamily, 0, &queue);

        BufferVectorGuard bufferGuard;
        bufferGuard.device = device;
        const VkDeviceSize hitByteCount = byteCount<GpuIntersectionHitRecord>(rays.size());
        appendQueryBuffers(device, selection.device, scene, rays, hitByteCount,
                           bufferGuard.buffers);

        const auto& shader = triangleClosestHitShaderSpirv();
        VkShaderModule shaderModule = createShaderModule(device, shader.data(), shader.size());
        ShaderGuard shaderGuard;
        shaderGuard.device = device;
        shaderGuard.shaderModule = shaderModule;

        VkDescriptorSetLayout descriptorLayout =
          createDescriptorLayout(device, static_cast<std::uint32_t>(bufferGuard.buffers.size()));
        DescriptorLayoutGuard descriptorLayoutGuard;
        descriptorLayoutGuard.device = device;
        descriptorLayoutGuard.layout = descriptorLayout;

        VkPipelineLayout pipelineLayout = createPipelineLayout(device, descriptorLayout);
        PipelineLayoutGuard pipelineLayoutGuard;
        pipelineLayoutGuard.device = device;
        pipelineLayoutGuard.layout = pipelineLayout;

        VkPipeline pipeline = createPipeline(device, shaderModule, pipelineLayout);
        PipelineGuard pipelineGuard;
        pipelineGuard.device = device;
        pipelineGuard.pipeline = pipeline;

        VkDescriptorPool descriptorPool =
          createDescriptorPool(device, static_cast<std::uint32_t>(bufferGuard.buffers.size()));
        DescriptorPoolGuard descriptorPoolGuard;
        descriptorPoolGuard.device = device;
        descriptorPoolGuard.pool = descriptorPool;

        VkDescriptorSet descriptorSet =
          allocateDescriptorSet(device, descriptorPool, descriptorLayout);
        updateDescriptorSet(device, descriptorSet, bufferGuard.buffers);

        VkCommandPool commandPool = createCommandPool(device, selection.queueFamily);
        CommandPoolGuard commandPoolGuard;
        commandPoolGuard.device = device;
        commandPoolGuard.pool = commandPool;

        VkCommandBuffer commandBuffer = allocateCommandBuffer(device, commandPool);
        recordDispatch(commandBuffer, pipeline, pipelineLayout, descriptorSet,
                       static_cast<std::uint32_t>(rays.size()));
        const auto uploadEnd = std::chrono::steady_clock::now();

        const auto kernelStart = std::chrono::steady_clock::now();
        submitAndWait(queue, commandBuffer);
        const auto kernelEnd = std::chrono::steady_clock::now();

        const auto readbackStart = std::chrono::steady_clock::now();
        result.hits = readBackRecords<GpuIntersectionHitRecord>(
          device, bufferGuard.buffers[11].memory, hitByteCount, rays.size(),
          "Vulkan basic closest-hit output buffer mapping");
        const auto readbackEnd = std::chrono::steady_clock::now();

        result.timing.uploadSeconds = detail::secondsBetween(uploadStart, uploadEnd);
        result.timing.kernelSeconds = detail::secondsBetween(kernelStart, kernelEnd);
        result.timing.readbackSeconds = detail::secondsBetween(readbackStart, readbackEnd);
        result.timing.recordExecutionPath("vulkan");
        return result;
      }

      VulkanWavefrontAnyHitKernelResult
      runTimedBasicAnyHitKernel(const GpuIntersectionSceneBuffers& scene,
                                const std::vector<GpuIntersectionRay>& rays) const {
        if (rays.empty()) {
          return {};
        }
        if (!VulkanWavefrontIntersectionBackend::supportsPackedScene(scene)) {
          throw std::invalid_argument(
            "Vulkan basic any-hit kernel requires an exact-primitive/static-transform scene");
        }
        if (rays.size() > std::numeric_limits<std::uint32_t>::max()) {
          throw std::runtime_error("Vulkan basic any-hit ray batch is too large");
        }

        VulkanWavefrontAnyHitKernelResult result;
        const auto uploadStart = std::chrono::steady_clock::now();

        VkInstance instance = createInstance();
        InstanceGuard instanceGuard;
        instanceGuard.instance = instance;

        const DeviceSelection selection = selectDevice(instance);
        if (selection.device == VK_NULL_HANDLE) {
          throw std::runtime_error("Vulkan basic any-hit kernel requires a compute device");
        }

        VkDevice device = createDevice(selection.device, selection.queueFamily,
                                       "Vulkan basic any-hit logical device creation");
        DeviceGuard deviceGuard;
        deviceGuard.device = device;

        VkQueue queue = VK_NULL_HANDLE;
        vkGetDeviceQueue(device, selection.queueFamily, 0, &queue);

        BufferVectorGuard bufferGuard;
        bufferGuard.device = device;
        const VkDeviceSize recordByteCount = byteCount<GpuIntersectionOcclusionRecord>(rays.size());
        appendQueryBuffers(device, selection.device, scene, rays, recordByteCount,
                           bufferGuard.buffers);

        const auto& shader = triangleAnyHitShaderSpirv();
        VkShaderModule shaderModule = createShaderModule(device, shader.data(), shader.size());
        ShaderGuard shaderGuard;
        shaderGuard.device = device;
        shaderGuard.shaderModule = shaderModule;

        VkDescriptorSetLayout descriptorLayout =
          createDescriptorLayout(device, static_cast<std::uint32_t>(bufferGuard.buffers.size()));
        DescriptorLayoutGuard descriptorLayoutGuard;
        descriptorLayoutGuard.device = device;
        descriptorLayoutGuard.layout = descriptorLayout;

        VkPipelineLayout pipelineLayout = createPipelineLayout(device, descriptorLayout);
        PipelineLayoutGuard pipelineLayoutGuard;
        pipelineLayoutGuard.device = device;
        pipelineLayoutGuard.layout = pipelineLayout;

        VkPipeline pipeline = createPipeline(device, shaderModule, pipelineLayout);
        PipelineGuard pipelineGuard;
        pipelineGuard.device = device;
        pipelineGuard.pipeline = pipeline;

        VkDescriptorPool descriptorPool =
          createDescriptorPool(device, static_cast<std::uint32_t>(bufferGuard.buffers.size()));
        DescriptorPoolGuard descriptorPoolGuard;
        descriptorPoolGuard.device = device;
        descriptorPoolGuard.pool = descriptorPool;

        VkDescriptorSet descriptorSet =
          allocateDescriptorSet(device, descriptorPool, descriptorLayout);
        updateDescriptorSet(device, descriptorSet, bufferGuard.buffers);

        VkCommandPool commandPool = createCommandPool(device, selection.queueFamily);
        CommandPoolGuard commandPoolGuard;
        commandPoolGuard.device = device;
        commandPoolGuard.pool = commandPool;

        VkCommandBuffer commandBuffer = allocateCommandBuffer(device, commandPool);
        recordDispatch(commandBuffer, pipeline, pipelineLayout, descriptorSet,
                       static_cast<std::uint32_t>(rays.size()));
        const auto uploadEnd = std::chrono::steady_clock::now();

        const auto kernelStart = std::chrono::steady_clock::now();
        submitAndWait(queue, commandBuffer);
        const auto kernelEnd = std::chrono::steady_clock::now();

        const auto readbackStart = std::chrono::steady_clock::now();
        result.records = readBackRecords<GpuIntersectionOcclusionRecord>(
          device, bufferGuard.buffers[11].memory, recordByteCount, rays.size(),
          "Vulkan basic any-hit output buffer mapping");
        const auto readbackEnd = std::chrono::steady_clock::now();

        result.timing.uploadSeconds = detail::secondsBetween(uploadStart, uploadEnd);
        result.timing.kernelSeconds = detail::secondsBetween(kernelStart, kernelEnd);
        result.timing.readbackSeconds = detail::secondsBetween(readbackStart, readbackEnd);
        result.timing.recordExecutionPath("vulkan");
        return result;
      }

    private:
      // Binding order is shared by the closest-hit and any-hit shaders.
      void appendQueryBuffers(VkDevice device, VkPhysicalDevice physicalDevice,
                              const GpuIntersectionSceneBuffers& scene,
                              const std::vector<GpuIntersectionRay>& rays, VkDeviceSize outputBytes,
                              std::vector<StorageBuffer>& buffers) const {
        forEachSceneBuffer(scene, [&](const auto& records) {
          buffers.push_back(createStorageBufferFromVector(device, physicalDevice, records));
        });
        buffers.push_back(createStorageBufferFromVector(device, physicalDevice, rays));

        buffers.push_back(createStorageBuffer(device, physicalDevice, outputBytes, nullptr));

        const auto counts = queryCounts(scene, static_cast<std::uint32_t>(rays.size()));
        buffers.push_back(
          createStorageBuffer(device, physicalDevice, sizeof(counts), counts.data()));
      }

      const std::array<std::uint32_t, vulkan_shaders::smokeHitMissShaderSpirv.size()>&
      dummyComputeShaderSpirv() const {
        return vulkan_shaders::smokeHitMissShaderSpirv;
      }

      const std::array<std::uint32_t, vulkan_shaders::triangleClosestHitShaderSpirv.size()>&
      triangleClosestHitShaderSpirv() const {
        return vulkan_shaders::triangleClosestHitShaderSpirv;
      }

      const std::array<std::uint32_t, vulkan_shaders::triangleAnyHitShaderSpirv.size()>&
      triangleAnyHitShaderSpirv() const {
        return vulkan_shaders::triangleAnyHitShaderSpirv;
      }

      const std::array<std::uint32_t, vulkan_shaders::rayCompactionShaderSpirv.size()>&
      rayCompactionShaderSpirv() const {
        return vulkan_shaders::rayCompactionShaderSpirv;
      }

      std::vector<std::uint32_t> readBack(VkDevice device, VkDeviceMemory outputMemory,
                                          VkDeviceSize size, std::size_t resultCount) const {
        return readBackRecords<std::uint32_t>(device, outputMemory, size, resultCount,
                                              "Vulkan wavefront smoke output buffer mapping");
      }
    };
#endif
  }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
  struct VulkanWavefrontPreparedRayBatch::Private {
    std::shared_ptr<const void> sceneLifetime;
    VkDevice device{VK_NULL_HANDLE};
    detail::VulkanComputeHelper::StorageBuffer rays;
    detail::VulkanComputeHelper::StorageBuffer counts;
    std::uint64_t rayCount{0};

    ~Private() {
      if (device) {
        rays.destroy(device);
        counts.destroy(device);
      }
    }
  };
#else
  struct VulkanWavefrontPreparedRayBatch::Private {
    std::uint64_t rayCount{0};
  };
#endif

  VulkanWavefrontPreparedRayBatch::VulkanWavefrontPreparedRayBatch()
      : p(std::make_unique<Private>()) {
  }

  VulkanWavefrontPreparedRayBatch::~VulkanWavefrontPreparedRayBatch() = default;

  std::uint64_t VulkanWavefrontPreparedRayBatch::rayCount() const {
    return p->rayCount;
  }

  std::uint64_t VulkanWavefrontPreparedRayBatch::packedRayBytes() const {
    return p->rayCount * sizeof(GpuIntersectionRay);
  }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
  struct VulkanWavefrontPreparedScene::Private : render::detail::VulkanComputeHelper {
    explicit Private(const GpuIntersectionSceneBuffers& scene)
      : VulkanComputeHelper("Vulkan prepared wavefront", "raytracer Vulkan prepared wavefront",
                            "Vulkan prepared wavefront found no physical device with a compute "
                            "queue") {
      try {
        if (!VulkanWavefrontIntersectionBackend::supportsPackedScene(scene)) {
          throw std::invalid_argument(
            "Vulkan prepared wavefront scene requires an exact-primitive/static-transform scene");
        }

        instance = createInstance();
        const DeviceSelection selection = selectDevice(instance);
        if (selection.device == VK_NULL_HANDLE) {
          throw std::runtime_error("Vulkan prepared wavefront scene requires a compute device");
        }
        physicalDevice = selection.device;
        queueFamily = selection.queueFamily;
        device = createDevice(physicalDevice, queueFamily);
        vkGetDeviceQueue(device, queueFamily, 0, &queue);

        sceneBuffers.reserve(10);
        forEachSceneBuffer(scene, [&](const auto& records) {
          sceneBuffers.push_back(createStorageBufferFromVector(records));
        });
        sceneCounts = queryCounts(scene, 0u);

        closestShader = createShaderModule(vulkan_shaders::triangleClosestHitShaderSpirv.data(),
                                           vulkan_shaders::triangleClosestHitShaderSpirv.size());
        anyShader = createShaderModule(vulkan_shaders::triangleAnyHitShaderSpirv.data(),
                                       vulkan_shaders::triangleAnyHitShaderSpirv.size());
        compactShader = createShaderModule(vulkan_shaders::rayCompactionShaderSpirv.data(),
                                           vulkan_shaders::rayCompactionShaderSpirv.size());
        descriptorLayout = createDescriptorLayout(13);
        compactDescriptorLayout = createDescriptorLayout(3);
        pipelineLayout = createPipelineLayout(descriptorLayout);
        compactPipelineLayout = createPipelineLayout(compactDescriptorLayout);
        closestPipeline = createPipeline(closestShader, pipelineLayout);
        anyPipeline = createPipeline(anyShader, pipelineLayout);
        compactPipeline = createPipeline(compactShader, compactPipelineLayout);
      } catch (...) {
        cleanup();
        throw;
      }
    }

    ~Private() {
      cleanup();
    }

    void cleanup() {
      if (device) {
        for (const auto& buffers : queryBufferPool) {
          destroy(*buffers);
        }
        queryBufferPool.clear();
        if (closestPipeline) {
          vkDestroyPipeline(device, closestPipeline, nullptr);
          closestPipeline = VK_NULL_HANDLE;
        }
        if (anyPipeline) {
          vkDestroyPipeline(device, anyPipeline, nullptr);
          anyPipeline = VK_NULL_HANDLE;
        }
        if (compactPipeline) {
          vkDestroyPipeline(device, compactPipeline, nullptr);
          compactPipeline = VK_NULL_HANDLE;
        }
        if (pipelineLayout) {
          vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
          pipelineLayout = VK_NULL_HANDLE;
        }
        if (compactPipelineLayout) {
          vkDestroyPipelineLayout(device, compactPipelineLayout, nullptr);
          compactPipelineLayout = VK_NULL_HANDLE;
        }
        if (descriptorLayout) {
          vkDestroyDescriptorSetLayout(device, descriptorLayout, nullptr);
          descriptorLayout = VK_NULL_HANDLE;
        }
        if (compactDescriptorLayout) {
          vkDestroyDescriptorSetLayout(device, compactDescriptorLayout, nullptr);
          compactDescriptorLayout = VK_NULL_HANDLE;
        }
        if (closestShader) {
          vkDestroyShaderModule(device, closestShader, nullptr);
          closestShader = VK_NULL_HANDLE;
        }
        if (anyShader) {
          vkDestroyShaderModule(device, anyShader, nullptr);
          anyShader = VK_NULL_HANDLE;
        }
        if (compactShader) {
          vkDestroyShaderModule(device, compactShader, nullptr);
          compactShader = VK_NULL_HANDLE;
        }
        for (StorageBuffer& buffer : sceneBuffers) {
          buffer.destroy(device);
        }
        sceneBuffers.clear();
        vkDestroyDevice(device, nullptr);
        device = VK_NULL_HANDLE;
      }
      if (instance) {
        vkDestroyInstance(instance, nullptr);
        instance = VK_NULL_HANDLE;
      }
    }

    VulkanWavefrontClosestHitKernelResult
    runClosest(const std::vector<GpuIntersectionRay>& rays) const {
      VulkanWavefrontClosestHitKernelResult result;
      if (rays.empty()) {
        return result;
      }
      auto dispatchResult = dispatchRecords<GpuIntersectionHitRecord>(
        rays, closestPipeline, "Vulkan prepared closest-hit",
        "Vulkan prepared closest-hit output buffer mapping");
      result.hits = std::move(dispatchResult.records);
      result.timing = dispatchResult.timing;
      result.timing.recordExecutionPath("vulkan");
      return result;
    }

    VulkanWavefrontAnyHitKernelResult runAny(const std::vector<GpuIntersectionRay>& rays) const {
      VulkanWavefrontAnyHitKernelResult result;
      if (rays.empty()) {
        return result;
      }
      auto dispatchResult = dispatchRecords<GpuIntersectionOcclusionRecord>(
        rays, anyPipeline, "Vulkan prepared any-hit",
        "Vulkan prepared any-hit output buffer mapping");
      result.records = std::move(dispatchResult.records);
      result.timing = dispatchResult.timing;
      result.timing.recordExecutionPath("vulkan");
      return result;
    }

    VulkanWavefrontClosestHitKernelResult
    runClosestPrepared(std::uint64_t rayCount, const StorageBuffer& rayBuffer,
                       const StorageBuffer& countBuffer) const {
      VulkanWavefrontClosestHitKernelResult result;
      if (rayCount == 0) {
        return result;
      }
      auto dispatchResult = dispatchPreparedRecords<GpuIntersectionHitRecord>(
        rayCount, rayBuffer, countBuffer, closestPipeline, "Vulkan prepared closest-hit",
        "Vulkan prepared closest-hit output buffer mapping");
      result.hits = std::move(dispatchResult.records);
      result.timing = dispatchResult.timing;
      result.timing.recordExecutionPath("vulkan");
      return result;
    }

    VulkanWavefrontAnyHitKernelResult runAnyPrepared(std::uint64_t rayCount,
                                                     const StorageBuffer& rayBuffer,
                                                     const StorageBuffer& countBuffer) const {
      VulkanWavefrontAnyHitKernelResult result;
      if (rayCount == 0) {
        return result;
      }
      auto dispatchResult = dispatchPreparedRecords<GpuIntersectionOcclusionRecord>(
        rayCount, rayBuffer, countBuffer, anyPipeline, "Vulkan prepared any-hit",
        "Vulkan prepared any-hit output buffer mapping");
      result.records = std::move(dispatchResult.records);
      result.timing = dispatchResult.timing;
      result.timing.recordExecutionPath("vulkan");
      return result;
    }

    struct QueryBuffers {
      StorageBuffer rays;
      StorageBuffer output;
      StorageBuffer counts;
      VkCommandPool commandPool{VK_NULL_HANDLE};
      VkDeviceSize rayCapacityBytes{0};
      VkDeviceSize outputCapacityBytes{0};
      bool inUse{false};
    };

    struct QueryBufferLease {
      QueryBufferLease(const Private& owner, QueryBuffers& buffers)
          : owner(&owner),
            buffers(&buffers) {
      }

      QueryBufferLease(const QueryBufferLease&) = delete;
      QueryBufferLease& operator=(const QueryBufferLease&) = delete;

      QueryBufferLease(QueryBufferLease&& other) noexcept
          : owner(other.owner),
            buffers(other.buffers) {
        other.owner = nullptr;
        other.buffers = nullptr;
      }

      QueryBufferLease& operator=(QueryBufferLease&& other) noexcept = delete;

      ~QueryBufferLease() {
        if (owner && buffers) {
          owner->releaseQueryBuffers(*buffers);
        }
      }

      QueryBuffers& get() const {
        return *buffers;
      }

      const Private* owner;
      QueryBuffers* buffers;
    };

    template<typename Record>
    struct DispatchRecordsResult {
      std::vector<Record> records;
      WavefrontIntersectionQueryTiming timing;
    };

    QueryCounts countsForRays(std::size_t rayCount) const {
      auto counts = sceneCounts;
      counts[8] = static_cast<std::uint32_t>(rayCount);
      return counts;
    }

    void dispatchRayCompaction(const StorageBuffer& sourceRays,
                               const StorageBuffer& retainedIndices,
                               const StorageBuffer& compactedRays,
                               std::uint64_t retainedRayCount) const {
      if (retainedRayCount > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error("Vulkan prepared ray-batch compaction retained ray count is too "
                                 "large");
      }

      std::vector<BufferBinding> descriptors{
        sourceRays,
        retainedIndices,
        compactedRays,
      };

      DescriptorPoolGuard descriptorPool;
      descriptorPool.device = device;
      descriptorPool.pool = createDescriptorPool(3);
      VkDescriptorSet descriptorSet =
        allocateDescriptorSet(descriptorPool.pool, compactDescriptorLayout);
      VulkanComputeHelper::updateDescriptorSet(device, descriptorSet, descriptors);

      const QueryBufferLease queryBuffers = acquireQueryBuffers();
      check(vkResetCommandPool(device, queryBuffers.get().commandPool, 0),
            "Vulkan prepared ray-batch compaction command pool reset");
      VkCommandBuffer commandBuffer = allocateCommandBuffer(queryBuffers.get().commandPool);
      recordDispatch(commandBuffer, compactPipeline, compactPipelineLayout, descriptorSet,
                     static_cast<std::uint32_t>(retainedRayCount));
      submitAndWait(commandBuffer);
    }

    template<typename Record>
    DispatchRecordsResult<Record> dispatchRecords(const std::vector<GpuIntersectionRay>& rays,
                                                  VkPipeline pipeline, const char* operation,
                                                  const char* readbackOperation) const {
      if (rays.size() > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error(std::string(operation) + " ray batch is too large");
      }

      DispatchRecordsResult<Record> result;
      const auto uploadStart = std::chrono::steady_clock::now();
      const VkDeviceSize rayBytes = byteCountForRecords<GpuIntersectionRay>(rays.size());
      const VkDeviceSize outputBytes = byteCountForRecords<Record>(rays.size());

      const QueryBufferLease queryBuffers = acquireQueryBuffers();
      ensureQueryBufferCapacity(queryBuffers.get(), rayBytes, outputBytes);
      writeBuffer(queryBuffers.get().rays, rayBytes, rays.data(),
                  "Vulkan prepared wavefront ray buffer mapping");

      const auto counts = countsForRays(rays.size());
      writeBuffer(queryBuffers.get().counts, sizeof(counts), counts.data(),
                  "Vulkan prepared wavefront count buffer mapping");

      std::vector<BufferBinding> descriptors;
      descriptors.reserve(13);
      for (const StorageBuffer& buffer : sceneBuffers) {
        descriptors.push_back(buffer);
      }
      descriptors.push_back({queryBuffers.get().rays.buffer, rayBytes});
      descriptors.push_back({queryBuffers.get().output.buffer, outputBytes});
      descriptors.push_back(queryBuffers.get().counts);

      DescriptorPoolGuard descriptorPool;
      descriptorPool.device = device;
      descriptorPool.pool = createDescriptorPool(13);
      VkDescriptorSet descriptorSet = allocateDescriptorSet(descriptorPool.pool);
      VulkanComputeHelper::updateDescriptorSet(device, descriptorSet, descriptors);

      check(vkResetCommandPool(device, queryBuffers.get().commandPool, 0),
            "Vulkan prepared wavefront command pool reset");
      VkCommandBuffer commandBuffer = allocateCommandBuffer(queryBuffers.get().commandPool);
      recordDispatch(commandBuffer, pipeline, pipelineLayout, descriptorSet,
                     static_cast<std::uint32_t>(rays.size()));
      const auto uploadEnd = std::chrono::steady_clock::now();

      const auto kernelStart = std::chrono::steady_clock::now();
      submitAndWait(commandBuffer);
      const auto kernelEnd = std::chrono::steady_clock::now();

      const auto readbackStart = std::chrono::steady_clock::now();
      result.records = VulkanComputeHelper::readBackRecords<Record>(device, queryBuffers.get().output.memory, outputBytes,
                                               rays.size(), readbackOperation);
      const auto readbackEnd = std::chrono::steady_clock::now();

      result.timing.uploadSeconds = detail::secondsBetween(uploadStart, uploadEnd);
      result.timing.kernelSeconds = detail::secondsBetween(kernelStart, kernelEnd);
      result.timing.readbackSeconds = detail::secondsBetween(readbackStart, readbackEnd);
      return result;
    }

    template<typename Record>
    DispatchRecordsResult<Record>
    dispatchPreparedRecords(std::uint64_t rayCount, const StorageBuffer& rayBuffer,
                            const StorageBuffer& countBuffer, VkPipeline pipeline,
                            const char* operation, const char* readbackOperation) const {
      if (rayCount > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error(std::string(operation) + " ray batch is too large");
      }

      DispatchRecordsResult<Record> result;
      const auto uploadStart = std::chrono::steady_clock::now();
      const VkDeviceSize outputBytes =
        byteCountForRecords<Record>(static_cast<std::size_t>(rayCount));

      const QueryBufferLease queryBuffers = acquireQueryBuffers();
      ensureOutputBufferCapacity(queryBuffers.get(), outputBytes);

      std::vector<BufferBinding> descriptors;
      descriptors.reserve(13);
      for (const StorageBuffer& buffer : sceneBuffers) {
        descriptors.push_back(buffer);
      }
      descriptors.push_back(rayBuffer);
      descriptors.push_back({queryBuffers.get().output.buffer, outputBytes});
      descriptors.push_back(countBuffer);

      DescriptorPoolGuard descriptorPool;
      descriptorPool.device = device;
      descriptorPool.pool = createDescriptorPool(13);
      VkDescriptorSet descriptorSet = allocateDescriptorSet(descriptorPool.pool);
      VulkanComputeHelper::updateDescriptorSet(device, descriptorSet, descriptors);

      check(vkResetCommandPool(device, queryBuffers.get().commandPool, 0),
            "Vulkan prepared wavefront command pool reset");
      VkCommandBuffer commandBuffer = allocateCommandBuffer(queryBuffers.get().commandPool);
      recordDispatch(commandBuffer, pipeline, pipelineLayout, descriptorSet,
                     static_cast<std::uint32_t>(rayCount));
      const auto uploadEnd = std::chrono::steady_clock::now();

      const auto kernelStart = std::chrono::steady_clock::now();
      submitAndWait(commandBuffer);
      const auto kernelEnd = std::chrono::steady_clock::now();

      const auto readbackStart = std::chrono::steady_clock::now();
      result.records =
        VulkanComputeHelper::readBackRecords<Record>(device, queryBuffers.get().output.memory, outputBytes,
                                static_cast<std::size_t>(rayCount), readbackOperation);
      const auto readbackEnd = std::chrono::steady_clock::now();

      result.timing.uploadSeconds = detail::secondsBetween(uploadStart, uploadEnd);
      result.timing.kernelSeconds = detail::secondsBetween(kernelStart, kernelEnd);
      result.timing.readbackSeconds = detail::secondsBetween(readbackStart, readbackEnd);
      return result;
    }

    QueryBufferLease acquireQueryBuffers() const {
      std::lock_guard<std::mutex> lock(queryBufferMutex);
      for (const auto& buffers : queryBufferPool) {
        if (!buffers->inUse) {
          buffers->inUse = true;
          return QueryBufferLease(*this, *buffers);
        }
      }

      auto buffers = std::make_unique<QueryBuffers>();
      buffers->commandPool = createCommandPool();
      buffers->inUse = true;
      queryBufferPool.push_back(std::move(buffers));
      return QueryBufferLease(*this, *queryBufferPool.back());
    }

    void releaseQueryBuffers(QueryBuffers& buffers) const {
      std::lock_guard<std::mutex> lock(queryBufferMutex);
      buffers.inUse = false;
    }

    void ensureQueryBufferCapacity(QueryBuffers& buffers, VkDeviceSize rayBytes,
                                   VkDeviceSize outputBytes) const {
      ensureBufferCapacity(buffers.rays, buffers.rayCapacityBytes, rayBytes);
      ensureBufferCapacity(buffers.output, buffers.outputCapacityBytes, outputBytes);
      if (!buffers.counts.buffer) {
        buffers.counts = createStorageBuffer(sizeof(QueryCounts), nullptr);
      }
    }

    void ensureOutputBufferCapacity(QueryBuffers& buffers, VkDeviceSize outputBytes) const {
      ensureBufferCapacity(buffers.output, buffers.outputCapacityBytes, outputBytes);
    }

    void ensureBufferCapacity(StorageBuffer& buffer, VkDeviceSize& capacityBytes,
                              VkDeviceSize requiredBytes) const {
      if (buffer.buffer && capacityBytes >= requiredBytes) {
        return;
      }
      buffer.destroy(device);
      buffer = createStorageBuffer(requiredBytes, nullptr);
      capacityBytes = requiredBytes;
    }

    VkInstance createInstance() const {
      return VulkanComputeHelper::createInstance();
    }

    VkDevice createDevice(VkPhysicalDevice selectedDevice,
                          std::uint32_t selectedQueueFamily) const {
      return VulkanComputeHelper::createDevice(selectedDevice, selectedQueueFamily);
    }

    StorageBuffer createStorageBuffer(VkDeviceSize byteCount, const void* initialData) const {
      return VulkanComputeHelper::createStorageBuffer(device, physicalDevice, byteCount,
                                                      initialData);
    }

    void writeBuffer(const StorageBuffer& buffer, VkDeviceSize byteCount, const void* data,
                     const char* operation) const {
      VulkanComputeHelper::writeBuffer(device, buffer.memory, byteCount, data, operation);
    }

    template<typename Record>
    VkDeviceSize byteCountForRecords(std::size_t recordCount) const {
      return byteCount<Record>(recordCount, "Vulkan prepared wavefront buffer is too large");
    }

    template<typename Record>
    StorageBuffer createStorageBufferFromVector(const std::vector<Record>& records) const {
      return createStorageBuffer(
        vectorStorageByteCount(records, "Vulkan prepared wavefront buffer is too large"),
        records.empty() ? nullptr : records.data());
    }

    VkShaderModule createShaderModule(const std::uint32_t* words, std::size_t wordCount) const {
      return VulkanComputeHelper::createShaderModule(device, words, wordCount);
    }

    VkDescriptorSetLayout createDescriptorLayout(std::uint32_t bindingCount) const {
      return VulkanComputeHelper::createDescriptorLayout(device, bindingCount);
    }

    VkPipelineLayout createPipelineLayout(VkDescriptorSetLayout layout) const {
      return VulkanComputeHelper::createPipelineLayout(device, layout);
    }

    VkPipeline createPipeline(VkShaderModule shaderModule,
                              VkPipelineLayout targetPipelineLayout) const {
      return VulkanComputeHelper::createPipeline(device, shaderModule, targetPipelineLayout);
    }

    VkDescriptorPool createDescriptorPool(std::uint32_t descriptorCount) const {
      return VulkanComputeHelper::createDescriptorPool(device, descriptorCount);
    }

    VkDescriptorSet allocateDescriptorSet(VkDescriptorPool descriptorPool) const {
      return allocateDescriptorSet(descriptorPool, descriptorLayout);
    }

    VkDescriptorSet allocateDescriptorSet(VkDescriptorPool descriptorPool,
                                          VkDescriptorSetLayout targetDescriptorLayout) const {
      return VulkanComputeHelper::allocateDescriptorSet(device, descriptorPool,
                                                        targetDescriptorLayout);
    }

    VkCommandPool createCommandPool() const {
      return VulkanComputeHelper::createCommandPool(device, queueFamily);
    }

    VkCommandBuffer allocateCommandBuffer(VkCommandPool sourceCommandPool) const {
      return VulkanComputeHelper::allocateCommandBuffer(device, sourceCommandPool);
    }

    VkFence createFence() const {
      VkFenceCreateInfo fenceInfo{};
      fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

      VkFence fence = VK_NULL_HANDLE;
      check(vkCreateFence(device, &fenceInfo, nullptr, &fence),
            "Vulkan prepared wavefront fence creation");
      return fence;
    }

    void submitAndWait(VkCommandBuffer commandBuffer) const {
      const VkFence fence = createFence();
      VkSubmitInfo submitInfo{};
      submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
      submitInfo.commandBufferCount = 1;
      submitInfo.pCommandBuffers = &commandBuffer;
      try {
        {
          std::lock_guard<std::mutex> lock(queueSubmitMutex);
          check(vkQueueSubmit(queue, 1, &submitInfo, fence),
                "Vulkan prepared wavefront queue submit");
        }
        check(vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX),
              "Vulkan prepared wavefront fence wait");
      } catch (...) {
        vkDestroyFence(device, fence, nullptr);
        throw;
      }
      vkDestroyFence(device, fence, nullptr);
    }

    void destroy(QueryBuffers& buffers) const {
      buffers.rays.destroy(device);
      buffers.output.destroy(device);
      buffers.counts.destroy(device);
      if (buffers.commandPool) {
        vkDestroyCommandPool(device, buffers.commandPool, nullptr);
        buffers.commandPool = VK_NULL_HANDLE;
      }
      buffers.rayCapacityBytes = 0;
      buffers.outputCapacityBytes = 0;
      buffers.inUse = false;
    }

    VkInstance instance{VK_NULL_HANDLE};
    VkPhysicalDevice physicalDevice{VK_NULL_HANDLE};
    VkDevice device{VK_NULL_HANDLE};
    std::uint32_t queueFamily{kInvalidQueueFamily};
    VkQueue queue{VK_NULL_HANDLE};
    VkDescriptorSetLayout descriptorLayout{VK_NULL_HANDLE};
    VkDescriptorSetLayout compactDescriptorLayout{VK_NULL_HANDLE};
    VkPipelineLayout pipelineLayout{VK_NULL_HANDLE};
    VkPipelineLayout compactPipelineLayout{VK_NULL_HANDLE};
    VkShaderModule closestShader{VK_NULL_HANDLE};
    VkShaderModule anyShader{VK_NULL_HANDLE};
    VkShaderModule compactShader{VK_NULL_HANDLE};
    VkPipeline closestPipeline{VK_NULL_HANDLE};
    VkPipeline anyPipeline{VK_NULL_HANDLE};
    VkPipeline compactPipeline{VK_NULL_HANDLE};
    std::vector<StorageBuffer> sceneBuffers;
    QueryCounts sceneCounts{};
    mutable std::mutex queryBufferMutex;
    mutable std::mutex queueSubmitMutex;
    mutable std::vector<std::unique_ptr<QueryBuffers>> queryBufferPool;
  };
#else
  struct VulkanWavefrontPreparedScene::Private {};
#endif

  bool VulkanWavefrontSmokeKernel::deviceAvailable() const {
    return deviceUnavailableReason().empty();
  }

  std::string VulkanWavefrontSmokeKernel::deviceUnavailableReason() const {
    static const std::string reason = probeDeviceUnavailableReason();
    return reason;
  }

  std::string VulkanWavefrontSmokeKernel::probeDeviceUnavailableReason() const {
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanSmokeRuntime().deviceUnavailableReason();
#else
    return "Vulkan wavefront intersection backend is not enabled in this build";
#endif
  }

  bool VulkanWavefrontSmokeKernel::renderPathAvailable() const {
    return renderPathUnavailableReason().empty();
  }

  std::string VulkanWavefrontSmokeKernel::renderPathUnavailableReason() const {
    static const std::string reason = probeRenderPathUnavailableReason();
    return reason;
  }

  std::string VulkanWavefrontSmokeKernel::probeRenderPathUnavailableReason() const {
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanSmokeRuntime().renderPathUnavailableReason();
#else
    return "Vulkan wavefront intersection backend is not enabled in this build";
#endif
  }

  std::vector<std::uint32_t> VulkanWavefrontSmokeKernel::runDummyHitMissKernel(
    const std::vector<std::uint32_t>& rayIds) const {
    if (rayIds.empty()) {
      return {};
    }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanSmokeRuntime().runDummyHitMissKernel(rayIds);
#else
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  std::vector<GpuIntersectionHitRecord> VulkanWavefrontSmokeKernel::runBasicClosestHitKernel(
    const GpuIntersectionSceneBuffers& scene, const std::vector<GpuIntersectionRay>& rays) const {
    return runTimedBasicClosestHitKernel(scene, rays).hits;
  }

  VulkanWavefrontClosestHitKernelResult VulkanWavefrontSmokeKernel::runTimedBasicClosestHitKernel(
    const GpuIntersectionSceneBuffers& scene, const std::vector<GpuIntersectionRay>& rays) const {
    if (rays.empty()) {
      return {};
    }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanSmokeRuntime().runTimedBasicClosestHitKernel(scene, rays);
#else
    (void)scene;
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  std::vector<GpuIntersectionOcclusionRecord> VulkanWavefrontSmokeKernel::runBasicAnyHitKernel(
    const GpuIntersectionSceneBuffers& scene, const std::vector<GpuIntersectionRay>& rays) const {
    return runTimedBasicAnyHitKernel(scene, rays).records;
  }

  VulkanWavefrontAnyHitKernelResult VulkanWavefrontSmokeKernel::runTimedBasicAnyHitKernel(
    const GpuIntersectionSceneBuffers& scene, const std::vector<GpuIntersectionRay>& rays) const {
    if (rays.empty()) {
      return {};
    }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return VulkanSmokeRuntime().runTimedBasicAnyHitKernel(scene, rays);
#else
    (void)scene;
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  VulkanWavefrontPreparedScene::VulkanWavefrontPreparedScene(
    const GpuIntersectionSceneBuffers& scene)
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
      : p(std::make_shared<Private>(scene)) {
#else
      : p(std::make_shared<Private>()) {
    (void)scene;
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  VulkanWavefrontPreparedScene::~VulkanWavefrontPreparedScene() = default;

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
  namespace {
    void validateRetainedRayIndices(const std::vector<std::uint32_t>& retainedRayIndices,
                                    std::uint64_t rayCount, const char* context) {
      if (retainedRayIndices.size() > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error(std::string(context) + " retained ray count is too large");
      }
      for (const std::uint32_t index : retainedRayIndices) {
        if (index >= rayCount) {
          throw std::out_of_range(std::string(context) + " retained ray index is out of range");
        }
      }
    }
  }
#endif

  std::shared_ptr<const VulkanWavefrontPreparedRayBatch>
  VulkanWavefrontPreparedScene::prepareRays(const std::vector<GpuIntersectionRay>& rays) const {
    auto batch =
      std::shared_ptr<VulkanWavefrontPreparedRayBatch>(new VulkanWavefrontPreparedRayBatch);
    if (rays.empty()) {
      return batch;
    }
    if (rays.size() > std::numeric_limits<std::uint32_t>::max()) {
      throw std::runtime_error("Vulkan prepared wavefront ray batch has too many rays");
    }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    batch->p->sceneLifetime = p;
    batch->p->device = p->device;
    batch->p->rayCount = static_cast<std::uint64_t>(rays.size());
    const VkDeviceSize rayBytes = p->byteCountForRecords<GpuIntersectionRay>(rays.size());
    batch->p->rays = p->createStorageBuffer(rayBytes, rays.data());
    const auto counts = p->countsForRays(rays.size());
    batch->p->counts = p->createStorageBuffer(sizeof(counts), counts.data());
    return batch;
#else
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  std::shared_ptr<const VulkanWavefrontPreparedRayBatch> VulkanWavefrontPreparedScene::compactRays(
    const VulkanWavefrontPreparedRayBatch& sourceRays,
    const std::vector<std::uint32_t>& retainedRayIndices) const {
    return compactRaysTimed(sourceRays, retainedRayIndices).rays;
  }

  VulkanWavefrontRayBatchCompactionResult VulkanWavefrontPreparedScene::compactRaysTimed(
    const VulkanWavefrontPreparedRayBatch& sourceRays,
    const std::vector<std::uint32_t>& retainedRayIndices) const {
    VulkanWavefrontRayBatchCompactionResult result;
    auto batch =
      std::shared_ptr<VulkanWavefrontPreparedRayBatch>(new VulkanWavefrontPreparedRayBatch);
    result.rays = batch;
    if (retainedRayIndices.empty()) {
      return result;
    }

#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    validateRetainedRayIndices(retainedRayIndices, sourceRays.rayCount(),
                               "Vulkan prepared ray-batch compaction");
    if (sourceRays.p->device != p->device || sourceRays.p->sceneLifetime.get() != p.get()) {
      throw std::invalid_argument(
        "Vulkan prepared ray-batch compaction requires a source batch from this scene");
    }
    if (!sourceRays.p->rays.buffer) {
      throw std::runtime_error("Vulkan prepared ray-batch compaction requires source rays");
    }

    batch->p->sceneLifetime = p;
    batch->p->device = p->device;
    batch->p->rayCount = static_cast<std::uint64_t>(retainedRayIndices.size());
    const VkDeviceSize indexBytes =
      p->byteCountForRecords<std::uint32_t>(retainedRayIndices.size());
    const VkDeviceSize rayBytes =
      p->byteCountForRecords<GpuIntersectionRay>(retainedRayIndices.size());

    const auto uploadStart = std::chrono::steady_clock::now();
    detail::VulkanComputeHelper::StorageBuffer retainedIndexBuffer =
      p->createStorageBuffer(indexBytes, retainedRayIndices.data());
    try {
      batch->p->rays = p->createStorageBuffer(rayBytes, nullptr);
      const auto counts = p->countsForRays(retainedRayIndices.size());
      batch->p->counts = p->createStorageBuffer(sizeof(counts), counts.data());
      const auto uploadEnd = std::chrono::steady_clock::now();
      const auto kernelStart = uploadEnd;
      p->dispatchRayCompaction(sourceRays.p->rays, retainedIndexBuffer, batch->p->rays,
                               retainedRayIndices.size());
      const auto kernelEnd = std::chrono::steady_clock::now();
      result.timing.uploadSeconds = detail::secondsBetween(uploadStart, uploadEnd);
      result.timing.kernelSeconds = detail::secondsBetween(kernelStart, kernelEnd);
    } catch (...) {
      retainedIndexBuffer.destroy(p->device);
      throw;
    }
    retainedIndexBuffer.destroy(p->device);
    return result;
#else
    (void)sourceRays;
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  VulkanWavefrontClosestHitKernelResult VulkanWavefrontPreparedScene::runTimedBasicClosestHitKernel(
    const std::vector<GpuIntersectionRay>& rays) const {
    if (rays.empty()) {
      return {};
    }
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return p->runClosest(rays);
#else
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  VulkanWavefrontClosestHitKernelResult VulkanWavefrontPreparedScene::runTimedBasicClosestHitKernel(
    const VulkanWavefrontPreparedRayBatch& rays) const {
    if (rays.rayCount() == 0) {
      return {};
    }
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return p->runClosestPrepared(rays.p->rayCount, rays.p->rays, rays.p->counts);
#else
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  VulkanWavefrontAnyHitKernelResult VulkanWavefrontPreparedScene::runTimedBasicAnyHitKernel(
    const std::vector<GpuIntersectionRay>& rays) const {
    if (rays.empty()) {
      return {};
    }
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return p->runAny(rays);
#else
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }

  VulkanWavefrontAnyHitKernelResult VulkanWavefrontPreparedScene::runTimedBasicAnyHitKernel(
    const VulkanWavefrontPreparedRayBatch& rays) const {
    if (rays.rayCount() == 0) {
      return {};
    }
#if defined(RAYTRACER_ENABLE_VULKAN_WAVEFRONT)
    return p->runAnyPrepared(rays.p->rayCount, rays.p->rays, rays.p->counts);
#else
    throw std::runtime_error("Vulkan wavefront backend is not enabled");
#endif
  }
}
