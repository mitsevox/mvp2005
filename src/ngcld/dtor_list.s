/* The end of the list of start-up functions and the list of exit functions, one for each file with an object that
 * has a destructor. SN's link script writes both. The game never ends, so it never runs the second list. */

.include "macros.inc"

.section .ctordtor, "wa"
.balign 4

	.4byte 0

.balign 32
.obj __DTOR_LIST__, global
	.4byte 0xFFFFFFFF
	.4byte _GLOBAL_.D.__8cBackendP15cGameConditions
	.4byte _GLOBAL_.D._13cBeastGlobals.sClassName
	.4byte _GLOBAL_.D._._10cBullpenAI
	.4byte _GLOBAL_.D.gDisplayBoneEvents
	.4byte _GLOBAL_.D.gMissingShapeName
	.4byte _GLOBAL_.D.gDrawVariableStrikeZone
	.4byte _GLOBAL_.D.gUnusedDebugTextWord
	.4byte _GLOBAL_.D.__11cAnimClientiPv
	.4byte _GLOBAL_.D.__19cAnimationEventList
	.4byte _GLOBAL_.D.__Q24RCMP11RCMP_SYSTEM
	.4byte _GLOBAL_.D.__9VP6_FRAMEUiUi
	.4byte _GLOBAL_.D._Q24EAGL14ProfilerRegion.gBufferHead
	.4byte _GLOBAL_.D._4EAGL.TexConvTable
	.4byte _GLOBAL_.D._Q24EAGL13DynamicLoader.VersionCheck
	.4byte _GLOBAL_.D._6Realmc.FILENAME_ALL_FILES
	.4byte 0
.endobj __DTOR_LIST__
.balign 32
