#ifndef __VERSION_H__INCLUDED__
#define __VERSION_H__INCLUDED__

#define DRV_STR_(x) #x
#define DRV_STR(x) DRV_STR_(x)

/* 4 = Windows 95, 95, Me */
#define DRV_VER_MAJOR 4

/* the YEAR */
#define DRV_VER_MINOR 2026

/* build version is deducted fom GIT */
#define DRV_VER_BUILD_FAILBACK 1

#ifndef DRV_VER_LETTER
#define DRV_VER_LETTER 0 /* .900A: the release candidate's letter, 1 = A .. 26 = Z (0: none) */
#endif
#ifndef DRV_VER_SUB
#define DRV_VER_SUB 0 /* .900CA (the owner, 2026-12-07: back to .900C's source): a second letter, 1 = A (0: none) */
#endif
#ifndef DRV_VER_BUILD
#define DRV_VER_BUILD DRV_VER_BUILD_FAILBACK
#endif

#define DRV_VER_STR_BUILD(_ma, _mi, _pa, _bd) \
	_ma "." _mi "." _pa "." _bd

#define DRV_VER_STR DRV_VER_STR_BUILD( \
	DRV_STR(DRV_VER_MAJOR), \
	DRV_STR(DRV_VER_MINOR), \
	DRV_STR(0), \
	DRV_STR(DRV_VER_BUILD))

#define DRV_VER_NUM DRV_VER_MAJOR,DRV_VER_MINOR,0,DRV_VER_BUILD

#endif
