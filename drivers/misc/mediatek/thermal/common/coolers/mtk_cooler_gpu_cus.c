// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2019 MediaTek Inc.
 */

#ifdef pr_fmt
#undef pr_fmt
#endif
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt


#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/types.h>
#include <linux/kobject.h>

#include "mt-plat/mtk_thermal_monitor.h"
#include <tscpu_settings.h>
#include "mtk_gpufreq.h"


#define mtk_cooler_gpu_dprintk(fmt, args...)	\
	pr_notice("thermal/cooler/gpu " fmt, ##args)

static struct thermal_cooling_device
*cl_gpu_dev = { 0 };
static unsigned int g_cl_id;
static unsigned int g_gpu_level;

static int mtk_cl_gpu_get_max_state
(struct thermal_cooling_device *cdev, unsigned long *state)
{
	*state = Num_of_GPU_OPP - gpu_max_opp - 1;
	return 0;
}

static int mtk_cl_gpu_get_cur_state
(struct thermal_cooling_device *cdev, unsigned long *state)
{
	*state = g_gpu_level;
	return 0;
}

static int mtk_cl_gpu_set_cur_state
(struct thermal_cooling_device *cdev, unsigned long state)
{
	if (mtk_gpu_power != NULL &&
		state < Num_of_GPU_OPP - gpu_max_opp) {
		g_gpu_level = state;
		if (g_gpu_level == 0)
			mtk_cooler_gpu_dprintk("%d\n", g_gpu_level);
		else {
			mtk_cooler_gpu_dprintk("%d %d %d\n", g_gpu_level,
				mtk_gpu_power[g_gpu_level +
					gpu_max_opp].gpufreq_khz,
				mtk_gpu_power[g_gpu_level +
					gpu_max_opp].gpufreq_power);
		}

		mt_gpufreq_thermal_protect((g_gpu_level == 0) ? 0 :
			mtk_gpu_power[g_gpu_level +
				gpu_max_opp].gpufreq_power);
	} else {
		mtk_cooler_gpu_dprintk(
			"%s: mtk_gpu_power_table=%p, state=%ld, GPU_OPP=%d\n",
			__func__, mtk_gpu_power, state,
			Num_of_GPU_OPP - gpu_max_opp);
	}

	return 0;
}

/* bind fan callbacks to fan device */
static struct thermal_cooling_device_ops mtk_cl_gpu_ops = {
	.get_max_state = mtk_cl_gpu_get_max_state,
	.get_cur_state = mtk_cl_gpu_get_cur_state,
	.set_cur_state = mtk_cl_gpu_set_cur_state,
};

static int mtk_cooler_gpu_register_ltf(void)
{
	mtk_cooler_gpu_dprintk("%s\n", __func__);

	g_cl_id = 0;
	cl_gpu_dev = mtk_thermal_cooling_device_register
		("mtk-cl-gpu", (void *)&g_cl_id,
		 &mtk_cl_gpu_ops);

	return 0;
}

static void mtk_cooler_gpu_unregister_ltf(void)
{
	mtk_cooler_gpu_dprintk("%s\n", __func__);

	if (cl_gpu_dev) {
		mtk_thermal_cooling_device_unregister(cl_gpu_dev);
		cl_gpu_dev = NULL;
	}
}

static int __init mtk_cooler_gpu_init(void)
{
	int err = 0;

	err = mtk_cooler_gpu_register_ltf();
	if (err)
		goto err_unreg;

	return 0;

err_unreg:
	mtk_cooler_gpu_unregister_ltf();
	return err;
}

static void __exit mtk_cooler_gpu_exit(void)
{
	mtk_cooler_gpu_unregister_ltf();
}
module_init(mtk_cooler_gpu_init);
module_exit(mtk_cooler_gpu_exit);
