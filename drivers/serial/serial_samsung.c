// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Minimal Samsung S3C-style UART console for Exynos firmware handoff.
 *
 * The firmware-provided baud, clock, FIFO and pin configuration is preserved.
 * This is intentional for early second-stage bring-up on the SM-T536.
 */

#include <common.h>
#include <driver.h>
#include <init.h>
#include <io.h>
#include <linux/err.h>
#include <malloc.h>

#define S3C2410_URXH		0x24
#define S3C2410_UTXH		0x20
#define S3C2410_UTRSTAT	0x10
#define S3C2410_UTRSTAT_RXDR	BIT(0)
#define S3C2410_UTRSTAT_TXE	BIT(1)

struct samsung_serial_priv {
	struct console_device cdev;
	void __iomem *regs;
};

static struct samsung_serial_priv *to_samsung_serial(struct console_device *cdev)
{
	return container_of(cdev, struct samsung_serial_priv, cdev);
}

static int samsung_serial_tstc(struct console_device *cdev)
{
	struct samsung_serial_priv *priv = to_samsung_serial(cdev);

	return !!(readl(priv->regs + S3C2410_UTRSTAT) & S3C2410_UTRSTAT_RXDR);
}

static int samsung_serial_getc(struct console_device *cdev)
{
	struct samsung_serial_priv *priv = to_samsung_serial(cdev);

	while (!samsung_serial_tstc(cdev))
		;

	return readl(priv->regs + S3C2410_URXH) & 0xff;
}

static void samsung_serial_putc(struct console_device *cdev, char c)
{
	struct samsung_serial_priv *priv = to_samsung_serial(cdev);

	while (!(readl(priv->regs + S3C2410_UTRSTAT) & S3C2410_UTRSTAT_TXE))
		;

	writel(c, priv->regs + S3C2410_UTXH);
}

static void samsung_serial_flush(struct console_device *cdev)
{
	struct samsung_serial_priv *priv = to_samsung_serial(cdev);

	while (!(readl(priv->regs + S3C2410_UTRSTAT) & S3C2410_UTRSTAT_TXE))
		;
}

static int samsung_serial_probe(struct device *dev)
{
	struct samsung_serial_priv *priv;
	struct resource *iores;

	priv = xzalloc(sizeof(*priv));
	iores = dev_request_mem_resource(dev, 0);
	if (IS_ERR(iores)) {
		free(priv);
		return PTR_ERR(iores);
	}

	priv->regs = IOMEM(iores->start);
	priv->cdev.dev = dev;
	priv->cdev.tstc = samsung_serial_tstc;
	priv->cdev.getc = samsung_serial_getc;
	priv->cdev.putc = samsung_serial_putc;
	priv->cdev.flush = samsung_serial_flush;
	priv->cdev.linux_console_name = "ttySAC";
	priv->cdev.linux_earlycon_name = "s5pv210";
	priv->cdev.phys_base = priv->regs;
	dev->priv = priv;

	return console_register(&priv->cdev);
}

static const struct of_device_id samsung_serial_dt_ids[] = {
	{ .compatible = "samsung,exynos7870-uart" },
	{ .compatible = "samsung,exynos8895-uart" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, samsung_serial_dt_ids);

static struct driver samsung_serial_driver = {
	.name = "samsung-serial",
	.probe = samsung_serial_probe,
	.of_compatible = samsung_serial_dt_ids,
};
console_platform_driver(samsung_serial_driver);
