#define NOMINMAX
#include "CollisionHandler.hpp"
#include "../../Entities/Player/player.hpp"

static XMVECTOR ClosestPointOnSegment(XMVECTOR A, XMVECTOR B, XMVECTOR P) {
	XMVECTOR AB = B - A;
	float t = XMVectorGetX(XMVector3Dot(P - A, AB)) / XMVectorGetX(XMVector3Dot(AB, AB));
	t = std::clamp(t, 0.0f, 1.0f);
	return A + AB * t;
}

static XMVECTOR FindClosestPointOnTriangle(XMVECTOR V0, XMVECTOR V1, XMVECTOR V2, XMVECTOR P) {

	// so the code here i found on an old ass website so.. barycentric coordinates.. enjoy !
	// we're using barycentric coords here.. my guess is as good as yours.
	XMVECTOR N = XMVector3Normalize(XMVector3Cross(V1 - V0, V2 - V0));
	float distToPlane = XMVectorGetX(XMVector3Dot(P - V0, N));
	XMVECTOR P_proj = P - N * distToPlane;

	// check if projection is inside triangle
	XMVECTOR v0 = V1 - V0, v1 = V2 - V0, v2 = P_proj - V0;
	float dot00 = XMVectorGetX(XMVector3Dot(v0, v0));
	float dot01 = XMVectorGetX(XMVector3Dot(v0, v1));
	float dot11 = XMVectorGetX(XMVector3Dot(v1, v1));
	float dot20 = XMVectorGetX(XMVector3Dot(v2, v0));
	float dot21 = XMVectorGetX(XMVector3Dot(v2, v1));
	float denom = dot00 * dot11 - dot01 * dot01;

	if (fabs(denom) < 1e-6f) return V0; // degenerate triangle

	float v = (dot11 * dot20 - dot01 * dot21) / denom;
	float w = (dot00 * dot21 - dot01 * dot20) / denom;
	float u = 1.0f - v - w;

	if (u >= -1e-6f && v >= -1e-6f && w >= -1e-6f && u + v + w <= 1.0f + 1e-6f) { // it IS inside
		return P_proj;
	}

	// outside - find closest point on edges
	XMVECTOR edgePoints[3] = {
		ClosestPointOnSegment(V0, V1, P_proj),
		ClosestPointOnSegment(V1, V2, P_proj),
		ClosestPointOnSegment(V2, V0, P_proj)
	};

	float distSq[3] = {
		XMVectorGetX(XMVector3Dot(edgePoints[0] - P_proj, edgePoints[0] - P_proj)),
		XMVectorGetX(XMVector3Dot(edgePoints[1] - P_proj, edgePoints[1] - P_proj)),
		XMVectorGetX(XMVector3Dot(edgePoints[2] - P_proj, edgePoints[2] - P_proj))
	};

	int best = 0;
	if (distSq[1] < distSq[0]) best = 1;
	if (distSq[2] < distSq[best]) best = 2;

	return edgePoints[best];
}


static CollisionInfo GetCapsuleTriangleDist(
	XMVECTOR vB, XMVECTOR vT, float radius,
	XMVECTOR V0, XMVECTOR V1, XMVECTOR V2) {

	CollisionInfo info;

	// find closest point on triangle to capsule segment
	XMVECTOR closestTriPoint = FindClosestPointOnTriangle(V0, V1, V2, (vB + vT) * 0.5f);

	// find closest point on capsule segment to that point
	XMVECTOR closestCapPoint = ClosestPointOnSegment(vB, vT, closestTriPoint);

	XMVECTOR delta = closestCapPoint - closestTriPoint;
	float distSq = XMVectorGetX(XMVector3Dot(delta, delta));
	float radiusSq = radius * radius;

	if (distSq < radiusSq) {
		info.Hit = true;
		float dist = sqrtf(distSq);
		info.Normal = dist > 0.0001f ? delta / dist : XMVectorSet(0, 1, 0, 0);
		info.Depth = radius - dist;
		info.point = closestTriPoint;
	}

	return info;
}


static void Triangle_TraverseBVHCollect(Mesh& mesh, unsigned int NodeIndex,
    XMVECTOR vB, XMVECTOR vT, float radius,
    XMMATRIX WorldMat, float worldScale, CollisionResult& result)
{
    BVHNode& Node = mesh.BVHNodes[NodeIndex];

    XMVECTOR boxMin = XMLoadFloat3(&Node.Min);
    XMVECTOR boxMax = XMLoadFloat3(&Node.Max);

    XMVECTOR closestOnCapsule = ClosestPointOnSegment(vB, vT, (boxMin + boxMax) * 0.5f);
    XMVECTOR closestOnBox = XMVectorMax(boxMin, XMVectorMin(closestOnCapsule, boxMax));
    XMVECTOR delta = closestOnCapsule - closestOnBox;
    float distSq = XMVectorGetX(XMVector3Dot(delta, delta));

    if (distSq > radius * radius) return;

    if (Node.count > 0) {
        for (int i = 0; i < Node.count; i++) {
            uint32_t i0 = mesh.indices[(Node.index + i) * 3 + 0];
            uint32_t i1 = mesh.indices[(Node.index + i) * 3 + 1];
            uint32_t i2 = mesh.indices[(Node.index + i) * 3 + 2];

            XMVECTOR V0 = XMLoadFloat3((XMFLOAT3*)&mesh.vertices[i0].xyz);
            XMVECTOR V1 = XMLoadFloat3((XMFLOAT3*)&mesh.vertices[i1].xyz);
            XMVECTOR V2 = XMLoadFloat3((XMFLOAT3*)&mesh.vertices[i2].xyz);

            CollisionInfo triCollision = GetCapsuleTriangleDist(vB, vT, radius, V0, V1, V2);
            if (triCollision.Hit) {
                // world to local
                float worldDepth = triCollision.Depth * worldScale;

                XMVECTOR worldNormal = XMVector3Normalize(XMVector3TransformNormal(triCollision.Normal, WorldMat));
                float normalY = XMVectorGetY(worldNormal);
                
                if (normalY > 0.7f) {
                    if (worldDepth > result.groundDepth) {
                        result.groundDepth = worldDepth;
                        result.groundNormal = triCollision.Normal;
                        result.groundWorldNormal = worldNormal;
                        result.hitGround = true;
                    }
                }
                else {
                    if (worldDepth > result.wallDepth) {
                        result.wallDepth = worldDepth;
                        result.wallNormal = triCollision.Normal;
                        result.wallWorldNormal = worldNormal;
                        result.hitWall = true;
                    }
                }
            }
        }
        return;
    }

    if (Node.left != -1) Triangle_TraverseBVHCollect(mesh, Node.left, vB, vT, radius, WorldMat, worldScale, result);
    if (Node.right != -1) Triangle_TraverseBVHCollect(mesh, Node.right, vB, vT, radius, WorldMat, worldScale, result);
}


Collider TransformAABBToWorld(const Collider& col, CXMMATRIX worldMat) {
    XMVECTOR offset = XMLoadFloat3(&col.Offset);
    XMVECTOR localMin = XMLoadFloat3(&col.Min) + offset;
    XMVECTOR localMax = XMLoadFloat3(&col.Max) + offset;

    XMFLOAT3 mn, mx;
    XMStoreFloat3(&mn, localMin);
    XMStoreFloat3(&mx, localMax);

    XMVECTOR corners[8] = {
        XMVectorSet(mn.x, mn.y, mn.z, 1.0f),
        XMVectorSet(mx.x, mn.y, mn.z, 1.0f),
        XMVectorSet(mn.x, mx.y, mn.z, 1.0f),
        XMVectorSet(mx.x, mx.y, mn.z, 1.0f),
        XMVectorSet(mn.x, mn.y, mx.z, 1.0f),
        XMVectorSet(mx.x, mn.y, mx.z, 1.0f),
        XMVectorSet(mn.x, mx.y, mx.z, 1.0f),
        XMVectorSet(mx.x, mx.y, mx.z, 1.0f)
    };

    XMVECTOR wMin = XMVectorReplicate(FLT_MAX);
    XMVECTOR wMax = XMVectorReplicate(-FLT_MAX);

    for (int i = 0; i < 8; i++) {
        XMVECTOR wc = XMVector3TransformCoord(corners[i], worldMat);
        wMin = XMVectorMin(wMin, wc);
        wMax = XMVectorMax(wMax, wc);
    }

    Collider out;
    XMStoreFloat3(&out.Min, wMin);
    XMStoreFloat3(&out.Max, wMax);
    return out;
}

CollisionInfo AABBCollide(Collider& A, Collider& B) {
    CollisionInfo tar;
    
    if (A.Min.x > B.Max.x || B.Min.x > A.Max.x ||
        A.Min.y > B.Max.y || B.Min.y > A.Max.y ||
        A.Min.z > B.Max.z || B.Min.z > A.Max.z) {
        tar.Hit = false;
        return tar;
    };

    tar.Id = "(.Y.)"; // idk what to put here, cant really have an ID for a Entity vs Entity collision  
    tar.Hit = true;
    return tar;
}

void CollisionHandler::ResolveEntities(Entity& target, const std::vector<Entity*>& entities, XMFLOAT3& vel, bool& grounded, float dt) {
    grounded = false;
	 
	XMVECTOR originalPos = XMLoadFloat3(&target.transf.position);
	XMVECTOR totalOffset = XMVectorZero();

	const float GROUND_ANGLE = 0.7f;
	const float SKIN = 0.005f;
	const int MAX_ITERATIONS = 5;

	XMVECTOR groundNormal = XMVectorSet(0, 1, 0, 0);
	for (int i = 0; i < MAX_ITERATIONS; i++) {
		CollisionResult result; 
		bool anyHit = false;

		for (const auto& entity : entities) {
			if (entity->colliders.empty()) continue;

			XMMATRIX WorldMat = entity->GetWorldMat();
			XMMATRIX invWorld = XMMatrixInverse(nullptr, WorldMat);
			XMMATRIX invTransWorld = XMMatrixTranspose(invWorld);

			// average the scales because of that damn bug where if you scale the entity
			// past like 5.0f the collision becomes exagerated
			float invSx = XMVectorGetX(XMVector3Length(invWorld.r[0]));
			float invSy = XMVectorGetX(XMVector3Length(invWorld.r[1]));
			float invSz = XMVectorGetX(XMVector3Length(invWorld.r[2]));
			float invScale = (invSx + invSy + invSz) * (1.0f / 3.0f);
			if (invScale < 1e-6f) invScale = 1.0f;

			float worldScale = 1.0f / invScale;

			for (const auto& collider : entity->colliders) {
                if (collider.Suppress) continue;
				if (collider.Type == CollisionType::Box)
				{
					for (Collider& targetCollider : target.colliders) {

						Collider entityBox = TransformAABBToWorld(collider, WorldMat);
						Collider targetBox = TransformAABBToWorld(targetCollider, target.GetWorldMat());
						
						CollisionInfo test = AABBCollide(targetBox, entityBox);
						if (test.Hit) {

						}
						else {

						}
					}
				}
				else if (collider.Type == CollisionType::TriangleMesh)
				{
					for (auto& Mesh : entity->GetModel()->mesh) {
						
						for (const auto& targetCollider : target.colliders) {
                            if (targetCollider.Suppress || targetCollider.NoPush) continue;

							float localRadius = targetCollider.radius * invScale;

							XMVECTOR worldBase = XMLoadFloat3(&targetCollider.base) + totalOffset;
							XMVECTOR worldTip = XMLoadFloat3(&targetCollider.tip) + totalOffset;

							XMVECTOR localBase = XMVector3TransformCoord(worldBase, invWorld);
							XMVECTOR localTip = XMVector3TransformCoord(worldTip, invWorld);


							Triangle_TraverseBVHCollect(Mesh, 0, localBase, localTip, localRadius, invTransWorld, worldScale, result);
							if (result.hitGround || result.hitWall) {
								anyHit = true;
							}
						}
					}
                }

			}
		}
		if (!anyHit) break;
		if (result.hitGround && result.groundDepth > 0.001f) {
			totalOffset = totalOffset + result.groundWorldNormal * result.groundDepth;
			groundNormal = result.groundWorldNormal;
			grounded = true;
		}

		if (result.hitWall && result.wallDepth > 0.001f) {
			if (XMVectorGetY(result.wallWorldNormal) <= GROUND_ANGLE || !result.hitGround) {
				totalOffset = totalOffset + result.wallWorldNormal * result.wallDepth;
			}
		}

	}

	XMStoreFloat3(&target.transf.position, originalPos + totalOffset);
	XMVECTOR velocity = XMLoadFloat3(&vel);

	if (grounded) {
		float velIntoGround = XMVectorGetX(XMVector3Dot(velocity, groundNormal));
		if (velIntoGround < 0) {
			velocity = velocity - groundNormal * velIntoGround;
		}

		if (XMVectorGetY(velocity) < 0) {
			velocity = XMVectorSetY(velocity, 0);
		}

		float speed = XMVectorGetX(XMVector3Length(velocity));
		if (speed > 0) {
			float drop = speed * 10.0f * dt;
			float newspeed = std::max(0.0f, speed - drop);
			velocity = velocity * (newspeed / speed);
		}
	}
	else {
		velocity = XMVectorSetY(velocity, XMVectorGetY(velocity) - GRAVITY_STR * dt);
		velocity = velocity * 0.98f;
	}

    XMStoreFloat3(&vel, velocity);

	XMVECTOR newPos = XMLoadFloat3(&target.transf.position) + velocity * dt;
	XMStoreFloat3(&target.transf.position, newPos);


}

void CollisionHandler::ResolvePlayer(Player& player, const std::vector<Entity*>& entities, float dt) {
    if (entities.empty()) return;
    
    const int MAX_ITERATIONS = 5;
    const float GROUND_ANGLE = 0.7f;
    const float SKIN = 0.005f;

    XMVECTOR originalPos = XMLoadFloat3(&player.transf.position);
    XMVECTOR totalOffset = XMVectorZero();

    player.grounded = false;
    XMVECTOR groundNormal = XMVectorSet(0, 1, 0, 0);
    
    bool hitThisFrame = false;
    std::string activeId = "N/A";

    for (int iter = 0; iter < MAX_ITERATIONS; iter++) {
        CollisionResult result;
        bool anyHit = false;

        for (auto* entity : entities) {
            if (!entity || entity->colliders.empty()) continue;

            XMMATRIX WorldMat = entity->GetWorldMat();
            XMMATRIX invWorld = XMMatrixInverse(nullptr, WorldMat);
            XMMATRIX invTransWorld = XMMatrixTranspose(invWorld);

            // average the scales because of that damn bug where if you scale the entity
            // past like 5.0f the collision becomes exagerated
            float invSx = XMVectorGetX(XMVector3Length(invWorld.r[0]));
            float invSy = XMVectorGetX(XMVector3Length(invWorld.r[1]));
            float invSz = XMVectorGetX(XMVector3Length(invWorld.r[2]));
            float invScale = (invSx + invSy + invSz) * (1.0f / 3.0f);
            if (invScale < 1e-6f) invScale = 1.0f;

            float worldScale = 1.0f / invScale;

            Capsule cap = player.GetCollider();
            float localRadius = cap.radius * invScale;

            XMVECTOR worldBase = XMLoadFloat3(&cap.base) + totalOffset;
            XMVECTOR worldTip = XMLoadFloat3(&cap.tip) + totalOffset;

            XMVECTOR localBase = XMVector3TransformCoord(worldBase, invWorld);
            XMVECTOR localTip = XMVector3TransformCoord(worldTip, invWorld);

            for (const auto& collider : entity->colliders) {
                if (collider.Suppress) continue;
                std::string fid = entity->Name + "[" + collider.Id + "]";

                if (collider.Type == CollisionType::Box) {
                    XMVECTOR boxOffset = XMLoadFloat3(&collider.Offset);
                    XMVECTOR boxMin = XMLoadFloat3(&collider.Min) + boxOffset;
                    XMVECTOR boxMax = XMLoadFloat3(&collider.Max) + boxOffset;

                    XMVECTOR closestOnCap = ClosestPointOnSegment(localBase, localTip, (boxMin + boxMax) * 0.5f);
                    XMVECTOR closestOnBox = XMVectorMax(boxMin, XMVectorMin(closestOnCap, boxMax));
                    XMVECTOR delta = closestOnCap - closestOnBox;
                    float distSq = XMVectorGetX(XMVector3Dot(delta, delta));

                    if (distSq < localRadius * localRadius) {
                        float dist = sqrtf(distSq);
                        XMVECTOR normal = dist > 0.0001f ? delta / dist : XMVectorSet(0, 1, 0, 0);

                        // local to world
                        float localDepth = localRadius - dist;
                        float worldDepth = std::max(0.0f, (localDepth * worldScale) - SKIN);

                        XMVECTOR worldNormal = XMVector3Normalize(XMVector3TransformNormal(normal, invTransWorld));
                        float normalY = XMVectorGetY(worldNormal);

                        hitThisFrame = true;
                        
                        activeId = fid;
                        if (!collider.NoPush) {

                            anyHit = true;
                            if (normalY > GROUND_ANGLE) {
                                if (worldDepth > result.groundDepth) {
                                    activeId = fid;

                                    result.groundDepth = worldDepth;
                                    result.groundNormal = normal;
                                    result.groundWorldNormal = worldNormal;
                                    result.hitGround = true;
                                }
                            }
                            else {
                                if (worldDepth > result.wallDepth) {
                                    activeId = fid;

                                    result.wallDepth = worldDepth;
                                    result.wallNormal = normal;
                                    result.wallWorldNormal = worldNormal;
                                    result.hitWall = true;
                                }
                            }
                        }
                    }
                }
                else if (collider.Type == CollisionType::TriangleMesh) {
                    if (!entity->GetModel()) continue;

                        /*
                        for (auto& Mesh : entity->GetModel()->mesh) {
                            if (Mesh.BVHNodes.empty()) continue;

                            Triangle_TraverseBVHCollect(Mesh, 0, localBase, localTip, localRadius, invTransWorld, worldScale, result, collider.Id, entity->Name);
                            if (result.hitGround || result.hitWall) {
                                activeId = fid;

                                anyHit = true;
                                hitThisFrame = true;
                            }
                        }
                        */

                    if (collider.NoPush) {
                        CollisionResult suppressedRes;
                        suppressedRes.groundDepth = -1.0f;
                        suppressedRes.wallDepth = -1.0f;

                        for (auto& Mesh : entity->GetModel()->mesh) {
                            if (Mesh.BVHNodes.empty()) continue;
                            Triangle_TraverseBVHCollect(Mesh, 0, localBase, localTip, localRadius, invTransWorld, worldScale, suppressedRes);
                            if (suppressedRes.hitGround || suppressedRes.hitWall) {
                                hitThisFrame = true;
                                activeId = fid;
                            }
                        }

                    }
                    else {
                        float prevGroundDepth = result.groundDepth;
                        float prevWallDepth = result.wallDepth;

                        for (auto& Mesh : entity->GetModel()->mesh) {
                            if (Mesh.BVHNodes.empty()) continue;
                            Triangle_TraverseBVHCollect(Mesh, 0, localBase, localTip, localRadius, invTransWorld, worldScale, result);
                        }

                        if (result.groundDepth > prevGroundDepth || result.wallDepth > prevWallDepth) {
                            anyHit = true;
                            hitThisFrame = true;
                            activeId = fid;
                        }
                    }
                }
            }
        }

        if (!anyHit) break;


        if (result.hitGround && result.groundDepth > 0.001f) {
            totalOffset = totalOffset + result.groundWorldNormal * result.groundDepth;
            groundNormal = result.groundWorldNormal;
            player.grounded = true;
        }

        if (result.hitWall && result.wallDepth > 0.001f) {
            if (XMVectorGetY(result.wallWorldNormal) <= GROUND_ANGLE || !result.hitGround) {
                totalOffset = totalOffset + result.wallWorldNormal * result.wallDepth;
            }
        }
    }
    
    this->Info.Hit = hitThisFrame;
	this->Info.Id = hitThisFrame ? activeId : "N/A";

    XMStoreFloat3(&player.transf.position, originalPos + totalOffset);
    XMVECTOR velocity = XMLoadFloat3(&player.velocity);

    if (player.grounded) {
        float velIntoGround = XMVectorGetX(XMVector3Dot(velocity, groundNormal));
        if (velIntoGround < 0) {
            velocity = velocity - groundNormal * velIntoGround;
        }

        if (XMVectorGetY(velocity) < 0) {
            velocity = XMVectorSetY(velocity, 0);
        }

        float speed = XMVectorGetX(XMVector3Length(velocity));
        if (speed > 0) {
            float drop = speed * 10.0f * dt;
            float newspeed = std::max(0.0f, speed - drop);
            velocity = velocity * (newspeed / speed);
        }
    }
    else {
        velocity = XMVectorSetY(velocity, XMVectorGetY(velocity) - GRAVITY_STR * dt);
        velocity = velocity * 0.98f;
    }

    XMStoreFloat3(&player.velocity, velocity);

    XMVECTOR newPos = XMLoadFloat3(&player.transf.position) + velocity * dt;
    XMStoreFloat3(&player.transf.position, newPos);
    
    player.UpdateCapsule();
}



static void Ray_TraverseBVHCollect(const Ray& ray, const Mesh& mesh, unsigned int NodeIndex, float& closestT, RaycastHit& out) {
    if (NodeIndex >= mesh.BVHNodes.size()) return;
    const BVHNode& Node = mesh.BVHNodes[NodeIndex];

    // this "should" prevent division by zero on axis aligned rays
    float invDirX = 1.0f / (fabsf(ray.dir.x) < 1e-8f ? 1e-8f : ray.dir.x);
    float invDirY = 1.0f / (fabsf(ray.dir.y) < 1e-8f ? 1e-8f : ray.dir.y);
    float invDirZ = 1.0f / (fabsf(ray.dir.z) < 1e-8f ? 1e-8f : ray.dir.z);

    // first AABB vs slab test
    float tx1 = (Node.Min.x - ray.origin.x) * invDirX;
    float tx2 = (Node.Max.x - ray.origin.x) * invDirX;
    float tmin = std::min(tx1, tx2);
    float tmax = std::max(tx1, tx2);

    float ty1 = (Node.Min.y - ray.origin.y) * invDirY;
    float ty2 = (Node.Max.y - ray.origin.y) * invDirY;
    tmin = std::max(tmin, std::min(ty1, ty2));
    tmax = std::min(tmax, std::max(ty1, ty2));

    float tz1 = (Node.Min.z - ray.origin.z) * invDirZ;
    float tz2 = (Node.Max.z - ray.origin.z) * invDirZ;
    tmin = std::max(tmin, std::min(tz1, tz2));
    tmax = std::min(tmax, std::max(tz1, tz2));

    // prune branch if ray misses AABB or AABB is behind our current closest hit
    if (tmax < std::max(0.0f, tmin) || tmin > closestT) {
        return;
    }

    // leaf node and a big thanks to my G Möller-Trumbore 
    if (Node.count > 0) {
        const XMVECTOR vOrigin = XMLoadFloat3(&ray.origin);
        const XMVECTOR vDir = XMLoadFloat3(&ray.dir);

        for (int i = 0; i < Node.count; i++) {
            uint32_t i0 = mesh.indices[(Node.index + i) * 3 + 0];
            uint32_t i1 = mesh.indices[(Node.index + i) * 3 + 1];
            uint32_t i2 = mesh.indices[(Node.index + i) * 3 + 2];

            const XMVECTOR v0 = XMLoadFloat3((XMFLOAT3*)&mesh.vertices[i0].xyz);
            const XMVECTOR v1 = XMLoadFloat3((XMFLOAT3*)&mesh.vertices[i1].xyz);
            const XMVECTOR v2 = XMLoadFloat3((XMFLOAT3*)&mesh.vertices[i2].xyz);

            const XMVECTOR edge1 = v1 - v0;
            const XMVECTOR edge2 = v2 - v0;

            const XMVECTOR T = vOrigin - v0;
            const XMVECTOR P = XMVector3Cross(vDir, edge2);
            const XMVECTOR Q = XMVector3Cross(T, edge1);

            float determinant = XMVectorGetX(XMVector3Dot(edge1, P));
            if (fabsf(determinant) < 1e-8f) continue;

            float invDet = 1.0f / determinant;

            float u = XMVectorGetX(XMVector3Dot(T, P)) * invDet;
            if (u < 0.0f || u > 1.0f) continue;

            float v = XMVectorGetX(XMVector3Dot(vDir, Q)) * invDet;
            if (v < 0.0f || (u + v) > 1.0f) continue;

            float t = XMVectorGetX(XMVector3Dot(edge2, Q)) * invDet;

            if (t > 0.001f && t < closestT) {
                closestT = t;
                out.hit = true;

                out.length = t;
                XMStoreFloat3(&out.point, ray.At(t));

                XMVECTOR normVec = XMVector3Normalize(XMVector3Cross(edge1, edge2));
                XMStoreFloat3(&out.normal, normVec);
            }
        }
        return;
    }

    // moving on to the children, i bet you'd hear that on the island
    if (Node.left != -1) Ray_TraverseBVHCollect(ray, mesh, Node.left, closestT, out);
    if (Node.right != -1) Ray_TraverseBVHCollect(ray, mesh, Node.right, closestT, out);
}

RaycastHit CollisionHandler::Raycast(Ray& ray, const std::vector<Entity*>& entities) {
    RaycastHit out;
    float closestT = ray.maxLength;

    for (auto* entity : entities) {
        if (!entity || entity->colliders.empty()) continue;

        XMMATRIX World = entity->GetWorldMat();
        XMMATRIX invWorld = XMMatrixInverse(nullptr, World);

        XMVECTOR localOrigin = XMVector3TransformCoord(XMLoadFloat3(&ray.origin), invWorld);
        XMVECTOR localDir = XMVector3TransformNormal(XMLoadFloat3(&ray.dir), invWorld);

        float dirLength = XMVectorGetX(XMVector3Length(localDir));
        if (dirLength < 1e-6f) continue;

        localDir = localDir / dirLength; // normalize it

        Ray localRay;
        XMStoreFloat3(&localRay.dir, localDir);
        XMStoreFloat3(&localRay.origin, localOrigin);

        localRay.maxLength = closestT * dirLength;
        float localClosestT = localRay.maxLength;

        for (const auto& collider : entity->colliders) {
            if (collider.Suppress) continue;

            if (collider.Type == CollisionType::Box) {
                // TODO: probably wont do cuz im too lazy and ahhhhh too lazy
            }
            else if (collider.Type == CollisionType::TriangleMesh) {
                if (!entity->GetModel()) continue;

                for (auto& mesh : entity->GetModel()->mesh) {
                    if (mesh.BVHNodes.empty()) continue;

                    RaycastHit localHit;
                    Ray_TraverseBVHCollect(localRay, mesh, 0, localClosestT, localHit);

                    if (localHit.hit) {
                        float worldHitT = localHit.length / dirLength;

                        if (worldHitT < closestT) {
                            closestT = worldHitT;
                            localClosestT = localHit.length;
                            out.hit = true;
                            out.length = worldHitT;

                            XMVECTOR worldPoint = XMVector3TransformCoord(XMLoadFloat3(&localHit.point), World);
                            XMStoreFloat3(&out.point, worldPoint);

                            XMMATRIX invTransfWorld = XMMatrixTranspose(invWorld);
                            XMVECTOR WorldNormal = XMVector3Normalize(XMVector3TransformNormal(XMLoadFloat3(&localHit.normal), invTransfWorld));
                            XMStoreFloat3(&out.normal, WorldNormal);
                        }
                    }
                }
            }
        }
    }
    return out;
}
