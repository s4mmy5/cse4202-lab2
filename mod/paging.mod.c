#include <linux/module.h>
#define INCLUDE_VERMAGIC
#include <linux/build-salt.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xb92a4e79, "module_layout" },
	{ 0xb76f45af, "misc_deregister" },
	{ 0x9c4e7eca, "misc_register" },
	{ 0xaf70336f, "remap_pfn_range" },
	{ 0xa301fe6e, "__alloc_pages_nodemask" },
	{ 0xe5d16faf, "kmem_cache_alloc_trace" },
	{ 0x33335646, "kmalloc_caches" },
	{ 0x37a0cba, "kfree" },
	{ 0x3f742b28, "__free_pages" },
	{ 0xc5850110, "printk" },
	{ 0xb1ad28e0, "__gnu_mcount_nc" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "8729179429125AE413C2479");
