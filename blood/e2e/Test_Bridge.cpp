// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// Scenario T3 of openspec/specs/blood-c-bridge. Links only gemrb_core, so the symbol comes from there.

#include "gemrb_blood.h"

#include <gtest/gtest.h>

TEST(BloodBridgeTest, T3_CallsExportedBloodFunction)
{
	EXPECT_EQ(gemrb_blood_abi_version(), 1U);
	EXPECT_EQ(blood_last_trap_code(), 0);
}
