#pragma once

#include <engine/entity.hpp>
#include <engine/memory/objectAllocator.hpp>

#include <unordered_map>
#include <vector>

#ifdef INVADERS_TEST_SPAWN_REGISTRATION
#include <new>
#endif

namespace invaders::detail {

#ifdef INVADERS_TEST_SPAWN_REGISTRATION
// Test hook: zero disables injection. A positive count throws at that registration.
inline thread_local int registrationsUntilFailure = 0;
#endif

inline void beforeSpawnRegistration() {
#ifdef INVADERS_TEST_SPAWN_REGISTRATION
  if (registrationsUntilFailure > 0 && --registrationsUntilFailure == 0)
    throw std::bad_alloc{};
#endif
}

template <class T, class AttachComponents>
void spawnRegistered(engine::Scene &scene, engine::memory::objectAllocator<T> &allocator,
                     std::vector<T *> &list, std::unordered_map<engine::EntityId, T *> &byEntity,
                     T object, AttachComponents attachComponents) {
  const auto entity = scene.createEntity();
  T *live = nullptr;
  bool listed = false;
  try {
    attachComponents(entity);
    object.entity = entity;
    live = allocator.create(object);
    beforeSpawnRegistration();
    list.push_back(live);
    listed = true;
    beforeSpawnRegistration();
    byEntity.emplace(entity, live);
  } catch (...) {
    if (listed)
      list.pop_back();
    allocator.destroy(live);
    scene.destroyEntity(entity);
    throw;
  }
}

} // namespace invaders::detail
