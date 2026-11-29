/*
 * AMFP-2026: .FBX loading through ufbx. See impl/MeshLoaderUfbx.h.
 *
 * This follows the original Autodesk FBX SDK loader (MeshLoaderFBX.cpp) step by step, so the
 * animations come out the same as the .anm files that loader cached:
 *  - bones are the nodes with a skeleton attribute, nested like the node tree;
 *  - a bone's rest pose is its skin cluster's transform link times the bone node's geometric
 *    transform, made local to the parent bone (MakeFinalBonesRec, unchanged);
 *  - the animation is the first take at least a millisecond long; each bone is sampled at the
 *    union of its translation / rotation / scale key times (whole milliseconds); a key stores
 *    the local transform minus the rest translation and with the rest rotation divided out.
 */
#include "impl/MeshLoaderUfbx.h"

#include "system/LowLevelSystem.h"
#include "system/String.h"
#include "system/Platform.h"
#include "graphics/Mesh.h"
#include "graphics/Bone.h"
#include "graphics/Skeleton.h"
#include "graphics/Animation.h"
#include "graphics/AnimationTrack.h"
#include "resources/Resources.h"
#include "resources/FbxAnimTimes.h"
#include "resources/FbxDecompose.h"
#include "impl/MeshLoaderMSH.h"
#include "math/Math.h"

#include "ufbx.h"

#include <set>
#include <vector>

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// HELPERS
	//////////////////////////////////////////////////////////////////////////

	// ufbx matrices are 3x4, column vectors (cols[3] is the translation), like cMatrixf.
	static cMatrixf ToMatrix(const ufbx_matrix& m)
	{
		return cMatrixf((float)m.m00, (float)m.m01, (float)m.m02, (float)m.m03,
						(float)m.m10, (float)m.m11, (float)m.m12, (float)m.m13,
						(float)m.m20, (float)m.m21, (float)m.m22, (float)m.m23,
						0, 0, 0, 1);
	}

	// Translation, rotation and scale as the FBX SDK split them (FbxDecompose.h): mirrored
	// bones get three negative scales, not one, so rotations match the original loader.
	struct cSdkTrs { cVector3f t; cQuaternion q; cVector3f s; };
	static cSdkTrs DecomposeSdk(const ufbx_matrix& m)
	{
		double mm[3][4] = { { m.m00, m.m01, m.m02, m.m03 }, { m.m10, m.m11, m.m12, m.m13 }, { m.m20, m.m21, m.m22, m.m23 } };
		FbxTrs trs = FbxDecomposeSdk(mm);
		double q[4];
		FbxRotationToQuat(trs.r, q);
		cSdkTrs out;
		out.t = cVector3f((float)trs.t[0], (float)trs.t[1], (float)trs.t[2]);
		out.q = cQuaternion((float)q[0], (float)q[1], (float)q[2], (float)q[3]);
		out.s = cVector3f((float)trs.s[0], (float)trs.s[1], (float)trs.s[2]);
		return out;
	}

	static tString NodeName(const ufbx_node* apNode)
	{
		return tString(apNode->name.data, apNode->name.length);
	}

	static ufbx_scene* LoadFbxScene(const tWString& asFile)
	{
		ufbx_load_opts opts = {}; // no unit / axis conversion: the raw values the SDK loader used
		ufbx_error error;
		ufbx_scene* pScene = ufbx_load_file(cString::S16BitToUTF8(asFile).c_str(), &opts, &error);
		if(pScene == NULL)
		{
			char sDesc[512];
			ufbx_format_error(sDesc, sizeof(sDesc), &error);
			Error("Could not load FBX '%s': %s\n", cString::To8Char(asFile).c_str(), sDesc);
		}
		return pScene;
	}

	// Key times (seconds) of one animated transform property of a node in a layer.
	static void AddPropKeyTimes(std::set<float>& aTimes, ufbx_anim_layer* apLayer, ufbx_node* apNode, const char* asProp)
	{
		ufbx_anim_prop* pProp = ufbx_find_anim_prop(apLayer, &apNode->element, asProp);
		if(pProp == NULL || pProp->anim_value == NULL) return;
		for(int axis = 0; axis < 3; ++axis)
		{
			ufbx_anim_curve* pCurve = pProp->anim_value->curves[axis];
			if(pCurve == NULL) continue;
			std::vector<double> vTimes;
			for(size_t i = 0; i < pCurve->keyframes.count; ++i) vTimes.push_back(pCurve->keyframes.data[i].time);
			FbxAddKeyTimes(aTimes, vTimes.begin(), vTimes.end());
		}
	}

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	cMeshLoaderUfbx::cMeshLoaderUfbx(iLowLevelGraphics *apLowLevelGraphics, cMeshLoaderMSH *apMeshLoaderMSH, bool abLoadAndSaveMSHFormat)
		: iMeshLoader(apLowLevelGraphics)
	{
		mpMeshLoaderMSH = apMeshLoaderMSH;
		mbLoadAndSaveMSHFormat = abLoadAndSaveMSHFormat;
		AddSupportedExtension("fbx");
	}

	cMeshLoaderUfbx::~cMeshLoaderUfbx()
	{
	}

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	cMesh* cMeshLoaderUfbx::LoadMesh(const tWString& asFile, tMeshLoadFlag aFlags)
	{
		// Same cache rule as the SDK loader: use the .msh when it is newer than the FBX.
		tWString sMSHFile = cString::SetFileExtW(asFile, _W("msh"));
		cDate fbxDate = cPlatform::FileModifiedDate(asFile);
		cDate mshDate = cPlatform::FileModifiedDate(sMSHFile);
		if(cResources::GetForceCacheLoadingAndSkipSaving() || mshDate > fbxDate || cPlatform::FileExists(asFile) == false
		   || cPlatform::FileExists(sMSHFile))
		{
			cMesh *pMesh = mpMeshLoaderMSH->LoadMesh(sMSHFile, aFlags);
			if(pMesh)
			{
				pMesh->SetFullPath(asFile); // keep the FBX as the full path (else it loads twice)
				return pMesh;
			}
		}

		Error("FBX mesh '%s' has no .msh cache; FBX mesh reading is not implemented yet\n", cString::To8Char(asFile).c_str());
		return NULL;
	}

	//-----------------------------------------------------------------------

	cAnimation* cMeshLoaderUfbx::LoadAnimation(const tWString& asFile)
	{
		if(mbLoadAndSaveMSHFormat)
		{
			tWString sAnmFile = cString::SetFileExtW(asFile, _W("anm"));
			cDate fbxDate = cPlatform::FileModifiedDate(asFile);
			cDate anmDate = cPlatform::FileModifiedDate(sAnmFile);
			if(cResources::GetForceCacheLoadingAndSkipSaving() || anmDate > fbxDate || cPlatform::FileExists(asFile) == false)
			{
				cAnimation *pAnim = mpMeshLoaderMSH->LoadAnimation(sAnmFile);
				if(pAnim)
				{
					pAnim->SetFullPath(asFile);
					return pAnim;
				}
			}
		}

		// No cache is written (the SDK loader saved an .anm next to the FBX): that would add files
		// to the game folder, and the original exe would then load our cache instead of the FBX.
		// ufbx reads an animation in milliseconds, so there is nothing to save.
		return LoadAnimationFromFbx(asFile);
	}

	//-----------------------------------------------------------------------

	cAnimation* cMeshLoaderUfbx::LoadAnimationFromFbx(const tWString& asFile)
	{
		ufbx_scene* pScene = LoadFbxScene(asFile);
		if(pScene == NULL) return NULL;

		cSkeleton* pSkeleton = BuildSkeleton(pScene);

		// The first take at least a millisecond long (as the SDK loader picked it).
		ufbx_anim_stack* pStack = NULL;
		for(size_t i = 0; i < pScene->anim_stacks.count && pStack == NULL; ++i)
		{
			ufbx_anim_stack* pCandidate = pScene->anim_stacks.data[i];
			if(FbxTakeHasLength(pCandidate->time_begin, pCandidate->time_end)) pStack = pCandidate;
		}

		cAnimation* pAnimation = NULL;
		if(pStack)
		{
			tString sStackName(pStack->name.data, pStack->name.length);
			pAnimation = hplNew( cAnimation, (sStackName, asFile, cString::GetFileName(cString::To8Char(asFile))) );
			pAnimation->SetLength(FbxAnimLength(pStack->time_end));
			LoadAnimationRec(pScene, pStack, pScene->root_node, pAnimation, pSkeleton);
		}

		if(pSkeleton) hplDelete(pSkeleton);
		ufbx_free_scene(pScene);
		return pAnimation;
	}

	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////

	cSkeleton* cMeshLoaderUfbx::BuildSkeleton(ufbx_scene* apScene)
	{
		cSkeleton* pSkeleton = hplNew( cSkeleton, () );
		LoadSkeletonRec(pSkeleton->GetRootBone(), apScene->root_node);

		if(pSkeleton->GetRootBone()->GetChildIterator().HasNext() == false)
		{
			hplDelete(pSkeleton);
			return NULL;
		}

		// Rest pose from the skin clusters, then local matrices.
		LoadBindPoseRec(pSkeleton, apScene->root_node);
		cBoneIterator boneIt = pSkeleton->GetRootBone()->GetChildIterator();
		while(boneIt.HasNext())
		{
			cMatrixf mtxIdentity = cMatrixf::Identity;
			MakeFinalBonesRec(boneIt.Next(), mtxIdentity, mtxIdentity);
		}
		return pSkeleton;
	}

	//-----------------------------------------------------------------------

	void cMeshLoaderUfbx::LoadSkeletonRec(cBone* apBone, ufbx_node* apNode)
	{
		if(apNode->bone)
		{
			tString sName = NodeName(apNode);
			cBone* pNewBone = apBone->CreateChildBone(sName, sName);
			// Identity for now; the skin clusters give the rest pose (value 1 = linked).
			pNewBone->SetTransform(cMatrixf::Identity);
			pNewBone->SetTransformUnscaled(cMatrixf::Identity);
			pNewBone->SetValue(0);
			apBone = pNewBone;
		}
		for(size_t i = 0; i < apNode->children.count; ++i)
			LoadSkeletonRec(apBone, apNode->children.data[i]);
	}

	//-----------------------------------------------------------------------

	void cMeshLoaderUfbx::LoadBindPoseRec(cSkeleton* apSkeleton, ufbx_node* apNode)
	{
		if(apNode->mesh)
		{
			ufbx_mesh* pMesh = apNode->mesh;
			for(size_t d = 0; d < pMesh->skin_deformers.count; ++d)
			{
				ufbx_skin_deformer* pSkin = pMesh->skin_deformers.data[d];
				for(size_t c = 0; c < pSkin->clusters.count; ++c)
				{
					ufbx_skin_cluster* pCluster = pSkin->clusters.data[c];
					if(pCluster->bone_node == NULL) continue;
					cBone* pBone = apSkeleton->GetBoneByName(NodeName(pCluster->bone_node));
					if(pBone == NULL) continue;

					// Transform link (bind pose in world) times the bone node's geometric transform.
					ufbx_matrix mtxLink = ufbx_matrix_mul(&pCluster->bind_to_world, &pCluster->bone_node->geometry_to_node);
					cSdkTrs trs = DecomposeSdk(mtxLink);

					cMatrixf mtxT = cMath::MatrixTranslate(trs.t);
					cMatrixf mtxS = cMath::MatrixScale(trs.s);
					cMatrixf mtxR = cMath::MatrixQuaternion(trs.q);

					cMatrixf mtxBone = cMath::MatrixMul(mtxT, cMath::MatrixMul(mtxR, mtxS));
					pBone->SetTransform(mtxBone);    // global rest pose for now
					pBone->SetTransformUnscaled(mtxR);
					pBone->SetValue(1);
				}
			}
		}
		for(size_t i = 0; i < apNode->children.count; ++i)
			LoadBindPoseRec(apSkeleton, apNode->children.data[i]);
	}

	//-----------------------------------------------------------------------

	// Unchanged from the SDK loader: linked bones get their local matrix from the global one.
	void cMeshLoaderUfbx::MakeFinalBonesRec(cBone* apBone, cMatrixf a_mtxParentGlobal, cMatrixf a_mtxParentGlobalUnscaled)
	{
		if(apBone->GetValue() != 0)
		{
			cMatrixf mtxGlobal = apBone->GetLocalTransform();
			cMatrixf mtxLocal = cMath::MatrixMul(cMath::MatrixInverse(a_mtxParentGlobal), mtxGlobal);
			apBone->SetTransform(mtxLocal);
			a_mtxParentGlobal = mtxGlobal;

			cMatrixf mtxGlobalUnscaled = apBone->GetLocalTransformUnscaled();
			cMatrixf mtxLocalUnscaled = cMath::MatrixMul(cMath::MatrixInverse(a_mtxParentGlobalUnscaled), mtxGlobalUnscaled);
			apBone->SetTransformUnscaled(mtxLocalUnscaled);
			a_mtxParentGlobalUnscaled = mtxGlobalUnscaled;
		}
		else
		{
			a_mtxParentGlobal = apBone->GetWorldTransform();
			a_mtxParentGlobalUnscaled = apBone->GetWorldTransformUnscaled();
		}

		cBoneIterator it = apBone->GetChildIterator();
		while(it.HasNext())
			MakeFinalBonesRec(it.Next(), a_mtxParentGlobal, a_mtxParentGlobalUnscaled);
	}

	//-----------------------------------------------------------------------

	void cMeshLoaderUfbx::LoadAnimationRec(ufbx_scene* apScene, ufbx_anim_stack* apStack, ufbx_node* apNode,
										   cAnimation* apAnimation, cSkeleton* apSkeleton)
	{
		cBone* pBone = (apNode->bone && apSkeleton) ? apSkeleton->GetBoneByName(NodeName(apNode)) : NULL;
		if(pBone && apStack->layers.count > 0)
		{
			// Sample times: the bone's translation / rotation / scale keys in the take's first layer.
			std::set<float> setTimes;
			ufbx_anim_layer* pLayer = apStack->layers.data[0];
			AddPropKeyTimes(setTimes, pLayer, apNode, UFBX_Lcl_Translation);
			AddPropKeyTimes(setTimes, pLayer, apNode, UFBX_Lcl_Rotation);
			AddPropKeyTimes(setTimes, pLayer, apNode, UFBX_Lcl_Scaling);

			const cMatrixf& mtxBoneLocal = pBone->GetLocalTransform();
			cQuaternion qInvBoneRot;
			qInvBoneRot.FromRotationMatrix(pBone->GetLocalTransformUnscaled().GetRotation());
			qInvBoneRot.v = qInvBoneRot.v * -1;
			qInvBoneRot.Normalize();

			cAnimationTrack* pTrack = apAnimation->CreateTrack(NodeName(apNode), eAnimTransformFlag_Translate | eAnimTransformFlag_Rotate);

			for(std::set<float>::iterator it = setTimes.begin(); it != setTimes.end(); ++it)
			{
				// Local transform at this time, times the node's geometric transform.
				ufbx_transform local = ufbx_evaluate_transform(apStack->anim, apNode, (double)*it);
				ufbx_matrix mtxLocal = ufbx_transform_to_matrix(&local);
				mtxLocal = ufbx_matrix_mul(&mtxLocal, &apNode->geometry_to_node);
				cSdkTrs trs = DecomposeSdk(mtxLocal);

				cKeyFrame* pKey = pTrack->CreateKeyFrame(*it);
				pKey->trans = trs.t - mtxBoneLocal.GetTranslation();
				cQuaternion qRot = trs.q;
				qRot.Normalize();
				pKey->rotation = cMath::QuaternionMul(qInvBoneRot, qRot);
				pKey->rotation.Normalize();
			}
		}

		for(size_t i = 0; i < apNode->children.count; ++i)
			LoadAnimationRec(apScene, apStack, apNode->children.data[i], apAnimation, apSkeleton);
	}

};
