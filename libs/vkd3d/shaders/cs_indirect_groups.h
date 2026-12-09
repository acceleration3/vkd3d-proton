#ifndef CS_INDIRECT_GROUPS_H
#define CS_INDIRECT_GROUPS_H

// The group counts an indirect dispatch runs. D3D12 leaves a dispatch with more than 65535 groups in any dimension
// undefined (D3D11.3 18.6.5), and a mesh dispatch with more than 65535 in any or more than 2^22 in all (the mesh
// shader spec's DispatchMesh limits). Vulkan requires the counts within maxComputeWorkGroupCount, or
// maxMeshWorkGroupCount and maxMeshWorkGroupTotalCount (maxTaskWorkGroupCount and maxTaskWorkGroupTotalCount with a
// task shader), which are at least those on every device. A dispatch outside them dispatches nothing, as one with a
// count of 0 does.
uvec3 indirect_groups(uvec3 groups, bool mesh)
{
	const uint most_groups = 65535u;
	const uint most_mesh_groups = 1u << 22u;

	if (any(greaterThan(groups, uvec3(most_groups))))
		return uvec3(0u);
	if (mesh && groups.z != 0u && groups.x * groups.y > most_mesh_groups / groups.z)
		return uvec3(0u);
	return groups;
}

#endif
