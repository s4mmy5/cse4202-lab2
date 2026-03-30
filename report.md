
# Table of Contents

1.  [Lab 2: Memory Management and Paging](#org6b01e30)
    1.  [Initial Configuration](#org74c44aa)
    2.  [Datatype Design](#org515dc7c)
    3.  [Page Fault Handler](#org1116c70)
    4.  [Close Callback](#orga3b81ff)
    5.  [Pre-paging](#orgf85f566)
    6.  [Experiments](#org990b06b)
        1.  [Demand Paging Benchmark](#org564d9cb)
        2.  [Non-Demand Paging Benchmark](#orgccdb037)
        3.  [Figures](#org7c1521f)
        4.  [Observations](#org704b32c)
    7.  [Final Submission Checklist](#orgb12df4f)



<a id="org6b01e30"></a>

# Lab 2: Memory Management and Paging


<a id="org74c44aa"></a>

## Initial Configuration

    root@mikey:/home/sammy# insmod paging.ko
    root@mikey:/home/sammy# ./dense_mm 100
    Bus error
    root@mikey:/home/sammy# rmmod paging.ko
    root@mikey:/home/sammy# dmesg
    [ 3365.606129] Loaded kmod_paging module
    [ 3367.363454] paging_mmap() invoked: new VMA for pid 25119 from VA 0xb6f4f000 to 0xb6f63000
    [ 3367.363488] paging_mmap() invoked: new VMA for pid 25119 from VA 0xb6f3b000 to 0xb6f4f000
    [ 3367.363520] paging_mmap() invoked: new VMA for pid 25119 from VA 0xb6f27000 to 0xb6f3b000
    [ 3367.363568] paging_vma_fault() invoked: took a page fault at VA 0xb6f27000
    [ 3367.363881] paging_vma_close() invoked
    [ 3367.363897] paging_vma_close() invoked
    [ 3367.363913] paging_vma_close() invoked
    [ 3372.798855] Unloaded kmod_paging module

Observations:

1.  Running the dense\\\_mm program reported a &ldquo;Bus error&rdquo;.
2.  The 3 mmap calls succeeded.
3.  paging\\\_vma\\\_fault does nothing, causing the program to fail obscurely.


<a id="org515dc7c"></a>

## Datatype Design

To keep track of the allocated pages I decided on a linked list approach. I believe this approach to be justified since page pointers are accessed infrequently and it allows for efficient storage of a sparse set of pages, as opposed to something like an array.

    struct tracker_list {
      struct list_head list;
      atomic_t ref_cnt;
    };
    
    struct tracker {
      struct list_head node;
      struct page *page;
    };


<a id="org1116c70"></a>

## Page Fault Handler

My implementation of the page fault handler is quite simple, first I dynamically allocate a tracker to maintain the page pointer object. Next I dynamically allocate the page and calculate the correct start address for the physical location of the page. My formula was PAGE\\\_ALIGN(fault\\\_addr - PAGE\\\_SIZE + 1), this way the address is always set to the page boundary before the faulting address, except when faulting address falls on the boundary in which case it is not changed at all (that last subtlety is the reason for +1). Lastly, I implemented error handling by making sure to free both the page and the tracker object; using goto statements in true kernel fashion.

dense\\\_mm 100 output:

    root@mikey:/home/sammy# ./dense_mm 100
    Multiplication done


<a id="orga3b81ff"></a>

## Close Callback

My close callback is a simple decrement and test atomic instruction on the reference counter. It becomes slightly more interesting when the counter becomes zero since that&rsquo;s when we clean up the pages that live in the tracker list, we do this by doing a safe traversal of the struct tracker\\\_list and freeing every page and struct tracker\\\_node.

dense\\\_mm 256 allocations:

    root@mikey:/home/sammy# ./dense_mm 100
    Multiplication done
    root@mikey:/home/sammy# dmesg
    [ ... ]
    [  406.817168] Stats: alloc_count=384, free_count=384


<a id="orgf85f566"></a>

## Pre-paging

I implemented pre-paging by following the 2nd method specified in the lab directions i.e. I looped over the virtual memory range specified, creating pages and mapping them to physical memory one at time. I decided on this implementation after failing to properly implement the first one. With the first method I was getting kernel bugs when attempting to map large page quantities to physical memory; some research indicates this was caused due to the fact that pages must be contiguous in physical memory to be mapped. For a small capacity device such as the raspberry pi the kernel might have struggled to find a section big enough to map all pages contiguously.


<a id="org990b06b"></a>

## Experiments


<a id="org564d9cb"></a>

### Demand Paging Benchmark

64x64 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .000168   .000158   .000163   .000162         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .014718   .013005   .013507   .013630         0

128x128 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .000168   .000155   .000158   .000159         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .127834   .113606   .117167   .117725   .003605

256x256 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .000192   .000158   .000160   .000165         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
      1.079301  1.023709  1.046682  1.044583   .014966

512x512 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .000428   .000154   .000158   .000185         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
     10.016605  9.677311  9.756678  9.792033   .108120


<a id="orgccdb037"></a>

### Non-Demand Paging Benchmark

64x64 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .000305   .000295   .000300   .000299         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .012998   .012283   .012462   .012518         0

128x128 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .001249   .000872   .000916   .000945         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .115623   .108574   .112774   .112104   .002236

256x256 Matrix:

    Removing paging module
    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .003745   .003249   .003513   .003479         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
      1.031477   .967051   .981216   .985425   .020712

512x512 Matrix:

    MMAP STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
       .016748   .013002   .013525   .013841         0
    
    MULT STATS
           MAX       MIN    MEDIAN      MEAN   STD DEV
      9.636905  9.359655  9.375747  9.435650   .102474


<a id="org7c1521f"></a>

### Figures

![img](./user/matrix_graph.png)

![img](./user/mmap_graph.png)

![img](./user/total_graph.png)


<a id="org704b32c"></a>

### Observations

Overall, results are as expected. Pre-paging was marginally faster than demand paging; likely due to the reduced overhead from skipping page faults; thus in systems that prioritize long run performance pre-paging makes a lot of sense. However, we must also consider that pre-paging had a significant overhead when calling mmap() which in real systems might manifest as an unusually long application startup time.


<a id="orgb12df4f"></a>

## Final Submission Checklist

1.  The name and number of the lab.
    Can be found in the report.

2.  The name and email address of everyone who worked together on this lab.
    Can be found in the report.

3.  Attribution of sources for any materials that were used in (or that strongly influenced) your solution.
    The Linux source code.

4.  The specific sections (and their contents) requested above.
    Can be found in the report.

5.  Any insights or questions you may have had while completing this assignment.
    All insights are outlined in the report; questions as well.

6.  Any suggestions you have for how to improve the assignment itself.
    None, I really liked this lab.

7.  The approximate amount of time you spent on this assignment.
    12-15 hours, but that&rsquo;s because I broke my Pi midway through.

