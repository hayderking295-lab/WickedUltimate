#pragma once

// CPU-side mesh editing primitives for Wicked Ultimate.
// This header deliberately does not own GPU resources or mutate MeshComponent
// directly. The editor can snapshot vertex_positions for undo, call these
// operations, then rebuild/update render data through the engine's normal path.

#include "CommonInclude.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace wi::meshops
{
	enum class SculptMode
	{
		Draw,
		Inflate,
		Smooth,
		Flatten,
		Crease,
	};

	struct SculptSettings
	{
		SculptMode mode = SculptMode::Draw;
		float radius = 0.5f;
		float strength = 0.25f;
		float falloff = 2.0f;
		float flatten_offset = 0.0f;
	};

	inline bool IsFinite(const XMFLOAT3& v)
	{
		return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
	}

	inline float Dot(const XMFLOAT3& a, const XMFLOAT3& b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z;
	}

	inline XMFLOAT3 Add(const XMFLOAT3& a, const XMFLOAT3& b)
	{
		return { a.x + b.x, a.y + b.y, a.z + b.z };
	}

	inline XMFLOAT3 Subtract(const XMFLOAT3& a, const XMFLOAT3& b)
	{
		return { a.x - b.x, a.y - b.y, a.z - b.z };
	}

	inline XMFLOAT3 Multiply(const XMFLOAT3& v, float s)
	{
		return { v.x * s, v.y * s, v.z * s };
	}

	inline float LengthSquared(const XMFLOAT3& v)
	{
		return Dot(v, v);
	}

	inline XMFLOAT3 NormalizeOrZero(const XMFLOAT3& v)
	{
		const float length_sq = LengthSquared(v);
		if (!std::isfinite(length_sq) || length_sq <= 1e-20f)
			return { 0, 0, 0 };
		return Multiply(v, 1.0f / std::sqrt(length_sq));
	}

	inline float BrushWeight(float distance, const SculptSettings& settings)
	{
		if (!(settings.radius > 0) || !std::isfinite(distance) || distance >= settings.radius)
			return 0;

		const float t = std::clamp(1.0f - distance / settings.radius, 0.0f, 1.0f);
		const float exponent = std::clamp(settings.falloff, 0.1f, 8.0f);
		return std::pow(t, exponent);
	}

	// Builds one-ring vertex adjacency from triangle indices. Invalid and
	// degenerate references are ignored so malformed input cannot index memory.
	inline std::vector<std::vector<uint32_t>> BuildVertexAdjacency(
		size_t vertex_count,
		const std::vector<uint32_t>& indices)
	{
		std::vector<std::vector<uint32_t>> adjacency(vertex_count);
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			const uint32_t a = indices[i + 0];
			const uint32_t b = indices[i + 1];
			const uint32_t c = indices[i + 2];
			if (a >= vertex_count || b >= vertex_count || c >= vertex_count)
				continue;
			if (a == b || b == c || c == a)
				continue;

			adjacency[a].push_back(b);
			adjacency[a].push_back(c);
			adjacency[b].push_back(a);
			adjacency[b].push_back(c);
			adjacency[c].push_back(a);
			adjacency[c].push_back(b);
		}

		for (auto& neighbors : adjacency)
		{
			std::sort(neighbors.begin(), neighbors.end());
			neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
		}
		return adjacency;
	}

	// Applies one CPU sculpt dab in-place. positions and normals must describe
	// the same vertex set. For Smooth, adjacency must be built for this topology.
	// Returns false without modifying the mesh when input is inconsistent.
	inline bool ApplySculptDab(
		std::vector<XMFLOAT3>& positions,
		const std::vector<XMFLOAT3>& normals,
		const std::vector<std::vector<uint32_t>>& adjacency,
		const XMFLOAT3& center,
		const XMFLOAT3& brush_normal,
		const SculptSettings& settings)
	{
		if (positions.empty() || positions.size() != normals.size())
			return false;
		if (!IsFinite(center) || !IsFinite(brush_normal))
			return false;
		if (!(settings.radius > 0) || !std::isfinite(settings.radius) ||
			!std::isfinite(settings.strength) || !std::isfinite(settings.falloff) ||
			!std::isfinite(settings.flatten_offset))
			return false;
		if (settings.mode == SculptMode::Smooth && adjacency.size() != positions.size())
			return false;

		// Validate the complete input before changing any vertex. This keeps a
		// malformed mesh from being left partially edited after a failed dab.
		for (size_t i = 0; i < positions.size(); ++i)
		{
			if (!IsFinite(positions[i]) || !IsFinite(normals[i]))
				return false;
		}

		const XMFLOAT3 plane_normal = NormalizeOrZero(brush_normal);
		if (LengthSquared(plane_normal) <= 1e-20f &&
			(settings.mode == SculptMode::Draw || settings.mode == SculptMode::Flatten))
			return false;

		// Smooth reads from an immutable snapshot so vertex iteration order
		// cannot bias the result.
		const std::vector<XMFLOAT3> original = positions;
		for (size_t i = 0; i < positions.size(); ++i)
		{
			const XMFLOAT3 delta = Subtract(original[i], center);
			const float distance = std::sqrt(LengthSquared(delta));
			float weight = BrushWeight(distance, settings);
			if (weight <= 0)
				continue;

			if (settings.mode == SculptMode::Crease)
				weight *= weight;

			const float amount = std::clamp(settings.strength, -1.0f, 1.0f) * weight;
			switch (settings.mode)
			{
			case SculptMode::Draw:
			case SculptMode::Crease:
			{
				positions[i] = Add(original[i], Multiply(plane_normal, amount));
				break;
			}
			case SculptMode::Inflate:
			{
				const XMFLOAT3 normal = NormalizeOrZero(normals[i]);
				positions[i] = Add(original[i], Multiply(normal, amount));
				break;
			}
			case SculptMode::Flatten:
			{
				const float signed_distance = Dot(delta, plane_normal) - settings.flatten_offset;
				positions[i] = Subtract(original[i], Multiply(plane_normal, signed_distance * amount));
				break;
			}
			case SculptMode::Smooth:
			{
				const auto& neighbors = adjacency[i];
				if (neighbors.empty())
					break;
				XMFLOAT3 average = { 0, 0, 0 };
				size_t valid_count = 0;
				for (uint32_t neighbor : neighbors)
				{
					if (neighbor >= original.size())
						continue;
					average = Add(average, original[neighbor]);
					++valid_count;
				}
				if (valid_count == 0)
					break;
				average = Multiply(average, 1.0f / static_cast<float>(valid_count));
				positions[i] = Add(original[i], Multiply(Subtract(average, original[i]), amount));
				break;
			}
			}
		}
		return true;
	}
}
