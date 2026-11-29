/*
 * AMFP-2026: dev-only command bridge for automated testing (tools/dev/amfp_dev.py).
 * Off unless main config [Dev] Bridge="true". When on, the game polls
 * <save folder>/dev_bridge_in.txt, runs each "<id> <command> [args]" line and appends
 * "<id> <result>" to dev_bridge_out.txt.
 *
 * Commands: ping | script <AngelScript> | screenshot <path> | state | quit
 */
#ifndef LUX_DEV_BRIDGE_H
#define LUX_DEV_BRIDGE_H

void LuxDevBridgeUpdate();

#endif
