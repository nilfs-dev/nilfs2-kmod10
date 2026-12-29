/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Kernel dependent features
 */

#ifndef NILFS_KERN_FEATURE_H
#define NILFS_KERN_FEATURE_H

#include <linux/version.h>
#ifndef LINUX_VERSION_CODE
# include <generated/uapi/linux/version.h>
#endif

/*
 * Please define as 0/1 here if you want to override
 */

/*
 * for Red Hat Enterprise Linux 10.x clones
 */
#if defined(RHEL_MAJOR) && (RHEL_MAJOR == 10)
# if defined(RHEL_RELEASE_N)
#  if (RHEL_RELEASE_N >= 27)
#   define	HAVE_FOLIO_BASED_WRITE_BEGIN_END		1
#  endif
#  if (RHEL_RELEASE_N >= 144)
#   define	HAVE_TIMER_CONTAINER_OF				1
#  endif
#  if (RHEL_RELEASE_N >= 250)
#   define	HAVE_IOP_MKDIR_THAT_RETURNS_DENTRY		1
#  endif
#  if (RHEL_RELEASE_N >= 260)
#   define	HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END		1
#  endif
#  if (RHEL_RELEASE_N >= 275)
#   define	HAVE_MEMDESC_FLAGS_T				1
#  endif
#  if (RHEL_RELEASE_N >= 289)
#   define	HAVE_PAGEVEC_H					0
#  endif
# else /* !defined(RHEL_RELEASE_N) */
#  define	HAVE_FOLIO_BASED_WRITE_BEGIN_END		1
#  if (RHEL_MINOR > 1)				/* RHEL_RELEASE_N >= 125 */
#   define	HAVE_TIMER_CONTAINER_OF				1
#  endif
#  if (RHEL_MINOR > 2)				/* RHEL_RELEASE_N >= 212 */
#   define	HAVE_IOP_MKDIR_THAT_RETURNS_DENTRY		1
#   define	HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END		1
#  endif
#  if (RHEL_MINOR > 3)				/* RHEL_RELEASE_N >= 266 */
#   define	HAVE_MEMDESC_FLAGS_T				1
#   define	HAVE_PAGEVEC_H					0
#  endif
# endif
#endif

/*
 * defaults
 */

/*
 * defaults dependent to kernel versions
 */
#ifdef LINUX_VERSION_CODE
/*
 * write_begin and write_end interfaces were converted to folio-based
 * in kernel 6.12-rc1.
 */
#ifndef HAVE_FOLIO_BASED_WRITE_BEGIN_END
# define HAVE_FOLIO_BASED_WRITE_BEGIN_END \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(6, 12, 0))
#endif
/*
 * The mkdir function in inode_operations has been changed to return
 * a dentry starting from kernel 6.15.
 */
#ifndef HAVE_IOP_MKDIR_THAT_RETURNS_DENTRY
# define HAVE_IOP_MKDIR_THAT_RETURNS_DENTRY \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(6, 15, 0))
#endif
/*
 * from_timer() was replaced with timer_container_of() in kernel 6.16.
 */
#ifndef HAVE_TIMER_CONTAINER_OF
# define HAVE_TIMER_CONTAINER_OF \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(6, 16, 0))
#endif
/*
 * write_begin and write_end interfaces were converted to pass kiocb
 * instead of file struct in kernel 6.17.
 */
#ifndef HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END
# define HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0))
#endif
/*
 * As part of the effort to decouple the page structure from folio and
 * slab structures, the memdesc_flags_t type was introduced in kernel
 * 6.18 and adopted for use in {page,folio}->flags.
 */
#ifndef HAVE_MEMDESC_FLAGS_T
# define HAVE_MEMDESC_FLAGS_T \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
#endif
/*
 * pagevec.h was removed and references to it were replaced with
 * folio_batch.h in kernel 7.1.
 */
#ifndef HAVE_PAGEVEC_H
# define HAVE_PAGEVEC_H \
	(LINUX_VERSION_CODE < KERNEL_VERSION(7, 1, 0))
#endif
/*
 * memcpy_folio() helper was added in kernel 6.16.
 */
#ifndef HAVE_MEMCPY_FOLIO
# define HAVE_MEMCPY_FOLIO \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(6, 16, 0))
#endif
#endif /* LINUX_VERSION_CODE */


#include <linux/highmem.h>
#include <linux/fs.h>

#if HAVE_FOLIO_BASED_WRITE_BEGIN_END
#define compat___block_write_begin(folio, pos, len, get_block) \
	__block_write_begin(folio, pos, len, get_block)
#define compat_block_write_begin(mapping, pos, len, foliop, get_block) \
	block_write_begin(mapping, pos, len, foliop, get_block)

#if HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END
#define compat_block_write_end(mapping, pos, len, copied, folio) \
	block_write_end(pos, len, copied, folio)
#else /* HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END */
#define compat_block_write_end(mapping, pos, len, copied, folio) \
	block_write_end(NULL, mapping, pos, len, copied, folio, NULL)
#endif /* HAVE_KIOCB_DRIVEN_WRITE_BEGIN_END */

#else /* HAVE_FOLIO_BASED_WRITE_BEGIN_END */
#define compat___block_write_begin(folio, pos, len, get_block) \
	__block_write_begin(&(folio)->page, pos, len, get_block)
#define compat_block_write_begin(mapping, pos, len, foliop, get_block)	\
	({								\
		struct page *__page;					\
		int __rc;						\
		__rc = block_write_begin(mapping, pos, len, &__page,	\
					 get_block);			\
		if (likely(!__rc))					\
			*(foliop) = page_folio(__page);			\
		__rc;							\
	})
#define compat_block_write_end(mapping, pos, len, copied, folio) \
	block_write_end(NULL, mapping, pos, len, copied, &(folio)->page, NULL)
#endif /* HAVE_FOLIO_BASED_WRITE_BEGIN_END */

#if !HAVE_TIMER_CONTAINER_OF
#define timer_container_of(var, callback_timer, timer_fieldname) \
	from_timer(var, callback_timer, timer_fieldname)
#endif /* !HAVE_TIMER_CONTAINER_OF */

#if !HAVE_MEMCPY_FOLIO
static inline void memcpy_folio(struct folio *dst_folio, size_t dst_off,
		struct folio *src_folio, size_t src_off, size_t len)
{
	VM_BUG_ON(dst_off + len > folio_size(dst_folio));
	VM_BUG_ON(src_off + len > folio_size(src_folio));

	do {
		char *dst = kmap_local_folio(dst_folio, dst_off);
		const char *src = kmap_local_folio(src_folio, src_off);
		size_t chunk = len;

		if (folio_test_highmem(dst_folio) &&
		    chunk > PAGE_SIZE - offset_in_page(dst_off))
			chunk = PAGE_SIZE - offset_in_page(dst_off);
		if (folio_test_highmem(src_folio) &&
		    chunk > PAGE_SIZE - offset_in_page(src_off))
			chunk = PAGE_SIZE - offset_in_page(src_off);
		memcpy(dst, src, chunk);
		kunmap_local(src);
		kunmap_local(dst);

		dst_off += chunk;
		src_off += chunk;
		len -= chunk;
	} while (len > 0);
}
#endif /* !HAVE_MEMCPY_FOLIO */

#endif /* NILFS_KERN_FEATURE_H */
