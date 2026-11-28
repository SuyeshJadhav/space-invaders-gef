#include <space_invaders/world.hpp>

#include <algorithm>
#include <vector>

namespace invaders {

void InvadersWorld::spawnEffect(engine::Scene &scene, EffectKind kind, glm::vec2 position,
                               glm::vec2 size, std::int64_t tick) {
  if (effectList_.size() >= cfg_.maxEffects || effects_.full())
    return;
  const bool blast = kind == EffectKind::AlienBlast;
  const auto duration = blast ? cfg_.alienBlastTicks : cfg_.puffTicks;
  const auto color = blast ? engine::Color{255, 255, 255, 255} : engine::Color{255, 200, 120, 255};
  const auto entity = scene.createEntity();
  Effect *effect = nullptr;
  try {
    scene.transform(entity).position = position;
    scene.addShape(entity, makeShape(size, color, blast ? sprites_.alienBlast : std::nullopt));
    effect = effects_.create(Effect{kind, entity, tick + duration});
    effectList_.push_back(effect);
  } catch (...) {
    effects_.destroy(effect);
    scene.destroyEntity(entity);
    throw;
  }
}

void InvadersWorld::clearEffects(engine::Scene &scene) {
  for (Effect *effect : effectList_) {
    scene.destroyEntity(effect->entity);
    effects_.destroy(effect);
  }
  effectList_.clear();
}

void InvadersWorld::updateEffects(engine::Scene &scene, std::int64_t tick) {
  std::erase_if(effectList_, [&](Effect *effect) {
    if (tick < effect->expiresAt)
      return false;
    scene.destroyEntity(effect->entity);
    effects_.destroy(effect);
    return true;
  });
}

void InvadersWorld::updatePlayerBlowUp(engine::Scene &scene, std::int64_t tick) {
  if (turretAlive_ || turret_ == 0)
    return;
  auto *shape = scene.getShape(turret_);
  if (!shape)
    return;
  if (tick >= blowUpUntil_) {
    scene.removeShape(turret_);
    return;
  }
  const auto elapsed = cfg_.playerBlowUpTicks - (blowUpUntil_ - tick);
  const auto frameTicks = std::max<std::int64_t>(1, cfg_.blowUpFrameTicks);
  shape->flipX = (elapsed / frameTicks) % 2 != 0;
  if (!shape->texture) // Solid rectangles need a colour change for the frame swap to show.
    shape->color.g = shape->flipX ? 160 : 80;
}

} // namespace invaders
