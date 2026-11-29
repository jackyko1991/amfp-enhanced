/*
 * AMFP-2026: .FBX loading through ufbx, in place of the Autodesk FBX SDK loader the original
 * exe used (MeshLoaderFBX.cpp, compiled out with HPL_NO_FBX). Same results as that loader:
 * it uses the .anm / .msh cache next to the file when it is newer, otherwise reads the FBX,
 * builds the skeleton from the skin clusters' bind pose and samples each bone at its key
 * times (FbxAnimTimes.h). Unlike that loader it never writes a cache into the game folder.
 *
 * Meshes are read from their .msh cache only for now (9 of the game's 10 FBX meshes ship one);
 * animations are read from the FBX when no cache exists.
 */
#ifndef HPL_MESH_LOADER_UFBX_H
#define HPL_MESH_LOADER_UFBX_H

#include "math/MathTypes.h"
#include "resources/MeshLoader.h"

struct ufbx_scene;
struct ufbx_node;
struct ufbx_anim_stack;

namespace hpl {

	class cMesh;
	class cBone;
	class cSkeleton;
	class cAnimation;
	class cMeshLoaderMSH;

	class cMeshLoaderUfbx : public iMeshLoader
	{
	public:
		cMeshLoaderUfbx(iLowLevelGraphics *apLowLevelGraphics, cMeshLoaderMSH *apMeshLoaderMSH, bool abLoadAndSaveMSHFormat);
		~cMeshLoaderUfbx();

		cMesh* LoadMesh(const tWString& asFile, tMeshLoadFlag aFlags);
		bool SaveMesh(cMesh* apMesh, const tWString& asFile) { return false; }

		cAnimation* LoadAnimation(const tWString& asFile);
		bool SaveAnimation(cAnimation* apAnimation, const tWString& asFile) { return false; }

		/** Reads the animation from the FBX itself, ignoring and not writing any cache.
		 *  Used by the dev check that compares against the original loader's .anm files. */
		cAnimation* LoadAnimationFromFbx(const tWString& asFile);

	private:
		cSkeleton* BuildSkeleton(ufbx_scene* apScene);
		void LoadSkeletonRec(cBone* apBone, ufbx_node* apNode);
		void LoadBindPoseRec(cSkeleton* apSkeleton, ufbx_node* apNode);
		void MakeFinalBonesRec(cBone* apBone, cMatrixf a_mtxParentGlobal, cMatrixf a_mtxParentGlobalUnscaled);
		void LoadAnimationRec(ufbx_scene* apScene, ufbx_anim_stack* apStack, ufbx_node* apNode, cAnimation* apAnimation, cSkeleton* apSkeleton);

		cMeshLoaderMSH *mpMeshLoaderMSH;
		bool mbLoadAndSaveMSHFormat;
	};

};
#endif // HPL_MESH_LOADER_UFBX_H
