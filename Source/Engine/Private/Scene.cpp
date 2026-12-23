#include "Scene.hpp"
#include "Assertion.hpp"
#include "TransformPropagationSystem.hpp"
#include "UUIDv4.hpp"

#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"

#include "TaskScheduler.h"
#include "glm/matrix.hpp"
#include "magic_enum/magic_enum.hpp"

namespace Hellfire::Engine
{
Scene::Scene() noexcept
    : m_registry()
    , m_entitiesByUUID()
    , m_uuidGenerator(UUIDv4::createGenerator())
    , m_roots()
    , m_systems()
    , m_graph()
    , m_time()
    , m_fixedTime()
    , m_fixedInput()
    , m_commandBuffers()
    , m_updating(false)
#if defined(HELLFIRE_EDITOR)
    , m_removalEpoch(0)
#endif
#if defined(HELLFIRE_DEBUG)
    , m_ownerThread(std::this_thread::get_id())
    , m_runningPhase(false)
#endif
{
#if defined(HELLFIRE_EDITOR)
    m_registry.storage<RemovedEntityTag>(); // prepare storage in advance while we have single threaded code
#endif

    emplaceSystem<TransformPropagationSystem<SystemUpdatePhase::POST_FIXED_UPDATE>>();
    emplaceSystem<TransformPropagationSystem<SystemUpdatePhase::POST_UPDATE>>();
}

void Scene::verifyStructuralAccess([[maybe_unused]] std::source_location caller) const noexcept
{
#if defined(HELLFIRE_DEBUG)
    HELLFIRE_VERIFY_TERMINATE(std::this_thread::get_id() == m_ownerThread, "{} called from a thread that does not own the scene", caller.function_name());
    HELLFIRE_VERIFY_TERMINATE(!m_runningPhase, "{} called while a phase is running", caller.function_name());
#endif
}

void Scene::runPhase(SystemUpdatePhase phase, const Time& time, const Input& input, enki::TaskScheduler& scheduler) noexcept
{
#if defined(HELLFIRE_DEBUG)
    m_runningPhase = true;
#endif

    m_graph.run(phase, time, input, m_commandBuffers.buffers(), m_systems, scheduler);

#if defined(HELLFIRE_DEBUG)
    m_runningPhase = false;
#endif

    m_commandBuffers.apply(*this);
}

entt::entity Scene::instantiate(const Components::Transform& transform) noexcept
{
    verifyStructuralAccess();

    const UUIDv4 uuid = UUIDv4::generate(m_uuidGenerator);
    HELLFIRE_VERIFY_TERMINATE(!m_entitiesByUUID.contains(uuid), "Entity UUID '{}' is already in use", uuid);

    return createEntityHandle(uuid, transform);
}

entt::entity Scene::instantiate(const UUIDv4& uuid, const Components::Transform& transform) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VALUE(!uuid.isEmpty(), entt::null, "Entity UUID must not be nil");
    HELLFIRE_VERIFY_RETURN_VALUE(!m_entitiesByUUID.contains(uuid), entt::null, "Entity UUID '{}' is already in use", uuid);

    return createEntityHandle(uuid, transform);
}

#if defined(HELLFIRE_EDITOR)
void Scene::markAsRemoved(entt::entity handle) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot mark an entity that no longer exists as removed");

    m_removalEpoch++;
    forEachInSubtree(handle, [this](entt::entity entity) {
        if (!isMarkedAsRemoved(entity))
        {
            m_registry.emplace<RemovedEntityTag>(entity, m_removalEpoch);
        }
    });
}

bool Scene::isMarkedAsRemoved(entt::entity handle) const noexcept
{
    return m_registry.all_of<RemovedEntityTag>(handle);
}

void Scene::restoreRemoved(entt::entity handle) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot restore an entity that no longer exists");
    const RemovedEntityTag* tag = m_registry.try_get<RemovedEntityTag>(handle);
    HELLFIRE_VERIFY_RETURN_VOID(tag != nullptr, "Cannot restore entity '{}' that is not marked as removed", m_registry.get<Components::EntityUUID>(handle).value());
    const entt::entity parent = m_registry.get<Components::Hierarchy>(handle).parent();
    HELLFIRE_VERIFY_RETURN_VOID(parent == entt::null || !isMarkedAsRemoved(parent), "Cannot restore entity '{}' while its parent is marked as removed", m_registry.get<Components::EntityUUID>(handle).value());

    const uint32_t epoch = tag->epoch();
    forEachInSubtree(handle, [this, epoch](entt::entity entity) {
        const RemovedEntityTag* entityTag = m_registry.try_get<RemovedEntityTag>(entity);
        if (entityTag != nullptr && entityTag->epoch() == epoch)
        {
            m_registry.remove<RemovedEntityTag>(entity);
        }
    });
}
#endif

bool Scene::isValid(entt::entity entity) const noexcept
{
    return m_registry.valid(entity);
}

entt::entity Scene::resolve(const EntityReference& entity) const noexcept
{
    switch (entity.kind())
    {
    case EntityReference::Kind::EMPTY:
        return entt::null;
    case EntityReference::Kind::ENTITY:
        return entity.entity();
    case EntityReference::Kind::UUID:
        break;
    }

    const auto it = m_entitiesByUUID.find(entity.uuid());
    if (it == m_entitiesByUUID.end())
    {
        return entt::null;
    }

    return it->second;
}

glm::dmat4 Scene::computeGlobalMatrix(entt::entity handle) const noexcept
{
    glm::dmat4 matrix{1.0};
    for (entt::entity current = handle; current != entt::null; current = m_registry.get<Components::Hierarchy>(current).m_parent)
    {
        matrix = m_registry.get<Components::Transform>(current).model() * matrix;
    }

    return matrix;
}

void Scene::updateGlobalTransforms(entt::entity root) noexcept
{
    glm::dmat4 parentMatrix = computeGlobalMatrix(m_registry.get<Components::Hierarchy>(root).parent());
    entt::entity entity = root;
    while (true)
    {
        const Components::Hierarchy* hierarchy = &m_registry.get<Components::Hierarchy>(entity);
        if (entity != root)
        {
            parentMatrix = m_registry.get<Components::GlobalTransform>(hierarchy->parent()).m_matrix;
        }

        const Components::Transform& transform = m_registry.get<Components::Transform>(entity);
        Components::GlobalTransform& globalTransform = m_registry.get<Components::GlobalTransform>(entity);
        globalTransform.m_matrix = parentMatrix * transform.model();
        globalTransform.m_sourceVersion = transform.version();
        globalTransform.m_version++;

        if (hierarchy->firstChild() != entt::null)
        {
            entity = hierarchy->firstChild();
            continue;
        }

        while (entity != root && hierarchy->nextSibling() == entt::null)
        {
            entity = hierarchy->parent();
            hierarchy = &m_registry.get<Components::Hierarchy>(entity);
        }

        if (entity == root)
        {
            return;
        }

        entity = hierarchy->nextSibling();
    }
}

entt::entity Scene::createEntityHandle(const UUIDv4& uuid, const Components::Transform& transform)
{
    const entt::entity handle = m_registry.create();
    m_entitiesByUUID.emplace(uuid, handle);

    m_registry.emplace<Components::EntityUUID>(handle, uuid);
    m_registry.emplace<Components::Transform>(handle, transform);
    m_registry.emplace<Components::GlobalTransform>(handle, transform.model());
    m_registry.emplace<Components::Hierarchy>(handle);

    link(handle, entt::null, entt::null);

    return handle;
}

void Scene::clear() noexcept
{
    verifyStructuralAccess();

    m_registry.clear();
    m_entitiesByUUID.clear();
    m_roots = Components::Hierarchy{};
}

void Scene::destroy(entt::entity handle) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot destroy an entity that no longer exists");

    unlink(handle);
    forEachInSubtree(handle, [this](entt::entity entity) {
        m_entitiesByUUID.erase(m_registry.get<Components::EntityUUID>(entity).value());
        m_registry.destroy(entity);
    });
}

entt::entity Scene::firstLeaf(entt::entity handle) const noexcept
{
    entt::entity leaf = handle;
    entt::entity child = m_registry.get<Components::Hierarchy>(leaf).firstChild();
    while (child != entt::null)
    {
        leaf = child;
        child = m_registry.get<Components::Hierarchy>(leaf).firstChild();
    }

    return leaf;
}

void Scene::attach(entt::entity handle, entt::entity parentHandle, AttachRule rule) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot attach an entity that no longer exists");
    HELLFIRE_VERIFY_RETURN_VOID(parentHandle == entt::null || isValid(parentHandle), "Cannot attach entity '{}' to a parent that no longer exists", m_registry.get<Components::EntityUUID>(handle).value());

#if defined(HELLFIRE_EDITOR)
    const RemovedEntityTag* tag = m_registry.try_get<RemovedEntityTag>(handle);
    const RemovedEntityTag* parentTag = m_registry.try_get<RemovedEntityTag>(parentHandle);
    HELLFIRE_VERIFY_RETURN_VOID(parentTag == nullptr || tag != nullptr, "Cannot attach entity '{}' to a parent that is marked as removed", m_registry.get<Components::EntityUUID>(handle).value());
    HELLFIRE_VERIFY_RETURN_VOID(parentTag == nullptr || tag->epoch() <= parentTag->epoch(), "Cannot attach entity '{}' to a parent that was marked as removed before it", m_registry.get<Components::EntityUUID>(handle).value());
#endif

    for (entt::entity ancestor = parentHandle; ancestor != entt::null; ancestor = m_registry.get<Components::Hierarchy>(ancestor).parent())
    {
        HELLFIRE_VERIFY_RETURN_VOID(ancestor != handle, "Attaching entity '{}' would make it its own ancestor", m_registry.get<Components::EntityUUID>(handle).value());
    }

    if (rule == AttachRule::KEEP_WORLD && parentHandle != m_registry.get<Components::Hierarchy>(handle).parent())
    {
        const glm::dmat4 localMatrix = glm::inverse(computeGlobalMatrix(parentHandle)) * computeGlobalMatrix(handle);
        const auto localTransform = Components::Transform::fromMatrix(localMatrix);
        HELLFIRE_VERIFY_RETURN_VOID(localTransform.has_value(), "Cannot attach entity '{}' with KEEP_WORLD, its matrix relative to the parent cannot be decomposed: {}", m_registry.get<Components::EntityUUID>(handle).value(), magic_enum::enum_name(localTransform.error()));

        m_registry.get<Components::Transform>(handle) = *localTransform;
    }

    unlink(handle);
    link(handle, parentHandle, entt::null);
}

void Scene::detach(entt::entity handle, AttachRule rule) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot detach an entity that no longer exists");

    if (rule == AttachRule::KEEP_WORLD && m_registry.get<Components::Hierarchy>(handle).parent() != entt::null)
    {
        const auto worldTransform = Components::Transform::fromMatrix(computeGlobalMatrix(handle));
        HELLFIRE_VERIFY_RETURN_VOID(worldTransform.has_value(), "Cannot detach entity '{}' with KEEP_WORLD, its world matrix cannot be decomposed: {}", m_registry.get<Components::EntityUUID>(handle).value(), magic_enum::enum_name(worldTransform.error()));

        m_registry.get<Components::Transform>(handle) = *worldTransform;
    }

    unlink(handle);
    link(handle, entt::null, entt::null);
}

const Components::Hierarchy& Scene::roots() const noexcept
{
    return m_roots;
}

void Scene::link(entt::entity handle, entt::entity parentHandle, entt::entity nextSiblingHandle) noexcept
{
    auto&& hierarchy = m_registry.get<Components::Hierarchy>(handle);
    Components::Hierarchy* parentHierarchy = &m_roots;
    if (parentHandle != entt::null)
    {
        parentHierarchy = &m_registry.get<Components::Hierarchy>(parentHandle);
    }

    entt::entity previousSiblingHandle = parentHierarchy->m_lastChild;
    if (nextSiblingHandle != entt::null)
    {
        Components::Hierarchy& nextSibling = m_registry.get<Components::Hierarchy>(nextSiblingHandle);
        previousSiblingHandle = nextSibling.m_previousSibling;
        nextSibling.m_previousSibling = handle;
    }
    else
    {
        parentHierarchy->m_lastChild = handle;
    }

    if (previousSiblingHandle != entt::null)
    {
        m_registry.get<Components::Hierarchy>(previousSiblingHandle).m_nextSibling = handle;
    }
    else
    {
        parentHierarchy->m_firstChild = handle;
    }

    hierarchy.m_parent = parentHandle;
    hierarchy.m_previousSibling = previousSiblingHandle;
    hierarchy.m_nextSibling = nextSiblingHandle;
    parentHierarchy->m_childCount++;

    updateGlobalTransforms(handle);
}

void Scene::unlink(entt::entity handle) noexcept
{
    auto&& hierarchy = m_registry.get<Components::Hierarchy>(handle);
    Components::Hierarchy* parentHierarchy = &m_roots;
    if (hierarchy.parent() != entt::null)
    {
        parentHierarchy = &m_registry.get<Components::Hierarchy>(hierarchy.parent());
    }

    if (hierarchy.m_previousSibling != entt::null)
    {
        m_registry.get<Components::Hierarchy>(hierarchy.m_previousSibling).m_nextSibling = hierarchy.m_nextSibling;
    }
    else
    {
        parentHierarchy->m_firstChild = hierarchy.m_nextSibling;
    }

    if (hierarchy.m_nextSibling != entt::null)
    {
        m_registry.get<Components::Hierarchy>(hierarchy.m_nextSibling).m_previousSibling = hierarchy.m_previousSibling;
    }
    else
    {
        parentHierarchy->m_lastChild = hierarchy.m_previousSibling;
    }

    parentHierarchy->m_childCount--;
    hierarchy.m_parent = entt::null;
    hierarchy.m_previousSibling = entt::null;
    hierarchy.m_nextSibling = entt::null;
}

const Time& Scene::time() noexcept
{
    verifyStructuralAccess();

    return m_time;
}

void Scene::setTimeScale(double scale) noexcept
{
    verifyStructuralAccess();

    m_time.setScale(scale);
}

void Scene::pause() noexcept
{
    verifyStructuralAccess();

    m_time.pause();
}

void Scene::unpause() noexcept
{
    verifyStructuralAccess();

    m_time.unpause();
}

void Scene::update(std::chrono::nanoseconds unscaledDeltaTime, const Input& input, enki::TaskScheduler& scheduler) noexcept
{
    verifyStructuralAccess();

    HELLFIRE_VERIFY_RETURN_VOID(!m_updating, "Scene::update must not be called while the scene is already updating");
    HELLFIRE_VERIFY_RETURN_VOID(scheduler.GetThreadNum() < scheduler.GetNumTaskThreads(), "Scene::update needs an initialized task scheduler and must be called from one of its threads");

    m_updating = true;
    m_commandBuffers.resize(scheduler.GetNumTaskThreads());

    m_time.advance(unscaledDeltaTime);
    m_fixedInput.accumulate(input);
    if (m_time.isPaused() || m_time.scale() == 0.0)
    {
        m_fixedInput.beginFrame();
    }

    m_fixedTime.setScale(m_time.scale());
    const uint32_t fixedSteps = m_time.takeFixedSteps();
    for (uint32_t step = 0; step < fixedSteps && !m_time.isPaused() && m_time.scale() != 0.0; step++)
    {
        m_fixedTime.advanceFixedStep();
        runPhase(SystemUpdatePhase::FIXED_UPDATE, m_fixedTime, m_fixedInput, scheduler);
        runPhase(SystemUpdatePhase::POST_FIXED_UPDATE, m_fixedTime, m_fixedInput, scheduler);
        m_fixedInput.beginFrame();
    }

    runPhase(SystemUpdatePhase::UPDATE, m_time, input, scheduler);
    runPhase(SystemUpdatePhase::POST_UPDATE, m_time, input, scheduler);
    m_updating = false;
}
} // namespace Hellfire::Engine
