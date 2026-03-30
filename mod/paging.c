#include <linux/fs.h>
#include <linux/gfp.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/memory.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/version.h>

#include <paging.h>

static unsigned int demand_paging = 1;
module_param(demand_paging, uint, 0644);

struct tracker_list {
	struct list_head list;
	atomic_t ref_count;
};

struct tracker_node {
	struct list_head node;
	struct page *page;
};

static int alloc_count = 0;
static int free_count = 0;

static void free_tracker_list(struct tracker_list *tracker_list)
{
	struct list_head *head;
	struct tracker_node *curr, *temp;

	head = &tracker_list->list;

	// free all pages and respective trackers
	list_for_each_entry_safe (curr, temp, head, node) {
		__free_page(curr->page);
		list_del(&curr->node);
		kfree(curr);

		free_count++;
	}

	// free list
	kfree(tracker_list);
}

static int do_fault(struct vm_area_struct *vma, unsigned long fault_address)
{
	// Keeps track of list allocation
	unsigned long aligned_fault_address;
	struct tracker_node *tracker_node;
	struct list_head *head;

	tracker_node = (struct tracker_node *)kzalloc(sizeof(struct tracker_node),
						 GFP_KERNEL);
	if (!tracker_node) {
		printk(KERN_ERR
		       "paging_vma_fault() failed to kzalloc() tracker object\n");
		goto err;
	}

	tracker_node->page = alloc_page(GFP_USER);
	if (!tracker_node->page) {
		printk(KERN_ERR "paging_vma_fault() failed to alloc_page()\n");
		goto err_page;
	}

	aligned_fault_address = PAGE_ALIGN(fault_address - PAGE_SIZE + 1);

	printk(KERN_INFO
	       "paging_vma_fault() invoked: took a page fault at VA 0x%lx, "
	       "aligned fault at VA 0x%lx\n",
	       fault_address, aligned_fault_address);

	if (remap_pfn_range(vma, aligned_fault_address,
			    page_to_pfn(tracker_node->page), PAGE_SIZE,
			    vma->vm_page_prot)) {
		printk(KERN_INFO
		       "paging_vma_fault() failed to remap_pfn_range()\n");
		goto err_remap;
	}

	head = &((struct tracker_list *)vma->vm_private_data)->list;
	list_add(&tracker_node->node, head);
	alloc_count++;

	return VM_FAULT_NOPAGE;
err_remap:
	__free_page(tracker_node->page);
err_page:
	kfree(tracker_node);
err:
	return VM_FAULT_SIGBUS;
}

static vm_fault_t non_demand_paging_vma_fault(struct vm_fault *vmf)
{
	printk(KERN_ERR
	       "non_demand_paging_vma_fault() should never be called!\n");
	return VM_FAULT_NOPAGE;
}

static vm_fault_t demand_paging_vma_fault(struct vm_fault *vmf)
{
	struct vm_area_struct *vma = vmf->vma;
	unsigned long fault_address = (unsigned long)vmf->address;

	return do_fault(vma, fault_address);
}

static void paging_vma_open(struct vm_area_struct *vma)
{
	atomic_inc(&((struct tracker_list *)vma->vm_private_data)->ref_count);
	printk(KERN_INFO "paging_vma_open() invoked\n");
}

static void paging_vma_close(struct vm_area_struct *vma)
{
	struct tracker_list *tracker_list;
	tracker_list = (struct tracker_list *)vma->vm_private_data;

	if (atomic_dec_and_test(&tracker_list->ref_count)) {
		// free all pages
		printk(KERN_INFO
		       "paging_vma_close(): No references left, freeing pages\n");
		free_tracker_list(tracker_list);
	}

	printk(KERN_INFO "paging_vma_close() invoked\n");
}

static struct vm_operations_struct paging_vma_ops = {
	.fault = demand_paging_vma_fault,
	.open = paging_vma_open,
	.close = paging_vma_close
};

static int pre_paging(struct vm_area_struct *vma)
{
	struct tracker_list *tracker_list;
	struct tracker_node *tracker_node;
  unsigned long addr;

	tracker_list = (struct tracker_list *)kzalloc(sizeof(struct tracker_list), GFP_KERNEL);

	if (!tracker_list) {
		printk(KERN_ERR
		       "non_demand_paging_mmap failed to kzalloc() tracker_list object\n");
		return VM_FAULT_OOM;
	}

	atomic_set(&tracker_list->ref_count, 1);
	INIT_LIST_HEAD(&tracker_list->list);

	for (addr = vma->vm_start; addr < vma->vm_end;
	     addr += PAGE_SIZE) {
		tracker_node = (struct tracker_node *)kzalloc(
			sizeof(struct tracker_node), GFP_KERNEL);

		if (!tracker_node) {
			printk(KERN_ERR
			       "paging_vma_fault() failed to kzalloc() tracker_node object\n");
			free_tracker_list(tracker_list);
			return VM_FAULT_OOM;
		}

		tracker_node->page = alloc_page(GFP_USER);

		if (!tracker_node->page) {
			printk(KERN_ERR
			       "paging_vma_fault() failed to alloc_page()\n");
			kfree(tracker_node);
			free_tracker_list(tracker_list);
			return VM_FAULT_OOM;
		}

		list_add(&tracker_node->node, &tracker_list->list);
		alloc_count++;

		if (remap_pfn_range(vma, addr, page_to_pfn(tracker_node->page),
				    PAGE_SIZE, vma->vm_page_prot)) {
			printk(KERN_ERR
			       "non_demand_paging_mmap() failed to remap_pfn_range()\n");
			free_tracker_list(tracker_list);
			return VM_FAULT_SIGBUS;
		}
	}

	vma->vm_private_data = tracker_list;
	return VM_FAULT_NOPAGE;
}

static int non_demand_paging_mmap(struct file *filp, struct vm_area_struct *vma)
{
	/* prevent Linux from mucking with our VMA (expanding it, merging it
   * with other VMAs, etc.)
   */
	vma->vm_flags |= VM_IO | VM_DONTCOPY | VM_DONTEXPAND | VM_NORESERVE |
			 VM_DONTDUMP | VM_PFNMAP;

	// set up vm_ops but page_faults should never happen.
	vma->vm_ops = &paging_vma_ops;

	switch (pre_paging(vma)) {
	case VM_FAULT_NOPAGE:
		return 0;
	case VM_FAULT_OOM:
		return -ENOMEM;
	default:
		return -EFAULT;
	}
}

/* vma is the new virtual address segment for the process */
static int demand_paging_mmap(struct file *filp, struct vm_area_struct *vma)
{
	struct tracker_list *tracker_list;
	/* prevent Linux from mucking with our VMA (expanding it, merging it
   * with other VMAs, etc.)
   */
	vma->vm_flags |= VM_IO | VM_DONTCOPY | VM_DONTEXPAND | VM_NORESERVE |
			 VM_DONTDUMP | VM_PFNMAP;

	/* setup the vma->vm_ops, so we can catch page faults */
	vma->vm_ops = &paging_vma_ops;
	tracker_list = (struct tracker_list *)kzalloc(sizeof(struct tracker_list),
						 GFP_KERNEL);

	if (!tracker_list) {
		printk(KERN_INFO
		       "demand_paging_mmap() failed to kzalloc() tracker object\n");
		return -ENOMEM;
	}

	atomic_set(&tracker_list->ref_count, 1);
	INIT_LIST_HEAD(&tracker_list->list);

	printk(KERN_INFO
	       "demand_paging_mmap() invoked: new VMA for pid %d from VA "
	       "0x%lx to 0x%lx\n",
	       current->pid, vma->vm_start, vma->vm_end);

	vma->vm_private_data = tracker_list;
	return 0;
}

static struct file_operations dev_ops = {
	.mmap = demand_paging_mmap,
};

static struct miscdevice dev_handle = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = PAGING_MODULE_NAME,
	.fops = &dev_ops,
};
/*** END device I/O **/

/*** Kernel module initialization and teardown ***/
static int kmod_paging_init(void)
{
	int status;
	paging_vma_ops.fault = demand_paging ? demand_paging_vma_fault :
					       non_demand_paging_vma_fault;
	dev_ops.mmap =
		demand_paging ? demand_paging_mmap : non_demand_paging_mmap;

	/* Create a character device to communicate with user-space via file I/O
   * operations */
	status = misc_register(&dev_handle);
	if (status != 0) {
		printk(KERN_ERR "Failed to register misc. device for module\n");
		return status;
	}

	printk(KERN_INFO "Loaded kmod_paging module\n");

	return 0;
}

static void kmod_paging_exit(void)
{
	/* Deregister our device file */
	misc_deregister(&dev_handle);

	printk(KERN_INFO "Stats: alloc_count=%d, free_count=%d\n", alloc_count,
	       free_count);
	printk(KERN_INFO "Unloaded kmod_paging module\n");
}

module_init(kmod_paging_init);
module_exit(kmod_paging_exit);

/* Misc module info */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jonathan Rodriguez Gomez");
MODULE_DESCRIPTION(
	"This module provides an interface for benchmarking demand paging.");
