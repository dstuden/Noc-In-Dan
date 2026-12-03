#pragma once

#include <cstdint>
#include <glm/glm.hpp>

#include "Layers.hh"
#include "Tomos/core/scene/TSceneNode.hh"
#include "Tomos/systems/physics/TColliderComponent.hh"
#include "Tomos/systems/physics/TRigidBodyComponent.hh"

namespace NocInDan
{
    inline Tomos::TColliderComponent& addStaticCollider( Tomos::TSceneNode& p_node, Tomos::TColliderShape p_shape )
    {
        auto& col   = p_node.emplaceComponent<Tomos::TColliderComponent>();
        col.m_shape = p_shape;
        col.m_layer = Layer::g_static;
        col.m_mask  = Layer::g_player | Layer::g_dynamic;
        return col;
    }

    inline void makeStaticBox( Tomos::TSceneNode& p_node, const glm::vec3& p_center, const glm::vec3& p_size )
    {
        p_node.m_transform.setTranslation( p_center );
        p_node.m_transform.setScale( p_size );
        addStaticCollider( p_node, Tomos::TColliderShape::Box ).m_halfExtents = { 0.5f, 0.5f, 0.5f };
    }

    inline void makeStaticCylinder( Tomos::TSceneNode& p_node, float p_radius, float p_halfHeight )
    {
        auto& col        = addStaticCollider( p_node, Tomos::TColliderShape::Cylinder );
        col.m_radius     = p_radius;
        col.m_halfHeight = p_halfHeight;
    }

    inline Tomos::TRigidBodyComponent& makeDynamicSphere( Tomos::TSceneNode& p_node, float p_radius, uint32_t p_layer )
    {
        auto& body = p_node.emplaceComponent<Tomos::TRigidBodyComponent>();
        body.setMass( 1.0f );
        body.m_linearDamping = 0.0f;
        body.m_restitution   = 0.0f;

        auto& col    = p_node.emplaceComponent<Tomos::TColliderComponent>();
        col.m_shape  = Tomos::TColliderShape::Sphere;
        col.m_radius = p_radius;
        col.m_layer  = p_layer;
        col.m_mask   = Layer::g_default | Layer::g_static | Layer::g_dynamic | ( p_layer == Layer::g_player ? 0u : Layer::g_player );
        return body;
    }
}
